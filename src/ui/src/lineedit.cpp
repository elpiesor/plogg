// SPDX-License-Identifier: GPL-3.0-or-later
#include "crawlerwidget.h"

#include <QDateTime>
#include <QFileInfo>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QSaveFile>

namespace {
struct Patch {
    qint64 offset = -1;
    QByteArray before;
    QByteArray after;
};

QString pluginPatch( const PluginInfo& plugin, const QString& path, LineNumber line,
                     const QString& original, const QString& replacement, Patch& patch )
{
    QJsonObject result;
    const QJsonObject request{ { "input", path }, { "line", QString::number( line.get() ) },
                               { "before", original }, { "after", replacement } };
    const auto error = PythonPlugin::query( plugin, "--edit-line", request, result );
    if ( !error.isEmpty() )
        return error;
    bool ok = false;
    patch.offset = result.value( "offset" ).toString().toLongLong( &ok );
    static const QRegularExpression hex( "^(?:[a-fA-F0-9]{2})+$" );
    for ( const auto* key : { "before", "after" } ) {
        if ( !ok || !hex.match( result.value( key ).toString() ).hasMatch() )
            return QObject::tr( "Invalid plugin edit response." );
    }
    patch.before = QByteArray::fromHex( result.value( "before" ).toString().toLatin1() );
    patch.after = QByteArray::fromHex( result.value( "after" ).toString().toLatin1() );
    return {};
}

QString saveRemote( const QString& scriptPath, const QString& url, const QString& path, const Patch& patch )
{
    QFile script( scriptPath );
    if ( !script.open( QIODevice::ReadOnly ) )
        return script.errorString();
    QProcess process;
    process.start( "python3", { "-I", "-X", "utf8", "-c", QString::fromUtf8( script.readAll() ),
                                url, "--save", path } );
    if ( !process.waitForStarted() )
        return process.errorString();
    const QJsonObject request{ { "offset", QString::number( patch.offset ) },
                               { "length", patch.before.size() },
                               { "after", QString::fromLatin1( patch.after.toHex() ) } };
    process.write( QJsonDocument( request ).toJson( QJsonDocument::Compact ) );
    process.closeWriteChannel();
    if ( !process.waitForFinished( 60000 ) || process.exitStatus() != QProcess::NormalExit
         || process.exitCode() != 0 || process.readAllStandardOutput().trimmed() != "saved" ) {
        process.kill();
        return QObject::tr( "Remote save unconfirmed. Reopen the URL to verify the file. %1" )
            .arg( QString::fromUtf8( process.readAllStandardError() ) );
    }
    return {};
}

bool copyBytes( QFile& input, QSaveFile& output, qint64 remaining )
{
    while ( remaining > 0 ) {
        const auto block = input.read( std::min<qint64>( remaining, 1024 * 1024 ) );
        if ( block.isEmpty() || output.write( block ) != block.size() )
            return false;
        remaining -= block.size();
    }
    return true;
}
} // namespace

void CrawlerWidget::editLine()
{
    editSourceLine( currentLineNumber_ );
}

