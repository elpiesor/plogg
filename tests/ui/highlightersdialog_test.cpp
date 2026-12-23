/*
 * Copyright (C) 2026 elpiesor
 *
 * This file is part of plogg.
 *
 * plogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * plogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with plogg.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <catch2/catch.hpp>

#include <QDialogButtonBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>

#include "highlightersdialog.h"
#include "highlighterset.h"
#include "test_utils.h"

namespace {

QPushButton* findButton( QWidget& parent, const QString& text )
{
    for ( auto* button : parent.findChildren<QPushButton*>() ) {
        if ( button->text() == text ) {
            return button;
        }
    }
    return nullptr;
}

int countNameEdits( QWidget& parent, const QString& name )
{
    auto count = 0;
    for ( auto* edit : parent.findChildren<QLineEdit*>() ) {
        if ( edit->text() == name ) {
            ++count;
        }
    }
    return count;
}

} // namespace

SCENARIO( "Color labels can be added in the highlighters dialog", "[ui][colorlabels]" )
{
    auto& collection = HighlighterSetCollection::getSynced();
    const auto saved = collection.quickHighlighters();

    // Start from the default labels, whatever the earlier tests left in the configuration.
    QList<QuickHighlighter> defaults;
    for ( auto i = 0; i < HighlighterSetCollection::MinimumQuickHighlighters; ++i ) {
        defaults.append( HighlighterSetCollection::makeQuickHighlighter( i ) );
    }
    collection.setQuickHighlighters( defaults );
    // The dialog reads the configuration from the settings.
    collection.save();

    HighlightersDialog dialog;
    dialog.show();
    // The dialog queues some of its set up for the event loop.
    QTest::qWait( 50 );

    auto* add = findButton( dialog, "Add color label" );
    auto* remove = findButton( dialog, "Remove last color label" );
    auto* box = dialog.findChild<QDialogButtonBox*>();
    REQUIRE( add );
    REQUIRE( remove );
    REQUIRE( box );
    auto* apply = box->button( QDialogButtonBox::Apply );
    REQUIRE( apply );

    GIVEN( "The dialog with the default labels" )
    {
        THEN( "There is nothing to remove" )
        {
            REQUIRE_FALSE( remove->isEnabled() );
            REQUIRE( countNameEdits( dialog, "Color label 9" ) == 1 );
            REQUIRE( countNameEdits( dialog, "Color label 10" ) == 0 );
        }

        WHEN( "Two labels are added and the changes applied" )
        {
            add->click();
            add->click();
            apply->click();

            THEN( "The labels are in the dialog and in the configuration" )
            {
                REQUIRE( remove->isEnabled() );
                REQUIRE( countNameEdits( dialog, "Color label 10" ) == 1 );
                REQUIRE( countNameEdits( dialog, "Color label 11" ) == 1 );
                REQUIRE( collection.quickHighlighters().size() == 11 );
            }

            AND_WHEN( "The last label is removed and the changes applied" )
            {
                remove->click();
                apply->click();

                THEN( "The row and the label are gone" )
                {
                    REQUIRE( waitUiState( [ & ] { return countNameEdits( dialog, "Color label 11" ) == 0; } ) );
                    REQUIRE( countNameEdits( dialog, "Color label 10" ) == 1 );
                    REQUIRE( collection.quickHighlighters().size() == 10 );
                    REQUIRE( remove->isEnabled() );
                }
            }
        }

        WHEN( "A label is added and renamed" )
        {
            add->click();
            for ( auto* edit : dialog.findChildren<QLineEdit*>() ) {
                if ( edit->text() == "Color label 10" ) {
                    edit->setText( "Errors" );
                }
            }
            apply->click();

            THEN( "The new name is saved" )
            {
                const auto labels = collection.quickHighlighters();
                REQUIRE( labels.size() == 10 );
                REQUIRE( labels.last().name == "Errors" );
            }
        }
    }

    // Leave the configuration as it was.
    QTest::qWait( 50 );
    collection.setQuickHighlighters( saved );
    collection.save();
}
