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

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTemporaryFile>
#include <QTest>
#include <QTimer>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <qglobal.h>
#include <qnamespace.h>
#include <qtestmouse.h>

#include "savedsearches.h"
#include "session.h"
#include "test_utils.h"

#include "logdata.h"
#include "logfiltereddata.h"

#include "crawlerwidget.h"

static const qint64 SL_NB_LINES = 100LL;

namespace {
bool generateDataFiles( QTemporaryFile& file )
{
    char newLine[ 90 ];

    if ( file.open() ) {
        for ( int i = 0; i < SL_NB_LINES; i++ ) {
            snprintf( newLine, 89,
                      "LOGDATA \t is a part of glogg, we are going to test it thoroughly, this is "
                      "line %06d",
                      i );
            file.write( newLine, static_cast<qint64>( qstrlen( newLine ) ) );
#ifdef Q_OS_WIN
            file.write( "\r\n", 2 );
#else
            file.write( "\n", 1 );
#endif
        }
        file.flush();
    }

    return true;
}

} // namespace

struct CrawlerWidgetPrivate {
};

template <>
struct CrawlerWidget::access_by<CrawlerWidgetPrivate> {
    std::unique_ptr<CrawlerWidget> crawler;

    bool isLoadingFinished()
    {
        return !crawler->loadingInProgress_;
    }

    LinesCount getLogNbLines()
    {
        return crawler->logData_->getNbLine();
    }

    LinesCount getLogFilteredNbLines()
    {
        return crawler->logFilteredData_->getNbLine();
    }

    void selectAllInMainView()
    {
        crawler->logMainView_->selectAll();
    }

    void selectAllInFilteredView()
    {
        crawler->filteredView_->selectAll();
    }

    QString mainViewSelectedText()
    {
        return crawler->logMainView_->getSelectedText();
    }

    QString pluginSourceText()
    {
        REQUIRE( waitUiState( [ & ]() { return crawler->stopButton_->isHidden(); } ) );
        REQUIRE( crawler->logMainView_->isVisible() );
        crawler->logMainView_->selectAll();
        return mainViewSelectedText().replace( "\r\n", "\n" );
    }

    QString filteredViewSelectedText()
    {
        return crawler->filteredView_->getSelectedText();
    }

    void setSearchPattern( const QString& pattern )
    {
        QTest::keyClicks( crawler->searchLineEdit_, pattern );
    }

    void enableCaseSensitiveSearch()
    {
        if ( !crawler->matchCaseButton_->isChecked() ) {
            QTest::mouseClick( crawler->matchCaseButton_, Qt::LeftButton );
            QTest::qWait( 100 );
        }
    }

    void enableInverseMatch()
    {
        if ( !crawler->inverseButton_->isChecked() ) {
            QTest::mouseClick( crawler->inverseButton_, Qt::LeftButton );
            QTest::qWait( 100 );
        }
    }

    void enableBooleanCombinationMode()
    {
        if ( !crawler->booleanButton_->isChecked() ) {
            QTest::mouseClick( crawler->booleanButton_, Qt::LeftButton );
            QTest::qWait( 100 );
        }
    }

    void runSearch()
    {
        QTest::mouseClick( crawler->searchButton_, Qt::LeftButton );

        QTest::qWait( 100 );

        waitUiState( [ & ]() { return crawler->stopButton_->isHidden(); } );
    }

    void choosePlugin( const QString& name )
    {
        for ( const auto& plugin : PluginInfo::available() ) {
            if ( plugin.name == name ) {
                crawler->setFilterPlugin( plugin );
                REQUIRE( crawler->filterPluginLabel_->text() == name );
                REQUIRE( crawler->filterPluginLabel_->isVisible() );
                return;
            }
        }
        FAIL( "Plugin was not discovered" );
    }

    void chooseScript( const QString& script )
    {
        crawler->setFilterPlugin( PluginInfo::read( script ) );
    }

    void searchOptions( bool matchCase, bool regex )
    {
        REQUIRE( crawler->matchCaseButton_->isVisible() );
        REQUIRE( crawler->useRegexpButton_->isVisible() );
        crawler->matchCaseButton_->setChecked( matchCase );
        crawler->useRegexpButton_->setChecked( regex );
    }

    // Match case, Use regex, Inverse and Boolean, in the order of the search bar.
    void allOptions( bool matchCase, bool regex, bool inverse, bool boolean )
    {
        crawler->matchCaseButton_->setChecked( matchCase );
        crawler->useRegexpButton_->setChecked( regex );
        crawler->inverseButton_->setChecked( inverse );
        crawler->booleanButton_->setChecked( boolean );
    }

    QString visibleOptions() const
    {
        QString shown;
        shown += crawler->matchCaseButton_->isVisible() ? "c" : "-";
        shown += crawler->useRegexpButton_->isVisible() ? "r" : "-";
        shown += crawler->inverseButton_->isVisible() ? "i" : "-";
        shown += crawler->booleanButton_->isVisible() ? "b" : "-";
        return shown;
    }

    void searchFor( const QString& pattern )
    {
        crawler->searchLineEdit_->setEditText( pattern );
        runSearch();
        REQUIRE( crawler->stopButton_->isHidden() );
    }

    QString pluginOutput( const QString& pattern )
    {
        searchFor( pattern );
        if ( !crawler->pluginView_ )
            return crawler->pluginMessage_->text();
        // Qt can show a newly added widget one event loop turn after indexing finishes.
        REQUIRE( waitUiState( [ & ]() { return crawler->pluginView_->isVisible(); } ) );
        REQUIRE( crawler->tabbedFilteredView_->isHidden() );
        crawler->pluginView_->selectAll();
        return crawler->pluginView_->getSelectedText().replace( "\r\n", "\n" );
    }

    bool yellowOnRow( bool results, int row )
    {
        auto* view = results ? crawler->pluginView_.get() : crawler->logMainView_;
        const int height = view->fontMetrics().height();
        const auto topPixel = ( row - static_cast<int>( view->getTopLine().get() ) ) * height;
        const auto image = view->viewport()->grab( QRect( 0, topPixel, 240, height ) ).toImage();
        for ( int y = 1; y < image.height() - 1; ++y )
            for ( int x = 0; x < image.width(); ++x )
                if ( image.pixelColor( x, y ) == Qt::yellow )
                    return true;
        return false;
    }

    LineNumber clickPluginRow( int row )
    {
        auto* view = crawler->pluginView_.get();
        REQUIRE( view );
        const int height = view->fontMetrics().height();
        const QPoint point( 80, row * height + height / 2 );
        REQUIRE( view->viewport()->rect().contains( point ) );
        QTest::mouseClick( view->viewport(), Qt::LeftButton, Qt::NoModifier, point );
        return crawler->currentLineNumber_;
    }

    void setField( const QString& text )
    {
        REQUIRE( crawler->fieldEdit_->isVisible() );
        crawler->fieldEdit_->setText( text );
    }

    void doubleClickPluginRow( int row )
    {
        auto* view = crawler->pluginView_.get();
        REQUIRE( view );
        const int height = view->fontMetrics().height();
        const QPoint point( 80, row * height + height / 2 );
        REQUIRE( view->viewport()->rect().contains( point ) );
        QTest::mouseDClick( view->viewport(), Qt::LeftButton, Qt::NoModifier, point );
    }