void CrawlerWidget::editSourceLine( LineNumber line )
{
    const auto title = tr( "Edit line" );
    auto warn = [ this, title ]( const QString& message ) {
        QMessageBox::warning( this, title, message );
    };
    if ( isLoading() || isSearching() || line >= logData_->getNbLine() )
        return warn( tr( "Select a line after loading and searching have finished." ) );
    const bool transformed = plugins_.main.loadsFiles();
    if ( transformed && !plugins_.main.editable )
        return warn( tr( "This plugin does not support editing the source." ) );

    const QFileInfo source( originalFile_ );
    if ( !source.isFile() || !source.isWritable() )
        return warn( tr( "The source file is not writable." ) );
    const auto path = source.canonicalFilePath();
    const auto size = source.size();
    const auto modified = source.lastModified();
    const auto unchanged = [ & ] {
        const QFileInfo now( originalFile_ );
        return now.canonicalFilePath() == path && now.size() == size && now.lastModified() == modified;
    };
    const auto stale = tr( "The source differs from the displayed file. Reopen it before editing." );
    if ( transformed ? ( sourceSize_ != size || sourceModified_ != modified.toMSecsSinceEpoch() )
                     : ( size != logData_->getFileSize() || modified != logData_->getLastModifiedDate() ) )
        return warn( stale );

    const auto original = logData_->getLineString( line );
    // A plugin can show something other than the rendered row, such as the bytes of a dump.
    auto initial = original;
    QString prompt;
    if ( transformed && plugins_.main.editPrompt ) {
        QJsonObject edit;
        const auto error = PythonPlugin::query( plugins_.main, "--edit-text", { { "before", original } }, edit );
        if ( !error.isEmpty() )
            return warn( error );
        initial = edit.value( "text" ).toString();
        prompt = edit.value( "label" ).toString();
    }
    auto* codec = logData_->getDisplayEncoding();
    QInputDialog dialog( this );
    dialog.setWindowTitle( title );
    dialog.setLabelText( tr( "Line %1 in %2" ).arg( line.get() + 1 ).arg( source.fileName() )
                         + ( prompt.isEmpty() ? QString{} : "\n" + prompt ) );
    dialog.setOption( QInputDialog::UsePlainTextEditForTextInput );
    dialog.setTextValue( initial );
    dialog.setOkButtonText( tr( "Review changes" ) );
    dialog.resize( 700, 220 );
    if ( dialog.exec() != QDialog::Accepted || dialog.textValue() == initial )
        return;
    const auto replacement = dialog.textValue();
    if ( replacement.contains( '\n' ) || replacement.contains( '\r' ) )
        return warn( tr( "Enter a single line." ) );

    Patch patch;
    if ( transformed ) {
        const auto error = pluginPatch( plugins_.main, path, line, original, replacement, patch );
        if ( !error.isEmpty() )
            return warn( error );
    }
    else {
        patch.offset = logData_->lineStart( line );
        const auto encode = [ codec ]( const QString& text ) {
            QTextCodec::ConverterState state( QTextCodec::IgnoreHeader );
            return codec->fromUnicode( text.constData(), text.size(), &state );
        };
        if ( !codec->canEncode( replacement ) )
            return warn( tr( "The current encoding cannot represent this text." ) );
        patch.before = encode( original );
        patch.after = encode( replacement );
        QFile check( path );
        if ( !check.open( QIODevice::ReadOnly ) )
            return warn( check.errorString() );
        if ( patch.offset == 0 && codec->mibEnum() == 106 && check.peek( 3 ) == QByteArray::fromHex( "efbbbf" ) )
            patch.offset += 3;
        const auto end = line + 1_lcount < logData_->getNbLine() ? logData_->lineStart( line + 1_lcount ) : size;
        const auto tail = end - patch.offset - patch.before.size();
        if ( tail < 0 || tail > 8 || !check.seek( end - tail ) )
            return warn( stale );
        const auto suffix = check.read( tail );
        if ( !( end == size && suffix.isEmpty() ) && suffix != encode( "\n" ) && suffix != encode( "\r\n" ) )
            return warn( tr( "Cannot safely map the displayed text to the source bytes." ) );
    }
    if ( patch.offset < 0 || patch.offset > size - patch.before.size() || !unchanged() )
        return warn( stale );
    if ( patch.before == patch.after )
        return;
    QMessageBox confirm( QMessageBox::Question, title, tr( "Save changes to the source file?" ),
                         QMessageBox::Save | QMessageBox::Cancel, this );
    if ( !remoteSource_.isEmpty() )
        confirm.setText( tr( "Save changes to the remote file?" ) );
    confirm.setDefaultButton( QMessageBox::Cancel );
    confirm.setTextFormat( Qt::PlainText );
    confirm.setInformativeText( tr( "%1\nLine %2, byte offset %3\nBefore  %4\nAfter  %5" )
        .arg( remoteSource_.isEmpty() ? path : remoteSource_, QString::number( line.get() + 1 ), QString::number( patch.offset ),
              initial.left( 160 ), replacement.left( 160 ) ) );
    if ( confirm.exec() != QMessageBox::Save )
        return;

    QFile input( path );
    QSaveFile output( path );
    if ( !unchanged() || isSearching() || isLoading() )
        return warn( stale );
    if ( !input.open( QIODevice::ReadOnly ) )
        return warn( input.errorString() );
    if ( !input.seek( patch.offset ) || input.read( patch.before.size() ) != patch.before || !input.seek( 0 ) )
        return warn( stale );
    if ( !output.open( QIODevice::WriteOnly ) )
        return warn( output.errorString() );
    if ( !copyBytes( input, output, patch.offset ) || output.write( patch.after ) != patch.after.size()
         || !input.seek( patch.offset + patch.before.size() ) || !copyBytes( input, output, size - input.pos() ) )
        return warn( tr( "Could not copy the source. Changes have not been saved." ) );
    input.close();
    if ( !unchanged() )
        return warn( stale );
    if ( !remoteSource_.isEmpty() ) {
        if ( !output.flush() )
            return warn( output.errorString() );
        const auto error = saveRemote( remoteScript_, remoteSource_, path, patch );
        if ( !error.isEmpty() )
            return warn( error );
    }
    if ( !output.commit() )
        return warn( remoteSource_.isEmpty() ? output.errorString()
                     : tr( "Remote file saved. Reopen the URL to refresh the local copy." ) );

    editedLine_ = line;
    loadingInProgress_ = true;
    searchState_.resetState();
    if ( pluginResult_ )
        clearPythonFilter();
    logFilteredData_->clearSearch( true );
    filteredView_->updateData();
    printSearchInfoMessage();
    if ( transformed ) {
        server_.reset();
        loader_.reset();
        loadFile( originalFile_ );
    }
    else
        logData_->reload( codec );
}
