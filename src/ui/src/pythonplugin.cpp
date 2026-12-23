// SPDX-License-Identifier: GPL-3.0-or-later
#include "pythonplugin.h"

#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextCodec>

QString PluginInfo::directory()
{
    const auto config = QStandardPaths::writableLocation( QStandardPaths::GenericConfigLocation );
    return QDir( config ).filePath( "plogg/plugins" );
}

PluginInfo PluginInfo::read( const QString& script )
{
    // Only read literal declarations. Listing the plugins must never execute them.
    PluginInfo info{ script, QFileInfo( script ).fileName(), {} };
    QFile file( script );
    if ( !file.open( QIODevice::ReadOnly ) )
        return info;

    const auto header = QString::fromUtf8( file.read( 8192 ) );
    // A script whose first characters are the word DISABLED is switched off. It stays an
    // invalid plugin, so it is neither listed nor restored, and it is never run.
    static const QRegularExpression disabled( QStringLiteral( R"re(^\x{FEFF}?DISABLED(?![A-Za-z0-9_]))re" ) );
    if ( disabled.match( header ).hasMatch() )
        return info;
    static const QRegularExpression declaration(
        QStringLiteral( R"re(^PLUGIN_(NAME|HINT|TYPE|RUNTIME|GUI|EDIT|SEARCH_OPTIONS|EVENTS|FIELD|STANDALONE|ROWS|ORDER|ENCODING|NO_MATCH_EXIT|SAVE|OFFSETS|EDIT_PROMPT)[ \t]*=[ \t]*(?:"([^"\\\r\n]*)"|'([^'\\\r\n]*)')[ \t]*(?:#.*)?\r?$)re" ),
        QRegularExpression::MultilineOption );
    auto matches = declaration.globalMatch( header );
    while ( matches.hasNext() ) {
        const auto match = matches.next();
        const auto value = ( match.captured( 2 ) + match.captured( 3 ) ).trimmed();
        const auto key = match.captured( 1 );
        if ( key == "HINT" )
            info.hint = value;
        else if ( key == "NAME" && !value.isEmpty() )
            info.name = value;
        else if ( key == "SEARCH_OPTIONS" )
        {
            // Unknown words are ignored, so a plugin can name options of a newer plogg.
            const auto words = value.simplified().split( ' ' );
            info.searchOptions.matchCase = words.contains( "case" );
            info.searchOptions.regex = words.contains( "regex" );
            info.searchOptions.inverse = words.contains( "inverse" );
            info.searchOptions.boolean = words.contains( "boolean" );
        }
        else if ( key == "EDIT" )
            info.editable = value == "line";
        else if ( key == "ROWS" )
            info.rows = value == "numbered" ? Rows::Numbered
                        : value == "spans"  ? Rows::Spans : Rows::Plain;
        else if ( key == "ORDER" )
            info.ascending = value == "ascending";
        else if ( key == "ENCODING" )
            info.encodingFromSource = value == "source";
        else if ( key == "NO_MATCH_EXIT" )
            info.noMatchExit = value.toInt();
        else if ( key == "SAVE" )
            info.saves = value == "patch";
        else if ( key == "OFFSETS" )
            info.offsetsInSource = value == "source";
        else if ( key == "EDIT_PROMPT" )
            info.editPrompt = value == "plugin";
        else if ( key == "STANDALONE" )
            info.standalone = value == "yes";
        else if ( key == "FIELD" )
            info.field = value;
        else if ( key == "EVENTS" )
            info.activates = value == "activate";
        else if ( key == "GUI" )
            info.gui = value;
        else if ( key == "RUNTIME" )
            info.server = value == "server";
        else if ( key == "TYPE" ) {
            if ( value == "main" )
                info.type = Type::Main;
            else if ( value == "filter" )
                info.type = Type::Filter;
            else if ( value == "both" )
                info.type = Type::Both;
            else if ( value == "open" )
                info.type = Type::Open;
        }
    }
    return info;
}

namespace {
bool pluginsEnabled = true;
}

bool PluginInfo::enabled()
{
    return pluginsEnabled;
}

void PluginInfo::setEnabled( bool enabled )
{
    pluginsEnabled = enabled;
}

QList<PluginInfo> PluginInfo::available()
{
    QList<PluginInfo> plugins;
    if ( !enabled() )
        return plugins;
    for ( const auto& folder : { QDir( ":/plugins" ), QDir( directory() ) } ) {
        for ( const auto& file : folder.entryInfoList( { "*.py" }, QDir::Files | QDir::Readable ) ) {
            const auto info = read( file.absoluteFilePath() );
            if ( info.type != Type::Invalid )
                plugins.append( info );
        }
    }
    return plugins;
}

void PythonPlugin::cancel()
{
    cancelled_ = true;
    if ( process_.state() == QProcess::NotRunning ) {
        deleteLater();
        return;
    }
    // A job cancelled during startup may not have a process id yet.
    connect( &process_, &QProcess::started, &process_, &QProcess::kill );
    process_.kill();
}

PythonPlugin::~PythonPlugin()
{
    process_.disconnect( this );
    if ( process_.state() != QProcess::NotRunning ) {
        process_.kill();
        process_.waitForFinished( 1000 );
    }
}

void PythonPlugin::readErrors()
{
    // Drain stderr even when the plugin produces more diagnostics than we display.
    constexpr int maxErrorSize = 4096;
    errors_ = ( errors_ + process_.readAllStandardError() ).right( maxErrorSize );
}

OptionalLineNumber PythonPlugin::sourceLine( const LogData& result, LineNumber outputLine )
{
    if ( outputLine >= result.getNbLine() )
        return {};

    // Read just the selected row without stripping the prefix. Group separators
    // have no prefix, even when the log itself contains a literal "--" line.
    auto raw = result.getLinesRaw( outputLine, 1_lcount );
    const auto prefix = raw.prefilterPattern;
    if ( prefix.pattern().isEmpty() )
        return {};
    raw.prefilterPattern = {};
    const auto lines = raw.decodeLines();
    if ( lines.empty() )
        return {};

    const auto number = prefix.match( lines.front() ).captured( 1 ).toULongLong();
    if ( number == 0 )
        return {};
    return LineNumber( number - 1 );
}

QString PythonPlugin::query( const PluginInfo& plugin, const QString& flag,
                             const QJsonObject& request, QJsonObject& result )
{
    QFile script( plugin.path );
    if ( !script.open( QIODevice::ReadOnly ) )
        return script.errorString();
    QProcess process;
    process.start( "python3", { "-I", "-X", "utf8", "-c", QString::fromUtf8( script.readAll() ), flag } );
    if ( !process.waitForStarted() )
        return process.errorString();
    process.write( QJsonDocument( request ).toJson( QJsonDocument::Compact ) );
    process.closeWriteChannel();
    if ( !process.waitForFinished() ) {
        process.kill();
        return process.errorString();
    }
    result = QJsonDocument::fromJson( process.readAllStandardOutput() ).object();
    if ( process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0 )
        return tr( "Plugin failed. %1" ).arg( QString::fromUtf8( process.readAllStandardError() ) );
    if ( result.contains( "error" ) )
        return result.value( "error" ).toString();
    return {};
}

void PythonPlugin::start( const PluginInfo& plugin, Mode mode, const QString& input,
                          const QString& pattern, LogData& target, QTextCodec* encoding,
                          const PluginInfo::SearchOptions& options )
{
    const auto& script = plugin.path;
    auto python = QStandardPaths::findExecutable( "python3" );
#ifdef Q_OS_WIN
    if ( python.isEmpty() ) {
        python = QStandardPaths::findExecutable( "python" );
    }
#endif
    if ( python.isEmpty() ) {
        Q_EMIT failed( tr( "Python 3 was not found on PATH." ) );
        return;
    }

    QStringList arguments{ "-I", "-X", "utf8" };
    if ( script.startsWith( ":/" ) ) {
        QFile resource( script );
        if ( !resource.open( QIODevice::ReadOnly ) ) {
            Q_EMIT failed( resource.errorString() );
            return;
        }
        arguments << "-c" << QString::fromUtf8( resource.readAll() );
    }
    else {
        arguments << script;
    }
    arguments << pattern << input << ( mode == Mode::Main ? "main" : "filter" );

    // Only the options the plugin declared are passed, and only when switched on.
    if ( mode == Mode::Filter ) {
        const auto& declared = plugin.searchOptions;
        if ( declared.matchCase && options.matchCase )
            arguments << "--match-case";
        if ( declared.regex && options.regex )
            arguments << "--regex";
        if ( declared.inverse && options.inverse )
            arguments << "--inverse";
        if ( declared.boolean && options.boolean )
            arguments << "--boolean";
    }

    output_ = std::make_unique<QTemporaryFile>();

    if ( !output_->open() ) {
        Q_EMIT failed( output_->errorString() );
        return;
    }
    output_->close();

    // Redirect both files directly. The GUI never buffers a potentially huge log or result.
    process_.setStandardInputFile( input );
    process_.setStandardOutputFile( output_->fileName() );
    connect( &process_, &QProcess::readyReadStandardError, this, &PythonPlugin::readErrors );
    connect( &process_, &QProcess::errorOccurred, this, [ this ]( QProcess::ProcessError error ) {
        if ( error == QProcess::FailedToStart ) {
            if ( cancelled_ )
                deleteLater();
            else
                Q_EMIT failed( process_.errorString() );
        }
    } );

    auto* codec = plugin.encodingFromSource && encoding ? encoding : QTextCodec::codecForName( "UTF-8" );
    if ( mode == Mode::Filter && !plugin.prefilter().isEmpty() )
        target.setPrefilter( plugin.prefilter() );
    const auto noMatchExit = plugin.noMatchExit;

    connect( &process_, QOverload<int, QProcess::ExitStatus>::of( &QProcess::finished ), this,
             [ this, noMatchExit, &target, codec ]( int code, QProcess::ExitStatus status ) {
                 if ( cancelled_ ) {
                     deleteLater();
                     return;
                 }
                 readErrors();
                 // Some tools, such as grep, use a special exit status for no matches.
                 const bool noMatches = noMatchExit >= 0 && code == noMatchExit && errors_.isEmpty();
                 if ( status == QProcess::NormalExit && ( code == 0 || noMatches ) ) {
                     target.attachSnapshot( std::move( output_ ), codec );
                     return;
                 }
                 const auto details = QString::fromUtf8( errors_ ).trimmed();
                 Q_EMIT failed( details.isEmpty() ? tr( "Plugin failed (exit code %1)." ).arg( code )
                                                    : details );
             } );
    process_.start( python, arguments );
}

PluginServer::PluginServer()
{
    connect( &process_, &QProcess::readyReadStandardError, this, [ this ] {
        errors_ = ( errors_ + process_.readAllStandardError() ).right( 4096 );
    } );
    connect( &process_, &QProcess::errorOccurred, this, [ this ]( QProcess::ProcessError error ) {
        if ( error == QProcess::FailedToStart )
            fail( process_.errorString() );
    } );
    connect( &process_, QOverload<int, QProcess::ExitStatus>::of( &QProcess::finished ),
             this, [ this ] {
                 if ( busy() )
                     fail( errors_.isEmpty() ? tr( "Plugin server exited." )
                                             : QString::fromUtf8( errors_ ) );
             } );
    connect( &process_, &QProcess::readyReadStandardOutput, this, [ this ] {
        while ( process_.canReadLine() ) {
            const auto response = QJsonDocument::fromJson( process_.readLine() ).object();
            if ( response.contains( "query" ) ) {
                if ( !busy() )
                    Q_EMIT query( response.value( "query" ).toString() );
            }
            else if ( response.contains( "selectLine" ) ) {
                Q_EMIT selectLineRequested( response.value( "selectLine" ).toInt( -1 ) );
            }
            else if ( response.contains( "openFile" ) ) {
                Q_EMIT openFileRequested( response.value( "openFile" ).toString(),
                                          response.value( "line" ).toInt( 0 ) );
            }
            else if ( response.value( "ok" ).toBool() && target_ && output_ ) {
                target_->attachSnapshot( std::move( output_ ), QTextCodec::codecForName( "UTF-8" ) );
                target_.clear();
            }
            else {
                fail( response.value( "error" ).toString( tr( "Invalid plugin response." ) ) );
            }
        }
    } );
}

PluginServer::~PluginServer()
{
    process_.disconnect( this );
    if ( process_.state() != QProcess::NotRunning ) {
        process_.kill();
        process_.waitForFinished( 1000 );
    }
}

void PluginServer::fail( const QString& error )
{
    target_.clear();
    output_.reset();
    Q_EMIT failed( error );
}

void PluginServer::request( const PluginInfo& plugin, const QString& mode, const QString& input,
                            const QString& pattern, LogData* target, LineNumber line,
                            const QJsonObject& extra )
{
    if ( busy() )
        return;
    script_ = plugin.path;
    QJsonObject command{ { "mode", mode }, { "input", input }, { "pattern", pattern } };
    if ( mode == "gui" )
        command.insert( "line", static_cast<qint64>( line.get() ) );
    for ( auto it = extra.begin(); it != extra.end(); ++it )
        command.insert( it.key(), it.value() );
    if ( target ) {
        output_ = std::make_unique<QTemporaryFile>();
        if ( !output_->open() ) {
            fail( output_->errorString() );
            return;
        }
        output_->close();
        command.insert( "output", output_->fileName() );
        target_ = target;
        if ( mode == "filter" && !plugin.prefilter().isEmpty() )
            target->setPrefilter( plugin.prefilter() );
    }
    if ( process_.state() == QProcess::NotRunning ) {
        errors_.clear();
        QStringList args{ "-I", "-u", "-X", "utf8" };
        if ( script_.startsWith( ":/" ) ) {
            QFile resource( script_ );
            if ( !resource.open( QIODevice::ReadOnly ) ) {
                fail( resource.errorString() );
                return;
            }
            args << "-c" << QString::fromUtf8( resource.readAll() );
        }
        else
            args << script_;
        process_.start( "python3", args );
    }
    process_.write( QJsonDocument( command ).toJson( QJsonDocument::Compact ) + '\n' );
}