    void checkSelection( const QString& expected, int resultRow )
    {
        QTest::qWait( 30 );
        REQUIRE( crawler->pluginView_->getSelectedText() == expected );
        REQUIRE( mainViewSelectedText() == expected );
        auto highlighted = []( AbstractLogView* view, int row ) {
            auto* area = view->viewport();
            const auto image = area->grab().toImage();
            const auto y = ( row + 0.5 ) * view->fontMetrics().height() * image.devicePixelRatio();
            return image.pixelColor( image.width() - 15, static_cast<int>( y ) )
                   == area->palette().color( QPalette::Highlight );
        };
        REQUIRE( highlighted( crawler->pluginView_.get(), resultRow ) );
        const auto offset = crawler->currentLineNumber_ - crawler->logMainView_->getTopLine();
        REQUIRE( highlighted( crawler->logMainView_, static_cast<int>( offset.get() ) ) );
    }

    QString visibleResults( int mode )
    {
        REQUIRE( crawler->visibilityBox_->isVisible() );
        crawler->visibilityBox_->setCurrentIndex( mode );
        QTest::qWait( 30 );
        AbstractLogView* view = mode == 1 ? crawler->filteredView_ : crawler->pluginView_.get();
        REQUIRE( view );
        REQUIRE( view->isVisible() );
        view->selectAll();
        return view->getSelectedText().replace( "\r\n", "\n" );
    }

    bool offset( const QString& input ) { return crawler->jumpToOffset( input ); }
    LineNumber selectedRow() const { return crawler->currentLineNumber_; }

    void clickMainMarker( int row )
    {
        auto* area = crawler->logMainView_->viewport();
        const int height = area->fontMetrics().height();
        QTest::mouseClick( area, Qt::LeftButton, Qt::NoModifier, QPoint( 5, row * height + height / 2 ) );
    }

    void checkMainMarker( int row, const QColor& expected )
    {
        auto* area = crawler->logMainView_->viewport();
        const int height = area->fontMetrics().height();
        const auto image = area->grab( QRect( 0, row * height, 11, height ) ).toImage();
        const auto color = image.pixelColor( image.width() / 2, image.height() / 2 );
        INFO( "Row " << row << " expected " << expected.name().toStdString()
                      << " got " << color.name().toStdString() );
        REQUIRE( color == expected );
    }

    void markSource( LineNumber line ) { crawler->markLinesFromMain( { line } ); }
    void markResult( LineNumber line ) { crawler->pluginView_->markLines( { line } ); }
    PluginServer* server() const { return crawler->server_.get(); }

    void stopPlugin()
    {
        crawler->searchLineEdit_->setEditText( "wait" );
        crawler->searchButton_->click();
        QTest::qWait( 100 );
        REQUIRE_FALSE( crawler->stopButton_->isHidden() );
        QTest::mouseClick( crawler->stopButton_, Qt::LeftButton );
        REQUIRE( crawler->stopButton_->isHidden() );
        REQUIRE_FALSE( crawler->pythonFilter_ );
    }

    void render()
    {
        crawler->grab();
    }
};

using CrawlerWidgetVisitor = CrawlerWidget::access_by<CrawlerWidgetPrivate>;

TEST_CASE( "Python filter names come from a literal or the file name", "[ui][python]" )
{
    QTemporaryFile plugin( QDir::tempPath() + "/test XXXXXX.numbered.py" );
    REQUIRE( plugin.open() );
    const auto path = plugin.fileName();
    const auto fallback = QFileInfo( path ).fileName();

    SECTION( "missing and unknown types cannot activate a plugin" )
    {
        plugin.write( "PLUGIN_TYPE = 'unknown'\n" );
        plugin.close();
        REQUIRE( PluginInfo::read( path ).type == PluginInfo::Type::Invalid );
    }
    SECTION( "a UTF-8 declaration needs no plugin execution" )
    {
        plugin.write( "#!/usr/bin/env python3\r\nimport unavailable_module\r\n"
                      "PLUGIN_TYPE = 'main'\r\nPLUGIN_NAME = '  Mój filtr  '  # label\r\n" );
        plugin.close();
        REQUIRE( PluginInfo::read( path ).type == PluginInfo::Type::Main );
        REQUIRE( PluginInfo::read( path ).name == QString::fromUtf8( "Mój filtr" ) );
    }
    SECTION( "a missing or commented name preserves the full file name" )
    {
        plugin.write( "# PLUGIN_NAME = 'hidden'\nprint('test')\n" );
        plugin.close();
        REQUIRE( PluginInfo::read( path ).name == fallback );
    }
    SECTION( "blank names use the file name" )
    {
        plugin.write( "PLUGIN_NAME=\"  \"\n" );
        plugin.close();
        REQUIRE( PluginInfo::read( path ).name == fallback );
    }
    SECTION( "expressions are not evaluated" )
    {
        plugin.write( "PLUGIN_NAME = 'prefix' + 'suffix'\n" );
        plugin.close();
        REQUIRE( PluginInfo::read( path ).name == fallback );
    }
    SECTION( "search options are named one by one and unknown words are ignored" )
    {
        const auto read = [ & ]( const QByteArray& value ) {
            QFile file( path );
            REQUIRE( file.open( QIODevice::WriteOnly | QIODevice::Truncate ) );
            file.write( "PLUGIN_TYPE = 'filter'\nPLUGIN_SEARCH_OPTIONS = '" + value + "'\n" );
            file.close();
            return PluginInfo::read( path ).searchOptions;
        };
        auto options = read( "" );
        REQUIRE_FALSE( ( options.matchCase || options.regex || options.inverse || options.boolean ) );
        options = read( "case regex" );
        REQUIRE( ( options.matchCase && options.regex ) );
        REQUIRE_FALSE( ( options.inverse || options.boolean ) );
        options = read( "  boolean   inverse future-option " );
        REQUIRE( ( options.inverse && options.boolean ) );
        REQUIRE_FALSE( ( options.matchCase || options.regex ) );
        options = read( "case" );
        REQUIRE( options.matchCase );
        REQUIRE_FALSE( ( options.regex || options.inverse || options.boolean ) );
    }
}

SCENARIO( "Go to offset locates bytes in a text document", "[ui][offset]" )
{
    QTemporaryFile file;
    REQUIRE( file.open() );
    const QByteArray text = QByteArray( "0123456789A\r\n" ) + QString::fromUtf8( "a\tż🙂!" ).toUtf8()
                            + "\n" + QByteArray( 1000000, 'x' ) + "Z";
    REQUIRE( file.write( text ) == text.size() );
    file.close();
    Session session;
    CrawlerWidgetVisitor visitor;
    visitor.crawler.reset( static_cast<CrawlerWidget*>(
        session.open( file.fileName(), [] { return new CrawlerWidget(); } ) ) );
    REQUIRE( waitUiState( [ & ] { return visitor.isLoadingFinished(); } ) );
    visitor.crawler->resize( 900, 800 );
    visitor.crawler->show();
    visitor.crawler->setEncoding( 106 ); // UTF-8
    REQUIRE( visitor.offset( "0" ) );
    REQUIRE( visitor.mainViewSelectedText() == "0" );
    REQUIRE( visitor.offset( "010" ) );
    REQUIRE( visitor.mainViewSelectedText() == "A" );
    REQUIRE( visitor.offset( "0x0A" ) );
    REQUIRE( visitor.mainViewSelectedText() == "A" );
    REQUIRE( visitor.offset( "12" ) );
    REQUIRE( visitor.selectedRow() == 0_lnum );
    REQUIRE( visitor.offset( "13" ) );
    REQUIRE( visitor.mainViewSelectedText() == "a" );
    REQUIRE( visitor.offset( "0X10" ) );
    REQUIRE( visitor.mainViewSelectedText() == QString::fromUtf8( "ż" ) );
    REQUIRE( visitor.offset( "19" ) );
    REQUIRE( visitor.mainViewSelectedText() == QString::fromUtf8( "🙂" ) );
    visitor.crawler->textWrapSet( true );
    REQUIRE( visitor.offset( QString::number( text.size() - 1 ) ) );
    REQUIRE_FALSE( visitor.crawler->isTextWrapEnabled() );
    auto* view = visitor.crawler->findChild<LogMainView*>();
    REQUIRE( view );
    const auto image = view->viewport()->grab().toImage();
    const auto highlight = view->viewport()->palette().color( QPalette::Highlight );
    bool visible = false;
    const auto y = static_cast<int>( 2.5 * view->fontMetrics().height() * image.devicePixelRatio() );
    for ( int x = 0; x < image.width(); ++x )
        visible |= image.pixelColor( x, y ) == highlight;
    REQUIRE( visible );
    REQUIRE( visitor.selectedRow() == 2_lnum );
    REQUIRE( visitor.mainViewSelectedText() == "Z" );
    REQUIRE_FALSE( visitor.offset( QString::number( text.size() ) ) );
    for ( const auto* bad : { "", "-1", "0x", "0xzz", "1.5", "0xFFFFFFFFFFFFFFFF" } )
        REQUIRE_FALSE( visitor.offset( bad ) );
    REQUIRE( visitor.mainViewSelectedText() == "Z" );
}

