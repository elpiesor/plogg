/*
 * Copyright (C) 2016 -- 2019 Anton Filimonov and other contributors
 *
 * This file is part of klogg.
 *
 * klogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * klogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with klogg.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <catch2/catch.hpp>

#include <QSignalSpy>
#include <QStandardPaths>
#include <QInputDialog>
#include <QTemporaryDir>
#include <QApplication>
#include <QDir>
#include <QTemporaryFile>
#include <QTest>

#include <QComboBox>
#include <QLineEdit>
#include <QMenuBar>
#include <QRegularExpression>
#include <QToolBar>

#include "test_utils.h"

#include "log.h"
#include "mainwindow.h"
#include "session.h"

SCENARIO( "Main window tests", "[ui]" )
{
    auto appSession = std::make_shared<Session>();
    WindowSession windowSession{ appSession, "Main", 0 };

    std::unique_ptr<MainWindow> mainWindow;
    std::unique_ptr<SafeQSignalSpy> activateSpy;
    std::unique_ptr<SafeQSignalSpy> exitSpy;
    QTimer::singleShot( 0, [&] {
        LOG_INFO << "Initialize main window";
        mainWindow.reset( new MainWindow( windowSession ) );
        exitSpy.reset( new SafeQSignalSpy( mainWindow.get(), SIGNAL( exitRequested() ) ) );
        activateSpy.reset( new SafeQSignalSpy( mainWindow.get(), SIGNAL( windowActivated() ) ) );
    } );

    QTest::qWait( 100 );
    mainWindow->show();
    QTest::qWait( 100 );
    REQUIRE( activateSpy->safeWait() );

    auto runInUiThread = [uiObject = mainWindow.get()]( auto&& func ) {
        QTimer::singleShot( 0, Qt::VeryCoarseTimer, uiObject,
                            std::forward<decltype( func )>( func ) );
        QTest::qWait( 100 );
    };

    GIVEN( "Opened main window" )
    {
        auto toolBar = mainWindow->findChild<QToolBar*>();
        REQUIRE( toolBar != nullptr );

        auto filePathLabel = toolBar->findChild<PathLine*>();
        REQUIRE( filePathLabel != nullptr );

        auto tabArea = mainWindow->findChild<TabbedCrawlerWidget*>();
        REQUIRE( tabArea != nullptr );

        THEN( "Has no tabs" )
        {
            REQUIRE( tabArea->count() == 0 );
            AND_THEN( "Path label empty" )
            {
                REQUIRE( filePathLabel->text().isEmpty() );
            }
        }

        WHEN( "Exit hotkey pressed" )
        {
            runInUiThread( [&mainWindow] {
                LOG_INFO << "ExitFromMainMenu";
                QTest::keyPress( mainWindow.get(), Qt::Key_Q, Qt::ControlModifier );
            } );

            THEN( "Exit signalled" )
            {
                REQUIRE( exitSpy->safeWait() );
            }
        }

        WHEN( "Load file" )
        {
            runInUiThread( [&mainWindow] {
                LOG_INFO << "Load file";
                mainWindow->loadInitialFile( "klogg.conf", false );
            } );

            THEN( "Path line has file name" )
            {
                REQUIRE(
                    waitUiState( [&] { return filePathLabel->text().contains( "klogg.conf" ); } ) );

                AND_THEN( "Has one tab" )
                {
                    REQUIRE( waitUiState( [&] { return tabArea->count() == 1; } ) );
                }
            }

            AND_WHEN( "Close tab hotkey pressed" )
            {
                runInUiThread( [&mainWindow] {
                    LOG_INFO << "Close tab";
                    QTest::keyPress( mainWindow.get(), Qt::Key_W, Qt::ControlModifier );
                } );

                THEN( "Has no tabs" )
                {
                    REQUIRE( waitUiState( [&] { return tabArea->count() == 0; } ) );

                    AND_THEN( "Path label empty" )
                    {
                        REQUIRE( waitUiState( [&] { return filePathLabel->text().isEmpty(); } ) );
                    }
                }
            }
        }
    }
}

SCENARIO( "Plugins menu controls the loader and filter independently", "[ui][python][menu]" )
{
    if ( QStandardPaths::findExecutable( "python3" ).isEmpty() ) {
        WARN( "Skipping plugin menu because python3 is unavailable" );
        return;
    }
    auto session = std::make_shared<Session>();
    MainWindow window( WindowSession{ session, "Plugins", 0 } );
    window.show();
    QTest::qWait( 100 );
    auto* menu = window.findChild<QMenu*>( "pluginsMenu" );
    auto* stop = window.findChild<QAction*>( "stopAction" );
    auto* tabs = window.findChild<TabbedCrawlerWidget*>();
    REQUIRE( menu );
    REQUIRE( window.menuBar()->actions().contains( menu->menuAction() ) );
    REQUIRE( menu->menuAction()->isVisible() );
    REQUIRE( !window.menuBar()->actionGeometry( menu->menuAction() ).isEmpty() );
    REQUIRE( stop );
    REQUIRE( tabs );
    auto action = [ menu ]( const QString& name ) -> QAction* {
        QMetaObject::invokeMethod( menu, "aboutToShow" );
        for ( auto* item : menu->actions() ) {
            if ( item->text() == name )
                return item;
        }
        FAIL( "Missing menu action" );
        return nullptr;
    };
    auto current = [ tabs ] { return qobject_cast<CrawlerWidget*>( tabs->currentWidget() ); };
    auto ready = [ & ] { return tabs->count() == 1 && current() && !current()->isLoading(); };
    QTemporaryFile file;
    REQUIRE( file.open() );
    file.write( QByteArray( "Hello\0world", 11 ) );
    file.close();

    action( "Hex view" )->trigger();
    REQUIRE( action( "Hex view" )->isChecked() );
    window.loadInitialFile( file.fileName(), false );
    REQUIRE( stop->isEnabled() );
    REQUIRE( waitUiState( ready ) );
    REQUIRE_FALSE( stop->isEnabled() );
    REQUIRE( current()->plugins().main.name == "Hex view" );
    REQUIRE( current()->plugins().filter.name == "Hex view" );
    current()->selectAll();
    REQUIRE( current()->getSelectedText().contains( "Hello.world" ) );
    const auto labels = window.findChildren<QLabel*>();
    auto visibleLabel = [ &labels ]( const QString& name ) {
        return std::any_of( labels.cbegin(), labels.cend(), [ & ]( const auto* label ) {
            return label->isVisible() && label->text() == name;
        } );
    };
    REQUIRE( visibleLabel( "View · Hex view" ) );
    REQUIRE( visibleLabel( "Hex view" ) );
    auto* hexTab = current();

    action( "All words" )->trigger();
    REQUIRE( current() == hexTab );
    REQUIRE( action( "Hex view" )->isChecked() );
    REQUIRE( action( "All words" )->isChecked() );
    REQUIRE( current()->plugins().filter.name == "All words" );
    REQUIRE( visibleLabel( "View · Hex view" ) );
    REQUIRE( visibleLabel( "All words" ) );
    action( "Use Hex view search" )->trigger();
    REQUIRE( current() == hexTab );
    REQUIRE( current()->plugins().filter.name == "Hex view" );

    QTemporaryFile script( QDir::tempPath() + "/stopXXXXXX.py" );
    REQUIRE( script.open() );
    script.write( "PLUGIN_TYPE = 'filter'\nimport time\ntime.sleep(30)\n" );
    script.close();
    current()->setFilterPlugin( PluginInfo::read( script.fileName() ) );
    current()->focusSearchEdit();
    QTest::keyClicks( QApplication::focusWidget(), "wait" );
    QTest::keyClick( QApplication::focusWidget(), Qt::Key_Return );
    REQUIRE( waitUiState( [ & ] { return stop->isEnabled(); } ) );
    stop->trigger();
    REQUIRE_FALSE( current()->isSearching() );
    REQUIRE_FALSE( stop->isEnabled() );
    REQUIRE( current() == hexTab );
    current()->focusSearchEdit();
    QTest::keyClick( QApplication::focusWidget(), Qt::Key_Return );
    REQUIRE( waitUiState( [ & ] { return stop->isEnabled(); } ) );
    QTest::keyClick( QApplication::focusWidget(), Qt::Key_Escape );
    REQUIRE( waitUiState( [ & ] { return !stop->isEnabled(); } ) );
    REQUIRE_FALSE( current()->isSearching() );
    current()->selectAll();
    REQUIRE( current()->getSelectedText().contains( "Hello.world" ) );

    action( "Disable all plugins" )->trigger();
    REQUIRE( waitUiState( ready ) );
    REQUIRE( current()->plugins().main.path.isEmpty() );
    REQUIRE( current()->plugins().filter.path.isEmpty() );
    auto* original = current();
    action( "Hex view" )->trigger();
    REQUIRE( stop->isEnabled() );
    stop->trigger();
    REQUIRE( waitUiState( ready ) );
    REQUIRE( current() == original );
    REQUIRE_FALSE( stop->isEnabled() );
}


#ifdef Q_OS_UNIX
SCENARIO( "SSH opener streams the requested remote file into a tab", "[ui][python][ssh]" )
{
    if ( QStandardPaths::findExecutable( "python3" ).isEmpty() )
        return;
    QTemporaryDir bin;
    REQUIRE( bin.isValid() );
    QFile ssh( bin.filePath( "ssh" ) );
    REQUIRE( ssh.open( QIODevice::WriteOnly ) );
    ssh.write( "#!/bin/sh\nfor arg do printf '%s\\n' \"$arg\"; done\n" );
    ssh.close();
    REQUIRE( ssh.setPermissions( QFile::ReadOwner | QFile::ExeOwner ) );
    MainWindow window( WindowSession{ std::make_shared<Session>(), "SSH", 0 } );
    window.show();
    auto* menu = window.findChild<QMenu*>( "pluginsMenu" );
    REQUIRE( menu );
    QMetaObject::invokeMethod( menu, "aboutToShow" );
    QAction* open = nullptr;
    for ( auto* item : menu->actions() ) {
        if ( item->text().startsWith( "Open via SSH" ) )
            open = item;
    }
    REQUIRE( open );
    const auto path = qgetenv( "PATH" );
    qputenv( "PATH", bin.path().toUtf8() + ":" + path );
    QTimer::singleShot( 0, &window, [] {
        if ( auto* dialog = qobject_cast<QInputDialog*>( QApplication::activeModalWidget() ) ) {
            dialog->setTextValue( "ssh://dev@example.invalid:2222/tmp/example%20log" );
            dialog->accept();
        }
    } );
    open->trigger();
    qputenv( "PATH", path );
    auto* tabs = window.findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabs );
    auto* crawler = qobject_cast<CrawlerWidget*>( tabs->currentWidget() );
    REQUIRE( crawler );
    REQUIRE( waitUiState( [ & ] { return !crawler->isLoading(); } ) );
    crawler->selectAll();
    const auto args = crawler->getSelectedText();
    REQUIRE( args.contains( "-oStrictHostKeyChecking=yes" ) );
    REQUIRE( args.contains( "-p\n2222\n-l\ndev\n--\nexample.invalid\ncat '/tmp/example log'" ) );
}
#endif

SCENARIO( "Go to offset is available from Edit and both view menus", "[ui][offset]" )
{
    QTemporaryFile file;
    REQUIRE( file.open() );
    file.write( "0123456789ABCDEF\nxyz" );
    file.close();
    MainWindow window( WindowSession{ std::make_shared<Session>(), "Offset", 0 } );
    window.show();
    window.loadInitialFile( file.fileName(), false );
    auto* tabs = window.findChild<TabbedCrawlerWidget*>();
    REQUIRE( tabs );
    auto* crawler = qobject_cast<CrawlerWidget*>( tabs->currentWidget() );
    REQUIRE( crawler );
    REQUIRE( waitUiState( [ & ] { return !crawler->isLoading(); } ) );

    auto invoke = [ crawler ]( QObject* parent, const QString& input, const QString& expected ) {
        QAction* action = nullptr;
        auto* menu = qobject_cast<QMenu*>( parent );
        const auto actions = menu ? menu->actions() : parent->findChildren<QAction*>();
        for ( auto* item : actions ) {
            if ( item->text() == "Go to offset..." ) {
                action = item;
                break;
            }
        }
        REQUIRE( action );
        REQUIRE( action->isEnabled() );
        QTimer::singleShot( 0, crawler, [ input ] {
            if ( auto* dialog = qobject_cast<QInputDialog*>( QApplication::activeModalWidget() ) ) {
                dialog->setTextValue( input );
                dialog->accept();
            }
        } );
        action->trigger();
        REQUIRE( crawler->getSelectedText() == expected );
    };
    auto* main = crawler->findChild<LogMainView*>();
    auto* filtered = crawler->findChild<FilteredView*>();
    REQUIRE( main );
    REQUIRE( filtered );
    for ( auto* item : window.menuBar()->actions() ) {
        if ( item->menu() && item->menu()->title().remove( '&' ) == "Edit" ) {
            invoke( item->menu(), "0x0A", "A" );
            break;
        }
    }
    REQUIRE( crawler->getSelectedText() == "A" );
    invoke( main, "11", "B" );
    invoke( filtered, "0x11", "x" );
}

SCENARIO( "A search in directory result opens its file in the next tab", "[ui][python][grep]" )
{
    if ( QStandardPaths::findExecutable( "python3" ).isEmpty() ) {
        WARN( "Skipping recursive grep because python3 is unavailable" );
        return;
    }
    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    auto write = [ & ]( const QString& name, const QByteArray& content ) {
        QFile file( dir.filePath( name ) );
        REQUIRE( file.open( QIODevice::WriteOnly ) );
        REQUIRE( file.write( content ) == content.size() );
        return QDir::cleanPath( file.fileName() );
    };
    const auto a = write( "a.log", "alpha\nbeta\n" );
    const auto b = write( "b.log", "one\ntwo\nthree\nneedle in b\n" );
    const auto c = write( "c.log", "needle in c\nz\n" );
    const auto d = write( "d.log", "delta\n" );
    Q_UNUSED( b );

    MainWindow window( WindowSession{ std::make_shared<Session>(), "Grep", 0 } );
    window.show();
    auto* tabs = window.findChild<TabbedCrawlerWidget*>();
    auto* menu = window.findChild<QMenu*>( "pluginsMenu" );
    REQUIRE( tabs );
    REQUIRE( menu );
    auto current = [ tabs ] { return qobject_cast<CrawlerWidget*>( tabs->currentWidget() ); };
    auto ready = [ & ]( int count ) {
        return waitUiState( [ & ] { return tabs->count() == count && current() && !current()->isLoading(); } );
    };
    auto mainView = []( CrawlerWidget* crawler ) { return crawler->findChild<LogMainView*>(); };
    auto resultView = [ & ]() -> AbstractLogView* {
        for ( auto* view : current()->findChildren<AbstractLogView*>() ) {
            if ( !qobject_cast<LogMainView*>( view ) && !qobject_cast<FilteredView*>( view )
                 && view->isVisible() )
                return view;
        }
        return nullptr;
    };

    window.loadInitialFile( a, false );
    REQUIRE( ready( 1 ) );
    window.loadInitialFile( c, false );
    REQUIRE( ready( 2 ) );
    tabs->setCurrentIndex( 0 );
    auto* grepTab = current();
    REQUIRE( grepTab );

    // Remember a different filter for the window, as the menu does.
    tabs->setCurrentIndex( 1 );
    QMetaObject::invokeMethod( menu, "aboutToShow" );
    for ( auto* item : menu->actions() ) {
        if ( item->text() == "All words" )
            item->trigger();
    }
    REQUIRE( current()->plugins().filter.name == "All words" );
    tabs->setCurrentIndex( 0 );
    for ( const auto& plugin : PluginInfo::available() ) {
        if ( plugin.name == "Search in directory" ) {
            REQUIRE_FALSE( plugin.field.isEmpty() );
            current()->setFilterPlugin( plugin );
        }
    }
    REQUIRE( current() == grepTab );
    REQUIRE( current()->plugins().filter.name == "Search in directory" );
    current()->focusSearchEdit();
    // The search box starts with the last remembered search.
    auto* query = qobject_cast<QComboBox*>( QApplication::focusWidget() );
    REQUIRE( query );
    query->setEditText( "needle" );
    QTest::keyClick( query, Qt::Key_Return );
    REQUIRE( waitUiState( [ & ] { return !current()->isSearching() && resultView(); } ) );

    auto* results = resultView();
    results->selectAll();
    const auto rows = results->getSelectedText().replace( "\r\n", "\n" ).split( '\n' );
    auto rowOf = [ & ]( const QString& prefix ) {
        for ( int i = 0; i < rows.size(); ++i ) {
            if ( QString( rows[ i ] ).remove( QRegularExpression( "^\\./" ) ).startsWith( prefix ) )
                return i;
        }
        return -1;
    };
    auto open = [ & ]( int row ) {
        const int height = results->fontMetrics().height();
        QTest::mouseDClick( results->viewport(), Qt::LeftButton, Qt::NoModifier,
                            QPoint( 80, row * height + height / 2 ) );
    };
    const auto bRow = rowOf( "b.log:4:" );
    const auto cRow = rowOf( "c.log:1:" );
    REQUIRE( bRow >= 0 );
    REQUIRE( cRow >= 0 );

    // A new file opens beside the grep tab, shows the line and ignores the remembered plugins.
    open( bRow );
    REQUIRE( ready( 3 ) );
    REQUIRE( tabs->currentIndex() == 1 );
    auto* bTab = current();
    REQUIRE( bTab != grepTab );
    REQUIRE( waitUiState( [ & ] { return mainView( bTab )->getSelectedText() == "needle in b"; } ) );
    // The new tab has no plugin: neither the filter that found the line nor the remembered "All words".
    REQUIRE( bTab->plugins().filter.path.isEmpty() );
    REQUIRE( bTab->plugins().main.path.isEmpty() );
    REQUIRE( tabs->widget( 0 ) == grepTab );

    // An open file only gets the focus and the line.
    tabs->setCurrentIndex( 0 );
    open( cRow );
    REQUIRE( waitUiState( [ & ] { return tabs->currentIndex() == 2; } ) );
    REQUIRE( tabs->count() == 3 );
    auto* cTab = current();
    REQUIRE( waitUiState( [ & ] { return mainView( cTab )->getSelectedText() == "needle in c"; } ) );

    mainView( bTab )->selectAndDisplayLine( 0_lnum );
    REQUIRE( mainView( bTab )->getSelectedText() == "one" );
    tabs->setCurrentIndex( 0 );
    open( bRow );
    REQUIRE( waitUiState( [ & ] { return current() == bTab; } ) );
    REQUIRE( tabs->count() == 3 );
    REQUIRE( waitUiState( [ & ] { return mainView( bTab )->getSelectedText() == "needle in b"; } ) );

    // The window keeps the plugin choice for files opened by the user.
    window.loadInitialFile( d, false );
    REQUIRE( ready( 4 ) );
    REQUIRE( current()->plugins().filter.name == "All words" );
}

SCENARIO( "A plugin with a window can tell the main window to open a file", "[ui][python][gui]" )
{
    if ( QStandardPaths::findExecutable( "python3" ).isEmpty() )
        return;
    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    auto write = [ & ]( const QString& name, const QByteArray& content ) {
        QFile file( dir.filePath( name ) );
        REQUIRE( file.open( QIODevice::WriteOnly ) );
        REQUIRE( file.write( content ) == content.size() );
        return QDir::cleanPath( file.fileName() );
    };
    const auto first = write( "first.log", "one\n" );
    const auto target = write( "target.log", "a\nb\nc\n" );
    // A stand-in for a Tk window: it answers the "gui" command like the window would.
    REQUIRE( QDir( dir.path() ).mkpath( "config/klogg/plugins" ) );
    write( "config/klogg/plugins/auto_gui.py",
           "PLUGIN_TYPE = 'filter'\nPLUGIN_NAME = 'Auto GUI'\nPLUGIN_RUNTIME = 'server'\n"
           "PLUGIN_GUI = 'Auto GUI window'\n"
           "import json, sys\nfor line in sys.stdin:\n"
           "    if json.loads(line)['mode'] == 'gui':\n"
           "        print(json.dumps({'openFile': " + QByteArray( QString( "'" + target + "'" ).toUtf8() )
               + ", 'line': 1}), flush=True)\n" );
    const auto config = qgetenv( "XDG_CONFIG_HOME" );
    qputenv( "XDG_CONFIG_HOME", dir.filePath( "config" ).toUtf8() );

    MainWindow window( WindowSession{ std::make_shared<Session>(), "Gui", 0 } );
    window.show();
    auto* tabs = window.findChild<TabbedCrawlerWidget*>();
    auto* menu = window.findChild<QMenu*>( "pluginsMenu" );
    REQUIRE( tabs );
    REQUIRE( menu );
    window.loadInitialFile( first, false );
    REQUIRE( waitUiState( [ & ] {
        return tabs->count() == 1 && !qobject_cast<CrawlerWidget*>( tabs->currentWidget() )->isLoading();
    } ) );
    QMetaObject::invokeMethod( menu, "aboutToShow" );
    QAction* choose = nullptr;
    for ( auto* item : menu->actions() ) {
        if ( item->text() == "Auto GUI" )
            choose = item;
    }
    qputenv( "XDG_CONFIG_HOME", config );
    REQUIRE( choose );
    choose->trigger();
    auto* source = qobject_cast<CrawlerWidget*>( tabs->currentWidget() );
    REQUIRE( source );
    source->showPluginGui();

    REQUIRE( waitUiState( [ & ] { return tabs->count() == 2; } ) );
    REQUIRE( tabs->currentIndex() == 1 );
    auto* opened = qobject_cast<CrawlerWidget*>( tabs->currentWidget() );
    REQUIRE( opened );
    REQUIRE( waitUiState( [ & ] {
        return !opened->isLoading() && opened->findChild<LogMainView*>()->getSelectedText() == "b";
    } ) );
}

SCENARIO( "Search in directory works in a klogg that has no files open", "[ui][python][standalone]" )
{
    if ( QStandardPaths::findExecutable( "python3" ).isEmpty() )
        return;
    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    QFile target( dir.filePath( "found.log" ) );
    REQUIRE( target.open( QIODevice::WriteOnly ) );
    target.write( "alpha\nbeta\nneedle here\n" );
    target.close();

    MainWindow window( WindowSession{ std::make_shared<Session>(), "Standalone", 0 } );
    window.show();
    auto* tabs = window.findChild<TabbedCrawlerWidget*>();
    auto* menu = window.findChild<QMenu*>( "pluginsMenu" );
    REQUIRE( tabs );
    REQUIRE( menu );
    REQUIRE( tabs->count() == 0 );
    QMetaObject::invokeMethod( menu, "aboutToShow" );
    QAction* choose = nullptr;
    for ( auto* item : menu->actions() ) {
        if ( item->text() == "Search in directory" )
            choose = item;
    }
    REQUIRE( choose );
    choose->trigger();

    // A blank tab appears with the plugin on and the folder box ready.
    REQUIRE( waitUiState( [ & ] { return tabs->count() == 1; } ) );
    auto current = [ tabs ] { return qobject_cast<CrawlerWidget*>( tabs->currentWidget() ); };
    REQUIRE( waitUiState( [ & ] { return !current()->isLoading(); } ) );
    REQUIRE( current()->plugins().filter.name == "Search in directory" );
    QLineEdit* folder = nullptr;
    for ( auto* edit : current()->findChildren<QLineEdit*>() ) {
        if ( edit->isVisible() && edit->text() == QDir::homePath() )
            folder = edit;
    }
    REQUIRE( folder );

    // Search another folder and open a hit from it.
    folder->setText( dir.path() );
    auto* query = current()->findChild<QComboBox*>();
    REQUIRE( query );
    for ( auto* box : current()->findChildren<QComboBox*>() ) {
        if ( box->isEditable() )
            query = box;
    }
    query->setEditText( "needle" );
    QTest::keyClick( query, Qt::Key_Return );
    AbstractLogView* results = nullptr;
    REQUIRE( waitUiState( [ & ] {
        for ( auto* view : current()->findChildren<AbstractLogView*>() ) {
            if ( !qobject_cast<LogMainView*>( view ) && !qobject_cast<FilteredView*>( view ) && view->isVisible() )
                results = view;
        }
        return results != nullptr;
    } ) );
    results->selectAll();
    REQUIRE( results->getSelectedText().replace( "\r\n", "\n" ) == "found.log:3:needle here" );
    const int height = results->fontMetrics().height();
    QTest::mouseDClick( results->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint( 80, height / 2 ) );
    REQUIRE( waitUiState( [ & ] { return tabs->count() == 2; } ) );
    REQUIRE( tabs->currentIndex() == 1 );
    REQUIRE( waitUiState( [ & ] {
        return !current()->isLoading() && current()->findChild<LogMainView*>()->getSelectedText() == "needle here";
    } ) );
    REQUIRE( current()->plugins().filter.path.isEmpty() );
}

SCENARIO( "A plugin file that starts with DISABLED is ignored", "[ui][python][disabled]" )
{
    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    REQUIRE( QDir( dir.path() ).mkpath( "config/klogg/plugins" ) );
    auto write = [ & ]( const QString& name, const QByteArray& content ) {
        QFile file( dir.filePath( "config/klogg/plugins/" + name ) );
        REQUIRE( file.open( QIODevice::WriteOnly ) );
        REQUIRE( file.write( content ) == content.size() );
        return file.fileName();
    };
    const auto declare = []( const QByteArray& name ) {
        return "PLUGIN_TYPE = \"filter\"\nPLUGIN_NAME = \"" + name + "\"\n";
    };
    // The word is not valid Python, which does not matter: a disabled script never runs.
    const auto off = write( "off.py", "DISABLED\n" + declare( "Switched off" ) );
    write( "off_with_reason.py", "DISABLED because it crashes\n" + declare( "Off with a reason" ) );
    write( "off_with_bom.py", "\xEF\xBB\xBF" "DISABLED\n" + declare( "Off with a BOM" ) );
    write( "on.py", declare( "Switched on" ) );
    // Only the word at the very start counts.
    write( "comment.py", "# DISABLED\n" + declare( "Commented" ) );
    write( "later.py", declare( "Later" ) + "DISABLED = 1\n" );
    write( "indented.py", " DISABLED\n" + declare( "Indented" ) );
    write( "lookalike.py", "DISABLED_NOTE = 1\n" + declare( "Lookalike" ) );

    const auto config = qgetenv( "XDG_CONFIG_HOME" );
    qputenv( "XDG_CONFIG_HOME", dir.filePath( "config" ).toUtf8() );
    QStringList names;
    for ( const auto& plugin : PluginInfo::available() ) {
        if ( plugin.path.startsWith( dir.path() ) )
            names << plugin.name;
    }
    names.sort();
    const auto direct = PluginInfo::read( off );
    qputenv( "XDG_CONFIG_HOME", config );

    REQUIRE( names == QStringList{ "Commented", "Indented", "Later", "Lookalike", "Switched on" } );
    REQUIRE( direct.type == PluginInfo::Type::Invalid );
}

SCENARIO( "Plugins can be turned off for the whole program", "[ui][python][noplugins]" )
{
    struct TurnOn {
        ~TurnOn() { PluginInfo::setEnabled( true ); }
    } turnOn;
    REQUIRE_FALSE( PluginInfo::available().isEmpty() );

    PluginInfo::setEnabled( false );
    REQUIRE_FALSE( PluginInfo::enabled() );
    // Nothing is listed, so nothing is read from the plugin folder or run.
    REQUIRE( PluginInfo::available().isEmpty() );

    MainWindow window( WindowSession{ std::make_shared<Session>(), "No plugins", 0 } );
    window.show();
    auto* menu = window.findChild<QMenu*>( "pluginsMenu" );
    auto* tabs = window.findChild<TabbedCrawlerWidget*>();
    REQUIRE( menu );
    REQUIRE( tabs );
    QMetaObject::invokeMethod( menu, "aboutToShow" );
    // One entry tells why the menu is empty. It cannot be chosen.
    REQUIRE( menu->actions().size() == 1 );
    REQUIRE( menu->actions().first()->text() == "Plugins are turned off" );
    REQUIRE_FALSE( menu->actions().first()->isEnabled() );

    QTemporaryFile file;
    REQUIRE( file.open() );
    file.write( "one\ntwo\n" );
    file.close();
    window.loadInitialFile( file.fileName(), false );
    REQUIRE( waitUiState( [ & ] {
        auto* crawler = qobject_cast<CrawlerWidget*>( tabs->currentWidget() );
        return tabs->count() == 1 && crawler && !crawler->isLoading();
    } ) );
    auto* crawler = qobject_cast<CrawlerWidget*>( tabs->currentWidget() );
    REQUIRE( crawler->plugins().main.path.isEmpty() );
    REQUIRE( crawler->plugins().filter.path.isEmpty() );

    // Turned on again, the same menu lists the plugins.
    PluginInfo::setEnabled( true );
    QMetaObject::invokeMethod( menu, "aboutToShow" );
    REQUIRE( menu->actions().size() > 3 );
}
