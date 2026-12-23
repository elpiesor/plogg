// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <optional>

#include <QDir>
#include <QJsonObject>
#include <QProcess>
#include <QPointer>
#include <QTemporaryFile>

#include "logdata.h"

struct PluginInfo {
    enum class Type { Invalid, Main, Filter, Both, Open };
    QString path;
    QString name;
    QString hint;
    Type type = Type::Invalid;
    bool server = false;
    QString gui = {};

    bool editable = false;
    // PLUGIN_SEARCH_OPTIONS = "case regex inverse boolean": the buttons of the search bar
    // the plugin uses. Only these are shown for the plugin and passed to it.
    struct SearchOptions {
        bool matchCase = false;
        bool regex = false;
        bool inverse = false;
        bool boolean = false;
    };
    SearchOptions searchOptions = {};
    // The plugin wants to hear about a double-clicked result row (server only).
    bool activates = false;
    // PLUGIN_FIELD = "Folder": a second input next to the query. Its text is sent
    // to a server filter as "field".
    QString field = {};
    // PLUGIN_STANDALONE = "yes": the plugin does not need an open file. Choosing it
    // with nothing open gives it an empty document to search from.
    bool standalone = false;

    // How the rows of a filter map back to the source (PLUGIN_ROWS):
    // "numbered" rows start with "N:" or "N-", "spans" rows with "N[start:length,...]:".
    enum class Rows { Plain, Numbered, Spans };
    Rows rows = Rows::Plain;
    // PLUGIN_ORDER = "ascending": the source line numbers of the rows never decrease.
    bool ascending = false;
    // PLUGIN_ENCODING = "source": the output keeps the encoding of the source.
    bool encodingFromSource = false;
    // PLUGIN_NO_MATCH_EXIT = "1": this exit status without any message means no output.
    int noMatchExit = -1;
    // PLUGIN_SAVE = "patch": an open plugin that can write a patch back (--save).
    bool saves = false;
    // PLUGIN_OFFSETS = "source": Go to offset uses bytes of the original file and
    // the plugin maps them to a row with --locate.
    bool offsetsInSource = false;
    // PLUGIN_EDIT_PROMPT = "plugin": --edit-text supplies the text to edit.
    bool editPrompt = false;

    // The pattern that strips the row prefix, empty for plain output.
    QString prefilter() const
    {
        if ( rows == Rows::Spans )
            return QStringLiteral( "^([0-9]+)\\[([0-9,:]*)\\]:" );
        if ( rows == Rows::Numbered || path.endsWith( ".numbered.py" ) )
            return QStringLiteral( "^([0-9]+)[:-]" );
        return {};
    }

    bool loadsFiles() const { return type == Type::Main || type == Type::Both; }
    bool filters( const QString& loader ) const
    {
        return type == Type::Filter || ( type == Type::Both && path == loader );
    }

    static QString directory();
    static PluginInfo read( const QString& script );
    // With plugins turned off no plugin is listed, so none is read, restored or run.
    static QList<PluginInfo> available();
    // Called once at startup from the configuration and the --no-plugins switch.
    static bool enabled();
    static void setEnabled( bool enabled );
};

struct PluginSelection {
    PluginInfo main;
    PluginInfo filter;

    void toggle( const PluginInfo& plugin, bool enabled )
    {
        if ( plugin.loadsFiles() ) {
            main = enabled ? plugin : PluginInfo{};
            if ( filter.type == PluginInfo::Type::Both )
                filter = {};
        }
        if ( plugin.type == PluginInfo::Type::Filter
             || ( enabled && plugin.type == PluginInfo::Type::Both ) )
            filter = enabled ? plugin : PluginInfo{};
    }
};

// One invocation. On success the target LogData takes ownership of the snapshot.
class PythonPlugin : public QObject {
    Q_OBJECT
  public:
    enum class Mode { Main, Filter };
    ~PythonPlugin() override;
    void start( const PluginInfo& plugin, Mode mode, const QString& input,
                const QString& pattern, LogData& target, QTextCodec* encoding = nullptr,
                const PluginInfo::SearchOptions& options = {} );
    void cancel();
    static OptionalLineNumber sourceLine( const LogData& result, LineNumber outputLine );
    // Runs "script <flag>" once: a JSON request on stdin, a JSON answer on stdout.
    // Returns an error message, or an empty string when the answer has no "error".
    static QString query( const PluginInfo& plugin, const QString& flag,
                          const QJsonObject& request, QJsonObject& result );

  Q_SIGNALS:
    void failed( const QString& error );

  private:
    void readErrors();
    std::unique_ptr<QTemporaryFile> output_;
    QProcess process_;
    QByteArray errors_;
    bool cancelled_ = false;
};

// One command at a time. Owned by a document, including its optional GUI.
class PluginServer : public QObject {
    Q_OBJECT
  public:
    PluginServer();
    ~PluginServer() override;
    void request( const PluginInfo& plugin, const QString& mode, const QString& input,
                  const QString& pattern, LogData* target, LineNumber line = 0_lnum,
                  const QJsonObject& extra = {} );
    bool busy() const { return output_ != nullptr; }
    QString script() const { return script_; }
  Q_SIGNALS:
    void failed( const QString& error );
    void selectLineRequested( int row );
    // The plugin asked the main window to show a line of a file (zero-based).
    void openFileRequested( const QString& path, int line );
    void query( const QString& pattern );
  private:
    void fail( const QString& error );
    QProcess process_;
    QString script_;
    QByteArray errors_;
    QPointer<LogData> target_;
    std::unique_ptr<QTemporaryFile> output_;
};