SCENARIO( "Main view uses the same marker colors for native and plugin searches", "[ui][markers]" )
{
    QTemporaryFile file;
    REQUIRE( file.open() );
    file.write( "a\nb\nhit\nc\nd\n" );
    file.close();
    Session session;
    CrawlerWidgetVisitor visitor;
    visitor.crawler.reset( static_cast<CrawlerWidget*>(
        session.open( file.fileName(), [] { return new CrawlerWidget(); } ) ) );
    REQUIRE( waitUiState( [ & ] { return visitor.isLoadingFinished(); } ) );
    visitor.crawler->resize( 900, 800 );
    visitor.crawler->show();

    SECTION( "Built-in search" )
    {
        visitor.searchFor( "hit" );
    }
    SECTION( "Plugin search" )
    {
        if ( QStandardPaths::findExecutable( "python3" ).isEmpty() )
            return;
        visitor.choosePlugin( "All words" );
        REQUIRE( visitor.pluginOutput( "hit" ) == "hit" );
    }

    visitor.checkMainMarker( 2, Qt::red );
    visitor.clickMainMarker( 3 );
    visitor.checkMainMarker( 3, QColor( "dodgerblue" ) );
    visitor.clickMainMarker( 2 );
    visitor.checkMainMarker( 2, QColor( "violet" ) );
    visitor.clickMainMarker( 2 );
    visitor.checkMainMarker( 2, Qt::red );
    visitor.searchFor( "missing" );
    visitor.checkMainMarker( 2, Qt::white );
    visitor.checkMainMarker( 3, QColor( "dodgerblue" ) );
}

SCENARIO( "Python filters in the results pane", "[ui][python]" )
{
    if ( QStandardPaths::findExecutable( "python3" ).isEmpty() ) {
        WARN( "Skipping Python filters because python3 is unavailable" );
        return;
    }

    QTemporaryFile file;
    REQUIRE( file.open() );
    file.write( "a\nb\n-hit me\nc\nd\nskip\n" );
    file.write( QByteArray( "other\n" ).repeated( 99 ) );
    file.write( "e\nf\n-hit me\n--\n42:h\n" );
    file.write( "id=123 id=456\n{\"http\":{\"status\":404}}\n" );
    file.close();

    Session session;
    CrawlerWidgetVisitor visitor;
    visitor.crawler.reset( static_cast<CrawlerWidget*>(
        session.open( file.fileName(), []() { return new CrawlerWidget(); } ) ) );
    REQUIRE( waitUiState( [ & ]() { return visitor.isLoadingFinished(); } ) );
    visitor.crawler->resize( 900, 800 );
    visitor.crawler->setSizes( { 350, 450 } );
    visitor.crawler->show();

    SECTION( "Plugin matches and source marks share the normal visibility selector" )
    {
        visitor.choosePlugin( "All words" );
        visitor.markSource( 5_lnum );
        REQUIRE( visitor.pluginOutput( "hit" ) == "-hit me\nskip\n-hit me" );
        REQUIRE( visitor.clickPluginRow( 1 ) == 5_lnum );
        visitor.markResult( 0_lnum );
        REQUIRE( visitor.visibleResults( 1 ) == "-hit me\nskip" );
        REQUIRE( visitor.visibleResults( 2 ) == "-hit me\n-hit me" );
        REQUIRE( visitor.visibleResults( 0 ) == "-hit me\nskip\n-hit me" );
        visitor.markResult( 1_lnum );
        REQUIRE( visitor.visibleResults( 1 ) == "-hit me" );
        visitor.crawler->setFilterPlugin( {} );
        REQUIRE( visitor.getLogFilteredNbLines() == 1_lcount );
    }

    SECTION( "grep preserves context and separators, handles errors and returns to native search" )
    {
        if ( QStandardPaths::findExecutable( "grep" ).isEmpty() ) {
            WARN( "Skipping context filter because grep is unavailable" );
            return;
        }
        visitor.choosePlugin( "grep -C2" );
        REQUIRE( visitor.pluginOutput( "-hit me" )
                 == "a\nb\n-hit me\nc\nd\n--\ne\nf\n-hit me\n--\n42:h" );
        visitor.render();
        REQUIRE( visitor.clickPluginRow( 2 ) == 2_lnum );
        REQUIRE( visitor.clickPluginRow( 8 ) == 107_lnum );
        REQUIRE( visitor.mainViewSelectedText() == "-hit me" );
        REQUIRE( visitor.crawler->getTopLine() > 0_lnum );
        REQUIRE( visitor.clickPluginRow( 7 ) == 106_lnum );
        REQUIRE( visitor.mainViewSelectedText() == "f" );
        REQUIRE( visitor.clickPluginRow( 5 ) == 106_lnum ); // Group separator
        REQUIRE( visitor.clickPluginRow( 9 ) == 108_lnum ); // Actual "--" line
        REQUIRE( visitor.clickPluginRow( 10 ) == 109_lnum );
        REQUIRE( visitor.clickPluginRow( 0 ) == 0_lnum );
        REQUIRE( visitor.mainViewSelectedText() == "a" );
        REQUIRE( visitor.pluginOutput( "absent" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "[" ).contains( "grep" ) );
        visitor.crawler->setFilterPlugin( {} );
        visitor.searchFor( "skip" );
        REQUIRE( visitor.getLogFilteredNbLines() == 1_lcount );
    }

    SECTION( "bundled filters advertise their names and link results to the source" )
    {
        visitor.choosePlugin( "All words" );
        visitor.allOptions( false, false, false, false );
        REQUIRE( visitor.pluginOutput( "ME hit" ) == "-hit me\n-hit me" );
        visitor.render();
        REQUIRE( visitor.clickPluginRow( 1 ) == 107_lnum );

        visitor.choosePlugin( "Word sequence" );
        visitor.searchOptions( false, false );
        REQUIRE( visitor.pluginOutput( "HIT me skip" ) == "-hit me\nc\nd\nskip" );
        visitor.render();
        REQUIRE( visitor.yellowOnRow( true, 0 ) );
        REQUIRE_FALSE( visitor.yellowOnRow( true, 1 ) );
        REQUIRE( visitor.yellowOnRow( true, 3 ) );
        REQUIRE( visitor.clickPluginRow( 0 ) == 2_lnum );
        visitor.render();
        REQUIRE( visitor.yellowOnRow( false, 2 ) );
        REQUIRE_FALSE( visitor.yellowOnRow( false, 3 ) );
        REQUIRE( visitor.clickPluginRow( 1 ) == 3_lnum );
        REQUIRE( visitor.clickPluginRow( 3 ) == 5_lnum );
        REQUIRE( visitor.pluginOutput( R"("HIT me" skip)" ) == "-hit me\nc\nd\nskip" );
        REQUIRE( visitor.pluginOutput( R"("me c")" ) == "No output." );
        REQUIRE( visitor.pluginOutput( R"("hit  me")" ) == "No output." );
        REQUIRE( visitor.pluginOutput( R"("hit me)" ).contains( "Missing closing" ) );
        REQUIRE( visitor.pluginOutput( R"(\"status\")" ) == R"({"http":{"status":404}})" );
        REQUIRE( visitor.pluginOutput( "hit ME" ) == "-hit me\n-hit me" );
        REQUIRE( visitor.pluginOutput( "456 123" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "id= id=" ) == "id=123 id=456" );

        REQUIRE( visitor.pluginOutput( "H.T skip" ) == "No output." );
        visitor.searchOptions( true, false );
        REQUIRE( visitor.pluginOutput( "HIT me" ) == "No output." );
        visitor.searchOptions( true, true );
        REQUIRE( visitor.pluginOutput( "H.T skip" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "h.t ^skip$" ) == "-hit me\nc\nd\nskip" );
        visitor.searchOptions( false, true );
        REQUIRE( visitor.pluginOutput( R"seq("id=\d+ id=(456|789)" status)seq" )
                 == "id=123 id=456\n{\"http\":{\"status\":404}}" );
        REQUIRE( visitor.pluginOutput( "H.T ^skip$" ) == "-hit me\nc\nd\nskip" );
        REQUIRE( visitor.pluginOutput( "[" ).contains( "Invalid regex" ) );

        visitor.choosePlugin( "Fold repeats" );
        REQUIRE( visitor.pluginOutput( "other" ) == "99x other" );
        visitor.render();
        REQUIRE( visitor.clickPluginRow( 0 ) == 6_lnum );

        visitor.choosePlugin( "JSON field" );
        REQUIRE( visitor.pluginOutput( "http.status" ) == "404" );
        visitor.render();
        REQUIRE( visitor.clickPluginRow( 0 ) == 111_lnum );

        visitor.choosePlugin( "Regex extract" );
        REQUIRE( visitor.pluginOutput( "id=(\\d+)" ) == "123\n456" );
        visitor.render();
        REQUIRE( visitor.clickPluginRow( 1 ) == 110_lnum );
        REQUIRE( visitor.pluginOutput( "[" ).contains( "Invalid regex" ) );
    }

    SECTION( "a filter shows only the search options it declares" )
    {
        visitor.searchFor( "hit" );
        REQUIRE( visitor.visibleOptions() == "crib" );
        visitor.choosePlugin( "All words" );
        REQUIRE( visitor.visibleOptions() == "crib" );
        visitor.choosePlugin( "grep -C2" );
        REQUIRE( visitor.visibleOptions() == "cri-" );
        visitor.choosePlugin( "Fold repeats" );
        REQUIRE( visitor.visibleOptions() == "cri-" );
        visitor.choosePlugin( "Word sequence" );
        REQUIRE( visitor.visibleOptions() == "cr--" );
        visitor.choosePlugin( "Regex extract" );
        REQUIRE( visitor.visibleOptions() == "c---" );
        visitor.choosePlugin( "JSON field" );
        REQUIRE( visitor.visibleOptions() == "----" );
        visitor.crawler->setFilterPlugin( {} );
        REQUIRE( visitor.visibleOptions() == "crib" );
    }

    SECTION( "All words follows match case, regex, inverse and boolean" )
    {
        visitor.choosePlugin( "All words" );
        visitor.allOptions( false, false, false, false );
        REQUIRE( visitor.pluginOutput( "HIT ME" ) == "-hit me\n-hit me" );
        REQUIRE( visitor.pluginOutput( "h.t" ) == "No output." );

        visitor.allOptions( true, false, false, false );
        REQUIRE( visitor.pluginOutput( "HIT ME" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "hit me" ) == "-hit me\n-hit me" );

        visitor.allOptions( false, true, false, false );
        REQUIRE( visitor.pluginOutput( "H.T m." ) == "-hit me\n-hit me" );
        REQUIRE( visitor.pluginOutput( "[" ).contains( "Invalid regex" ) );

        visitor.allOptions( false, false, true, false );
        REQUIRE( visitor.pluginOutput( "other" )
                 == "a\nb\n-hit me\nc\nd\nskip\ne\nf\n-hit me\n--\n42:h\nid=123 id=456\n"
                    "{\"http\":{\"status\":404}}" );

        visitor.allOptions( false, false, false, true );
        REQUIRE( visitor.pluginOutput( R"("hit" or "skip")" ) == "-hit me\nskip\n-hit me" );
        REQUIRE( visitor.pluginOutput( R"("hit" | "SKIP")" ) == "-hit me\nskip\n-hit me" );
        REQUIRE( visitor.pluginOutput( R"("hit" and not("me"))" ) == "No output." );
        REQUIRE( visitor.pluginOutput( R"(("id=" or "status") & not("456"))" )
                 == "{\"http\":{\"status\":404}}" );
        REQUIRE( visitor.pluginOutput( R"("skip" or "hit" and "nothing")" ) == "skip" );
        REQUIRE( visitor.pluginOutput( R"("hit me" and "\"status\"")" ) == "No output." );
        REQUIRE( visitor.pluginOutput( R"("\"status\"" and "http")" )
                 == "{\"http\":{\"status\":404}}" );
        REQUIRE( visitor.pluginOutput( "hit" ).contains( "double quotes" ) );
        REQUIRE( visitor.pluginOutput( R"("hit" "me")" ).contains( "join patterns" ) );
        REQUIRE( visitor.pluginOutput( R"("hit" and)" ).contains( "ends too early" ) );
        REQUIRE( visitor.pluginOutput( R"(("hit")" ).contains( "closing parenthesis" ) );
        REQUIRE( visitor.pluginOutput( R"("hit)" ).contains( "closing double quote" ) );

        // The options work together: regex, match case and a boolean expression.
        visitor.allOptions( true, true, false, true );
        REQUIRE( visitor.pluginOutput( R"(not("^[a-z]") and not("-"))" )
                 == "42:h\n{\"http\":{\"status\":404}}" );
    }

    SECTION( "grep follows match case, regex and inverse" )
    {
        if ( QStandardPaths::findExecutable( "grep" ).isEmpty() ) {
            WARN( "Skipping context filter because grep is unavailable" );
            return;
        }
        const QString hits = "a\nb\n-hit me\nc\nd\n--\ne\nf\n-hit me\n--\n42:h";
        visitor.choosePlugin( "grep -C2" );
        visitor.allOptions( false, false, false, false );
        REQUIRE( visitor.pluginOutput( "-HIT ME" ) == hits );
        REQUIRE( visitor.pluginOutput( "-hit (me|you)" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "[" ).contains( "No output" ) );

        visitor.allOptions( true, false, false, false );
        REQUIRE( visitor.pluginOutput( "-HIT ME" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "-hit me" ) == hits );

        visitor.allOptions( false, true, false, false );
        REQUIRE( visitor.pluginOutput( "-HIT (me|you)" ) == hits );
        REQUIRE( visitor.pluginOutput( "[" ).contains( "grep" ) );

        visitor.allOptions( false, false, true, false );
        REQUIRE( visitor.pluginOutput( "other" )
                 == "a\nb\n-hit me\nc\nd\nskip\nother\nother\n--\nother\nother\ne\nf\n-hit me\n"
                    "--\n42:h\nid=123 id=456\n{\"http\":{\"status\":404}}" );
    }

    SECTION( "Fold repeats and Regex extract follow the search options" )
    {
        visitor.choosePlugin( "Fold repeats" );
        visitor.allOptions( false, false, false, false );
        REQUIRE( visitor.pluginOutput( "OTHER" ) == "99x other" );
        REQUIRE( visitor.pluginOutput( "oth.r" ) == "No output." );

        visitor.allOptions( true, false, false, false );
        REQUIRE( visitor.pluginOutput( "OTHER" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "other" ) == "99x other" );

        visitor.allOptions( false, true, false, false );
        REQUIRE( visitor.pluginOutput( "^OTH.R$" ) == "99x other" );
        REQUIRE( visitor.pluginOutput( "[" ).contains( "Invalid regex" ) );

        visitor.allOptions( false, false, true, false );
        const auto others = visitor.pluginOutput( "other" );
        REQUIRE( others.startsWith( "1x a\n1x b\n1x -hit me\n" ) );
        REQUIRE_FALSE( others.contains( "99x" ) );
        REQUIRE( others.endsWith( "1x id=123 id=456\n1x {\"http\":{\"status\":404}}" ) );

        visitor.choosePlugin( "Regex extract" );
        visitor.allOptions( false, false, false, false );
        REQUIRE( visitor.pluginOutput( "ID=(\\d+)" ) == "123\n456" );
        visitor.allOptions( true, false, false, false );
        REQUIRE( visitor.pluginOutput( "ID=(\\d+)" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "id=(\\d+)" ) == "123\n456" );
    }

    SECTION( "a numbered plugin can link reordered output and leave generated rows unlinked" )
    {
        QTemporaryFile plugin( QDir::tempPath() + "/test XXXXXX.numbered.py" );
        REQUIRE( plugin.open() );
        plugin.write( "PLUGIN_TYPE = 'filter'\nprint('6:summary\\ngenerated\\n999:outside\\n0:invalid\\n2:detail')\n" );
        plugin.close();
        visitor.chooseScript( plugin.fileName() );
        REQUIRE( visitor.pluginOutput( "test" ) == "summary\ngenerated\noutside\ninvalid\ndetail" );
        visitor.render();
        REQUIRE( visitor.clickPluginRow( 0 ) == 5_lnum );
        REQUIRE( visitor.mainViewSelectedText() == "skip" );
        REQUIRE( visitor.clickPluginRow( 1 ) == 5_lnum );
        REQUIRE( visitor.clickPluginRow( 2 ) == 5_lnum );
        REQUIRE( visitor.clickPluginRow( 3 ) == 5_lnum );
        REQUIRE( visitor.clickPluginRow( 4 ) == 1_lnum );
        REQUIRE( visitor.mainViewSelectedText() == "b" );
    }

    SECTION( "a custom parser receives the raw pattern and input and can be stopped" )
    {
        QTemporaryFile plugin( QDir::tempPath() + "/test plugin XXXXXX.py" );
        REQUIRE( plugin.open() );
        plugin.write( "PLUGIN_TYPE = 'filter'\nimport sys, time\n"
                      "if sys.argv[1] == 'wait': time.sleep(30)\n"
                      "if sys.argv[1] == 'error': sys.exit('parser failed')\n"
                      "print(sys.argv[1], sys.stdin.readline().strip(), '\\u017c')\n" );
        plugin.close();
        visitor.chooseScript( plugin.fileName() );
        visitor.stopPlugin();
        REQUIRE( visitor.pluginOutput( "error" ) == "parser failed" );
        REQUIRE( visitor.pluginOutput( "[ $HOME ; ' \"" )
                 == QString::fromUtf8( "[ $HOME ; ' \" a \u017c" ) );
        REQUIRE( visitor.pluginOutput( "6:plain" ) == QString::fromUtf8( "6:plain a \u017c" ) );
        visitor.render();
        REQUIRE( visitor.clickPluginRow( 0 ) == 0_lnum );
    }
}

SCENARIO( "A JSON server keeps a per-document formatted snapshot", "[ui][python][json]" )
{
    if ( QStandardPaths::findExecutable( "python3" ).isEmpty() )
        return;
    QTemporaryFile file;
    REQUIRE( file.open() );
    file.write( R"({"items":[{"id":42,"name":"Ada"}],"userId":42,"link":{"$ref":"#/items/0"}})" );
    file.close();
    Session session;
    PluginSelection plugins;
    plugins.toggle( PluginInfo::read( ":/plugins/json_view.numbered.py" ), true );
    REQUIRE( plugins.main.server );
    CrawlerWidgetVisitor visitor;
    visitor.crawler.reset( static_cast<CrawlerWidget*>( session.open(
        file.fileName(), [ & ] { return new CrawlerWidget( nullptr, plugins ); } ) ) );
    REQUIRE( waitUiState( [ & ] { return visitor.isLoadingFinished(); } ) );
    visitor.crawler->resize( 900, 800 );
    visitor.crawler->show();
    const auto rows = visitor.pluginSourceText().split( '\n' );
    REQUIRE( rows.size() == 12 );
    auto* server = visitor.server();
    REQUIRE( server );
    REQUIRE( file.open() );
    REQUIRE( file.resize( 0 ) );
    file.close();
    REQUIRE( visitor.pluginOutput( "ref:42" ) == rows.at( 7 ) );
    REQUIRE( visitor.pluginOutput( "ref:#/items/0" ) == rows.at( 7 ) + "\n" + rows.at( 9 ) );
    visitor.checkMainMarker( 7, Qt::red );
    visitor.checkMainMarker( 9, Qt::red );
    REQUIRE( visitor.clickPluginRow( 1 ) == 9_lnum );
    visitor.checkSelection( rows.at( 9 ), 1 );
    REQUIRE( visitor.clickPluginRow( 0 ) == 7_lnum );
    visitor.checkSelection( rows.at( 7 ), 0 );
    server->selectLineRequested( 2 );
    REQUIRE( visitor.mainViewSelectedText() == rows.at( 2 ) );
    server->selectLineRequested( -1 );
    server->selectLineRequested( rows.size() );
    REQUIRE( visitor.mainViewSelectedText() == rows.at( 2 ) );
    REQUIRE( visitor.pluginOutput( "path:/items/0/name" ) == rows.at( 4 ) );
    REQUIRE( visitor.visibleOptions() == "cri-" );

    // The options apply to text. Exact queries are not changed by them.
    visitor.allOptions( false, false, false, false );
    REQUIRE( visitor.pluginOutput( "ada" ) == rows.at( 4 ) );
    visitor.allOptions( true, false, false, false );
    REQUIRE( visitor.pluginOutput( "ada" ) == "No output." );
    REQUIRE( visitor.pluginOutput( "Ada" ) == rows.at( 4 ) );
    visitor.allOptions( false, true, false, false );
    REQUIRE( visitor.pluginOutput( "a.a" ) == rows.at( 4 ) );
    REQUIRE( visitor.pluginOutput( "[" ).contains( "Invalid regex" ) );
    visitor.allOptions( true, true, false, false );
    REQUIRE( visitor.pluginOutput( "A.a" ) == rows.at( 4 ) );
    REQUIRE( visitor.pluginOutput( "a.a" ) == "No output." );
    visitor.allOptions( false, false, true, false );
    QStringList without;
    for ( const auto& row : rows ) {
        if ( !row.contains( "42" ) )
            without << row;
    }
    REQUIRE( visitor.pluginOutput( "42" ) == without.join( "\n" ) );
    REQUIRE( visitor.pluginOutput( "ref:42" ) == rows.at( 7 ) );
    REQUIRE( visitor.pluginOutput( "path:/items/0/name" ) == rows.at( 4 ) );
    REQUIRE( visitor.server() == server );
}

SCENARIO( "Hex view shows binary data and links search hits to dump rows", "[ui][python][hex]" )
{
    if ( QStandardPaths::findExecutable( "python3" ).isEmpty() ) {
        WARN( "Skipping Hex view because python3 is unavailable" );
        return;
    }
    QTemporaryFile file( QDir::tempPath() + "/hex XXXXXX.bin" );
    REQUIRE( file.open() );
    QByteArray bytes;
    for ( int value = 0; value < 256; ++value )
        bytes.append( static_cast<char>( value ) );
    bytes.append( QByteArray( 65535 - bytes.size(), '\0' ) );
    bytes.append( "Hello" );
    REQUIRE( file.write( bytes ) == bytes.size() );
    file.close();

    Session session;
    CrawlerWidgetVisitor visitor;
    PluginSelection plugins;
    plugins.toggle( PluginInfo::read( ":/plugins/hex_view.numbered.py" ), true );
    REQUIRE( plugins.main.type == PluginInfo::Type::Both );
    visitor.crawler.reset( static_cast<CrawlerWidget*>( session.open(
        file.fileName(), [ & ]() { return new CrawlerWidget( nullptr, plugins ); } ) ) );
    REQUIRE( waitUiState( [ & ]() { return visitor.isLoadingFinished(); } ) );
    REQUIRE( session.getFilename( visitor.crawler.get() ) == file.fileName() );
    REQUIRE( visitor.getLogNbLines() == 4097_lcount );
    visitor.crawler->resize( 900, 800 );
    visitor.crawler->show();
    const auto firstSearch = visitor.pluginOutput( "Hello" );
    const auto rows = visitor.pluginSourceText().split( '\n' );
    REQUIRE( rows.size() == 4097 );
    REQUIRE( visitor.offset( "0x08" ) );
    REQUIRE( visitor.mainViewSelectedText() == "08" );
    REQUIRE( visitor.offset( "255" ) );
    REQUIRE( visitor.mainViewSelectedText() == "FF" );
    REQUIRE( visitor.offset( "0x10000" ) );
    REQUIRE( visitor.mainViewSelectedText() == "65" );
    REQUIRE_FALSE( visitor.offset( "0x10004" ) );
    REQUIRE( rows.first() == "00000000  00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F"
                             "  |................|" );
    REQUIRE( rows.at( 4 ).endsWith( "|@ABCDEFGHIJKLMNO|" ) );
    REQUIRE( rows.last().startsWith( "00010000  65 6C 6C 6F " ) );
    REQUIRE( rows.last().endsWith( "|ello            |" ) );
    REQUIRE( rows.last().size() == rows.first().size() );

    // The string crosses both a row and a 64 KiB read boundary.
    REQUIRE( firstSearch == rows.at( 4095 ) + "\n" + rows.at( 4096 ) );
    visitor.render();
    visitor.clickPluginRow( 1 );
    REQUIRE( visitor.mainViewSelectedText() == rows.at( 4096 ) );
    REQUIRE( visitor.crawler->getTopLine() > 0_lnum );
    REQUIRE( visitor.pluginOutput( "hex:0f10" ) == rows.at( 0 ) + "\n" + rows.at( 1 ) );
    visitor.render();
    visitor.clickPluginRow( 0 );
    REQUIRE( visitor.mainViewSelectedText() == rows.first() );
    REQUIRE( visitor.pluginOutput( "FE FF" ) == rows.at( 15 ) );
    REQUIRE( visitor.visibleOptions() == "cr--" );

    // Match case, Use regex and the text: prefix. Bytes are always exact.
    visitor.allOptions( true, false, false, false );
    REQUIRE( visitor.pluginOutput( "hello" ) == "No output." );
    REQUIRE( visitor.pluginOutput( "Hello" ) == firstSearch );
    visitor.allOptions( false, false, false, false );
    REQUIRE( visitor.pluginOutput( "hELLO" ) == firstSearch );
    REQUIRE( visitor.pluginOutput( "H.llo" ) == "No output." );
    visitor.allOptions( true, true, false, false );
    REQUIRE( visitor.pluginOutput( "H.l+o" ) == firstSearch );
    REQUIRE( visitor.pluginOutput( "h.l+o" ) == "No output." );
    REQUIRE( visitor.pluginOutput( "text:H.l+o" ) == "No output." );
    REQUIRE( visitor.pluginOutput( "FE FF" ) == rows.at( 15 ) );
    REQUIRE( visitor.pluginOutput( R"(\x00\x01\x02)" ) == rows.at( 0 ) );
    REQUIRE( visitor.pluginOutput( "(" ).contains( "Invalid regex" ) );
    visitor.allOptions( false, true, false, false );
    REQUIRE( visitor.pluginOutput( "h.l+o" ) == firstSearch );
    visitor.allOptions( true, true, false, false );
    REQUIRE( visitor.pluginOutput( "@0x1f:2" ) == rows.at( 1 ) + "\n" + rows.at( 2 ) );
    REQUIRE( visitor.pluginOutput( "hex:xyz" ).contains( "Invalid hex" ) );
    REQUIRE( visitor.pluginOutput( "not in file" ) == "No output." );
    REQUIRE( visitor.pluginSourceText().split( '\n' ).size() == rows.size() );
    visitor.choosePlugin( "All words" );
    REQUIRE( visitor.pluginOutput( "@ABCDEFGHIJKLMNO" ) == rows.at( 4 ) );
    visitor.render();
    REQUIRE( visitor.clickPluginRow( 0 ) == 4_lnum );
    REQUIRE( visitor.mainViewSelectedText() == rows.at( 4 ) );
    visitor.crawler->setFilterPlugin( {} );
    visitor.searchFor( "@ABCDEFGHIJKLMNO" );
    REQUIRE( visitor.getLogFilteredNbLines() == 1_lcount );
    REQUIRE( visitor.getLogNbLines() == 4097_lcount );
    REQUIRE( file.open() );
    REQUIRE( file.readAll() == bytes );
    file.close();

    // Restoring a tab must select the converter before attaching a file.
    CrawlerWidgetVisitor restored;
    restored.crawler = std::make_unique<CrawlerWidget>();
    auto data = std::make_shared<LogData>();
    restored.crawler->setData( data, data->getNewFilteredData() );
    restored.crawler->setQuickFindPattern( session.quickFindPattern() );
    restored.crawler->setSavedSearches( &session.savedSearches() );
    restored.crawler->setViewContext( visitor.crawler->context()->toString() );
    restored.crawler->loadFile( file.fileName() );
    REQUIRE( waitUiState( [ & ] { return restored.isLoadingFinished(); } ) );
    REQUIRE( restored.getLogNbLines() == 4097_lcount );
    REQUIRE( restored.crawler->plugins().main.name == "Hex view" );
    REQUIRE( restored.crawler->plugins().filter.path.isEmpty() );
}

SCENARIO( "Crawler widget search", "[ui]" )
{
    QTemporaryFile file{ "crawler_test_XXXXXX" };
    REQUIRE( generateDataFiles( file ) );

    Session session;
    session.savedSearches().clear();

    REQUIRE( session.savedSearches().recentSearches().empty() );

    CrawlerWidgetVisitor crawlerVisitor;
    crawlerVisitor.crawler.reset( static_cast<CrawlerWidget*>(
        session.open( file.fileName(), []() { return new CrawlerWidget(); } ) ) );

    waitUiState( [ & ]() { return crawlerVisitor.getLogNbLines().get() == SL_NB_LINES; } );
    waitUiState( [ & ]() { return crawlerVisitor.isLoadingFinished(); } );

    crawlerVisitor.render();

    REQUIRE( crawlerVisitor.getLogNbLines().get() == SL_NB_LINES );

    GIVEN( "loaded log data" )
    {
        THEN( "Has no lines in log view" )
        {
            REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 0 );
        }

        WHEN( "search for lines" )
        {
            crawlerVisitor.setSearchPattern( "this is line" );
            crawlerVisitor.runSearch();

            REQUIRE( waitUiState( [ &crawlerVisitor ]() {
                return crawlerVisitor.getLogFilteredNbLines().get() == SL_NB_LINES;
            } ) );

            THEN( "all lines are matched" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == SL_NB_LINES );
            }

            AND_WHEN( "copy all from main view" )
            {
                crawlerVisitor.selectAllInMainView();
                auto text = crawlerVisitor.mainViewSelectedText();
                THEN( "text has same number of lines" )
                {
                    REQUIRE( text.split( QChar::LineFeed ).size() == SL_NB_LINES );
                }
            }

            AND_WHEN( "copy all from filtered view" )
            {
                crawlerVisitor.selectAllInFilteredView();
                auto text = crawlerVisitor.filteredViewSelectedText();
                THEN( "text has same number of lines" )
                {
                    REQUIRE( text.split( QChar::LineFeed ).size() == SL_NB_LINES );
                }
            }
        }

        WHEN( "search for 10" )
        {
            crawlerVisitor.setSearchPattern( "10" );

            crawlerVisitor.runSearch();

            waitUiState( [ & ]() { return crawlerVisitor.getLogFilteredNbLines().get() == 1; } );

            THEN( "single line match" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 1 );
            }
        }

        WHEN( "case sensitive search" )
        {
            crawlerVisitor.setSearchPattern( "THIS" );
            crawlerVisitor.enableCaseSensitiveSearch();
            crawlerVisitor.runSearch();

            THEN( "no lines matched" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == 0 );
            }
        }

        WHEN( "inverse match search" )
        {
            crawlerVisitor.setSearchPattern( "not match" );
            crawlerVisitor.enableInverseMatch();
            crawlerVisitor.runSearch();

            THEN( "all lines matched" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() == SL_NB_LINES );
            }
        }

        WHEN( "boolean search" )
        {
            crawlerVisitor.setSearchPattern( "\"glogg\" or \"plogg\"" );
            crawlerVisitor.enableBooleanCombinationMode();
            crawlerVisitor.runSearch();

            THEN( "has lines matched" )
            {
                REQUIRE( crawlerVisitor.getLogFilteredNbLines().get() >= 2 );
            }
        }
    }
}

SCENARIO( "Line edits require confirmation and refresh the view from the source", "[ui][editline]" )
{
    PluginSelection plugins;
    QByteArray input, expected;
    QString replacement, offset, visible;
    QTemporaryDir bin;
    QString remotePath;
#ifdef Q_OS_UNIX
    SECTION( "SSH snapshot with a local stand-in for the remote shell" )
    {
        input = "first\nsecond\n";
        expected = "first\nchanged\n";
        replacement = "changed";
        visible = replacement;
        offset = "6";
        remotePath = bin.filePath( "remote file" );
        QFile remote( remotePath );
        REQUIRE( remote.open( QIODevice::WriteOnly ) );
        REQUIRE( remote.write( input ) == input.size() );
        QFile ssh( bin.filePath( "ssh" ) );
        REQUIRE( ssh.open( QIODevice::WriteOnly ) );
        ssh.write( "#!/bin/sh\nfor arg do command=$arg; done\nexec /bin/sh -c \"$command\"\n" );
        ssh.close();
        REQUIRE( ssh.setPermissions( QFile::ReadOwner | QFile::ExeOwner ) );
    }
#endif
    SECTION( "native CRLF" )
    {
        input = "first\r\nold\r\nlast";
        expected = "first\r\nupdated\r\nlast";
        replacement = "updated";
        visible = replacement;
        offset = "7";
    }
    SECTION( "JSON preserves untouched tokens" )
    {
        plugins.toggle( PluginInfo::read( ":/plugins/json_view.numbered.py" ), true );
        input = R"({"x":1.00, "id":42})";
        expected = R"({"x":1.00, "id":109})";
        replacement = R"(  "id": 109)";
        visible = replacement;
        offset = "15";
    }
    SECTION( "binary partial row" )
    {
        plugins.toggle( PluginInfo::read( ":/plugins/hex_view.numbered.py" ), true );
        input = "0123456789abcdefXY";
        expected = input.left( 16 ) + QByteArray::fromHex( "00ff" );
        replacement = "00 ff";
        visible = "00 FF";
        offset = "16";
    }
    QTemporaryFile file;
    REQUIRE( file.open() );
    REQUIRE( file.write( input ) == input.size() );
    file.close();
    Session session;
    CrawlerWidgetVisitor visitor;
    visitor.crawler.reset( static_cast<CrawlerWidget*>( session.open(
        file.fileName(), [ & ] { return new CrawlerWidget( nullptr, plugins ); } ) ) );
    REQUIRE( waitUiState( [ & ] { return visitor.isLoadingFinished(); } ) );
    visitor.crawler->show();
    REQUIRE( visitor.offset( offset ) );
    for ( const bool save : { false, true } ) {
        bool confirmed = false;
        QTimer timer;
        QObject::connect( &timer, &QTimer::timeout, [ & ] {
            auto* widget = QApplication::activeModalWidget();
            if ( auto* dialog = qobject_cast<QInputDialog*>( widget ) ) {
                dialog->setTextValue( replacement );
                dialog->accept();
            }
            else if ( auto* box = qobject_cast<QMessageBox*>( widget ) ) {
                if ( box->button( QMessageBox::Save ) ) {
                    confirmed = true;
                    box->button( save ? QMessageBox::Save : QMessageBox::Cancel )->click();
                }
                else {
                    qWarning() << box->text();
                    box->accept();
                }
            }
        } );
        timer.start( 10 );
        const auto path = qgetenv( "PATH" );
        if ( !remotePath.isEmpty() ) {
            visitor.crawler->setRemoteSource( ":/plugins/ssh_open.py", "ssh://example.invalid" + remotePath );
            qputenv( "PATH", bin.path().toUtf8() + ":" + path );
        }
        visitor.crawler->editLine();
        qputenv( "PATH", path );
        if ( !remotePath.isEmpty() ) {
            QFile remote( remotePath );
            REQUIRE( remote.open( QIODevice::ReadOnly ) );
            REQUIRE( remote.readAll() == ( save ? expected : input ) );
        }
        timer.stop();
        REQUIRE( confirmed );
        REQUIRE( waitUiState( [ & ] { return visitor.isLoadingFinished(); } ) );
        QFile disk( file.fileName() );
        REQUIRE( disk.open( QIODevice::ReadOnly ) );
        REQUIRE( disk.readAll() == ( save ? expected : input ) );
    }
    REQUIRE( visitor.mainViewSelectedText().contains( visible ) );
}

SCENARIO( "Search in directory results name the files and lines they came from", "[ui][python][grep]" )
{
    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    auto write = [ & ]( const QString& name, const QByteArray& content ) {
        const auto path = dir.filePath( name );
        REQUIRE( QDir().mkpath( QFileInfo( path ).absolutePath() ) );
        QFile file( path );
        REQUIRE( file.open( QIODevice::WriteOnly ) );
        REQUIRE( file.write( content ) == content.size() );
        return path;
    };

    SECTION( "double-click on a result requests that file and line" )
    {
        if ( QStandardPaths::findExecutable( "python3" ).isEmpty() ) {
            WARN( "Skipping recursive grep because python3 is unavailable" );
            return;
        }
        const auto current = write( "a.log", "alpha\nNEEDLE one\nomega\n" );
        const auto other = write( "sub/deep/b.log", "x\ny\nsome needle two\n" );
        write( "sub/c.txt", "nothing here\n" );
        const auto locked = write( "locked.log", "needle hidden\n" );
        QFile( locked ).setPermissions( QFileDevice::Permissions() );
        const bool readable = QFileInfo( locked ).isReadable();

        Session session;
        CrawlerWidgetVisitor visitor;
        visitor.crawler.reset( static_cast<CrawlerWidget*>(
            session.open( current, []() { return new CrawlerWidget(); } ) ) );
        REQUIRE( waitUiState( [ & ]() { return visitor.isLoadingFinished(); } ) );
        visitor.crawler->resize( 900, 800 );
        visitor.crawler->setSizes( { 350, 450 } );
        visitor.crawler->show();
        visitor.choosePlugin( "Search in directory" );
        visitor.searchOptions( false, false );

        const auto output = visitor.pluginOutput( "needle" ).split( '\n' );
        QStringList rows;
        for ( const auto& row : output )
            rows << QString( row ).remove( QRegularExpression( "^\\./" ) );
        QStringList expected{ "a.log:2:NEEDLE one", "sub/deep/b.log:3:some needle two" };
        if ( readable )
            expected << "locked.log:1:needle hidden";
        auto sorted = rows;
        sorted.sort();
        expected.sort();
        REQUIRE( sorted == expected );

        QList<QPair<QString, LineNumber>> requests;
        QObject::connect( visitor.crawler.get(), &CrawlerWidget::openFileRequested,
                          visitor.crawler.get(), [ & ]( QString path, LineNumber line ) {
                              requests.append( { path, line } );
                          } );
        auto rowOf = [ & ]( const QString& prefix ) {
            for ( int i = 0; i < rows.size(); ++i ) {
                if ( rows[ i ].startsWith( prefix ) )
                    return i;
            }
            return -1;
        };
        visitor.render();
        const auto bRow = rowOf( "sub/deep/b.log:3:" );
        REQUIRE( bRow >= 0 );
        visitor.clickPluginRow( bRow );
        REQUIRE( requests.isEmpty() );
        visitor.doubleClickPluginRow( bRow );
        // The plugin process answers asynchronously.
        REQUIRE( waitUiState( [ & ] { return requests.size() == 1; } ) );
        REQUIRE( requests[ 0 ].first == QDir::cleanPath( other ) );
        REQUIRE( requests[ 0 ].second == 2_lnum );

        const auto aRow = rowOf( "a.log:2:" );
        REQUIRE( aRow >= 0 );
        visitor.doubleClickPluginRow( aRow );
        REQUIRE( waitUiState( [ & ] { return requests.size() == 2; } ) );
        REQUIRE( requests[ 1 ].first == QDir::cleanPath( current ) );
        REQUIRE( requests[ 1 ].second == 1_lnum );

        REQUIRE( visitor.pluginOutput( "absent" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "-needle" ) == "No output." );
        // The second input chooses the folder: relative to this file, or absolute.
        visitor.setField( "sub" );
        REQUIRE( visitor.pluginOutput( "needle" ) == "deep/b.log:3:some needle two" );
        visitor.setField( dir.filePath( "sub/deep" ) );
        REQUIRE( visitor.pluginOutput( "needle" ) == "b.log:3:some needle two" );
        visitor.setField( "missing" );
        REQUIRE( visitor.pluginOutput( "needle" ).contains( "Folder not found" ) );
        visitor.setField( "sub/deep" );
        REQUIRE( visitor.pluginOutput( "needle" ) == "b.log:3:some needle two" );
        visitor.render();
        visitor.doubleClickPluginRow( 0 );
        REQUIRE( waitUiState( [ & ] { return requests.size() == 3; } ) );
        REQUIRE( requests[ 2 ].first == QDir::cleanPath( other ) );
        visitor.setField( "" );
        // Without the regex button the pattern is literal.
        REQUIRE( visitor.pluginOutput( "[" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "needle.one" ) == "No output." );
        visitor.searchOptions( false, true );
        REQUIRE( visitor.pluginOutput( "needle.one" ).contains( "a.log:2:NEEDLE one" ) );
        REQUIRE( visitor.pluginOutput( "[" ).contains( "Invalid regex" ) );
        visitor.searchOptions( true, true );
        REQUIRE( visitor.pluginOutput( "needle.one" ) == "No output." );
        REQUIRE( visitor.pluginOutput( "NEEDLE.one" ).contains( "a.log:2:NEEDLE one" ) );
        visitor.searchOptions( true, false );
        REQUIRE( visitor.pluginOutput( "needle" ).contains( "b.log:3:some needle two" ) );
        REQUIRE_FALSE( visitor.pluginOutput( "needle" ).contains( "NEEDLE one" ) );
        visitor.searchOptions( false, false );
        // Other views do not request files.
        visitor.crawler->setFilterPlugin( {} );
        requests.clear();
        QTest::mouseDClick( visitor.crawler->findChild<LogMainView*>()->viewport(), Qt::LeftButton,
                            Qt::NoModifier, QPoint( 80, 5 ) );
        REQUIRE( requests.isEmpty() );
        QFile( locked ).setPermissions( QFileDevice::ReadOwner | QFileDevice::WriteOwner );
    }
}

SCENARIO( "A saved session cannot bring back a plugin that is turned off", "[ui][python][noplugins]" )
{
    struct TurnOn {
        ~TurnOn() { PluginInfo::setEnabled( true ); }
    } turnOn;
    const QString context = R"({"loaderPlugin":":/plugins/hex_view.numbered.py","filterPlugin":""})";

    Session session;
    auto restore = [ & ] {
        // Like a restored tab: the view gets its data and its context before a file.
        CrawlerWidget crawler;
        auto data = std::make_shared<LogData>();
        crawler.setData( data, data->getNewFilteredData() );
        crawler.setQuickFindPattern( session.quickFindPattern() );
        crawler.setSavedSearches( &session.savedSearches() );
        crawler.setViewContext( context );
        return crawler.plugins();
    };
    // The view context names a bundled plugin and is restored while plugins are on.
    REQUIRE( restore().main.name == "Hex view" );

    PluginInfo::setEnabled( false );
    const auto plugins = restore();
    REQUIRE( plugins.main.path.isEmpty() );
    REQUIRE( plugins.filter.path.isEmpty() );
}
