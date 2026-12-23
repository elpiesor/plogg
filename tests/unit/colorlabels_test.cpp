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

#include <QSet>
#include <QSettings>
#include <QTemporaryFile>

#include "colorlabelsmanager.h"
#include "highlighterset.h"

namespace {

QList<QuickHighlighter> makeLabels( int count )
{
    QList<QuickHighlighter> labels;
    for ( auto i = 0; i < count; ++i ) {
        labels.append( HighlighterSetCollection::makeQuickHighlighter( i ) );
    }
    return labels;
}

// Puts the labels into the configuration for the time of a test.
class ConfiguredLabels {
  public:
    explicit ConfiguredLabels( int count )
        : saved_( initialized().quickHighlighters() )
    {
        HighlighterSetCollection::get().setQuickHighlighters( makeLabels( count ) );
    }

    ~ConfiguredLabels()
    {
        HighlighterSetCollection::get().setQuickHighlighters( saved_ );
    }

  private:
    // The first call reads the collection from the settings, later calls keep what is in memory.
    static HighlighterSetCollection& initialized()
    {
        static auto& collection = HighlighterSetCollection::getSynced();
        return collection;
    }

    QList<QuickHighlighter> saved_;
};

} // namespace

SCENARIO( "New color labels have names and colors of their own", "[colorlabels]" )
{
    WHEN( "Making labels after the default ones" )
    {
        QSet<QString> backColors;
        for ( auto i = HighlighterSetCollection::MinimumQuickHighlighters; i < 30; ++i ) {
            const auto label = HighlighterSetCollection::makeQuickHighlighter( i );

            THEN( "The name has the number of the label" )
            {
                REQUIRE( label.name == QString( "Color label %1" ).arg( i + 1 ) );
            }
            REQUIRE( label.useInCycle );
            REQUIRE( label.color.foreColor != label.color.backColor );
            backColors.insert( label.color.backColor.name() );
        }

        THEN( "The colors differ between the labels" )
        {
            REQUIRE( backColors.size() == 30 - HighlighterSetCollection::MinimumQuickHighlighters );
        }
    }
}

SCENARIO( "Color labels are kept in the settings", "[colorlabels]" )
{
    QTemporaryFile file;
    REQUIRE( file.open() );
    QSettings settings( file.fileName(), QSettings::IniFormat );

    GIVEN( "A configuration with more labels than the default ones" )
    {
        HighlighterSetCollection saved;
        auto labels = makeLabels( 14 );
        labels[ 11 ].name = "Errors";
        labels[ 11 ].useInCycle = false;
        saved.setQuickHighlighters( labels );
        saved.saveToStorage( settings );
        settings.sync();

        WHEN( "It is read back" )
        {
            HighlighterSetCollection loaded;
            loaded.retrieveFromStorage( settings );
            const auto read = loaded.quickHighlighters();

            THEN( "None of the labels is lost" )
            {
                REQUIRE( read.size() == 14 );
                REQUIRE( read[ 11 ].name == "Errors" );
                REQUIRE_FALSE( read[ 11 ].useInCycle );
                for ( auto i = 0; i < 14; ++i ) {
                    REQUIRE( read[ i ].color.foreColor == labels[ i ].color.foreColor );
                    REQUIRE( read[ i ].color.backColor == labels[ i ].color.backColor );
                }
            }
        }
    }

    GIVEN( "A configuration with less labels than the default ones" )
    {
        HighlighterSetCollection saved;
        saved.setQuickHighlighters( makeLabels( 4 ) );
        saved.saveToStorage( settings );
        settings.sync();

        WHEN( "It is read back" )
        {
            HighlighterSetCollection loaded;
            loaded.retrieveFromStorage( settings );

            THEN( "It is completed to the default labels" )
            {
                REQUIRE( loaded.quickHighlighters().size()
                         == HighlighterSetCollection::MinimumQuickHighlighters );
            }
        }
    }
}

SCENARIO( "The color labels manager has a slot for each configured label", "[colorlabels]" )
{
    GIVEN( "Twelve configured labels" )
    {
        ConfiguredLabels configured( 12 );
        ColorLabelsManager manager;

        THEN( "There are twelve slots" )
        {
            REQUIRE( manager.colorLabels().size() == 12 );
        }

        WHEN( "A word gets one of the added labels" )
        {
            const auto labels = manager.setColorLabel( 11, "error" );

            THEN( "It is kept in that slot" )
            {
                REQUIRE( labels.size() == 12 );
                REQUIRE( labels[ 11 ].contains( "error" ) );
                REQUIRE( labels[ 0 ].isEmpty() );
            }

            AND_WHEN( "The word gets a default label instead" )
            {
                const auto moved = manager.setColorLabel( 2, "error" );

                THEN( "It is moved" )
                {
                    REQUIRE( moved[ 2 ].contains( "error" ) );
                    REQUIRE( moved[ 11 ].isEmpty() );
                }
            }
        }

        WHEN( "A label that is not configured is used" )
        {
            const auto labels = manager.setColorLabel( 20, "warning" );

            THEN( "Nothing changes" )
            {
                REQUIRE( labels.size() == 12 );
                for ( const auto& words : labels ) {
                    REQUIRE( words.isEmpty() );
                }
            }
        }

        WHEN( "The labels are cycled through" )
        {
            std::vector<size_t> used;
            for ( auto i = 0; i < 12; ++i ) {
                const auto word = QString( "word%1" ).arg( i );
                const auto labels = manager.setNextColorLabel( word );
                for ( auto label = 0u; label < labels.size(); ++label ) {
                    if ( labels[ label ].contains( word ) ) {
                        used.push_back( label );
                    }
                }
            }

            THEN( "Each label is used once, the added ones too" )
            {
                REQUIRE( used.size() == 12 );
                for ( auto i = 0u; i < used.size(); ++i ) {
                    REQUIRE( used[ i ] == i );
                }
            }
        }

        WHEN( "The last label is removed from the configuration" )
        {
            manager.setColorLabel( 11, "error" );
            HighlighterSetCollection::get().setQuickHighlighters( makeLabels( 11 ) );

            THEN( "Its words are dropped" )
            {
                const auto labels = manager.colorLabels();
                REQUIRE( labels.size() == 11 );
            }
        }
    }

    GIVEN( "Only the default labels" )
    {
        ConfiguredLabels configured( HighlighterSetCollection::MinimumQuickHighlighters );
        ColorLabelsManager manager;

        THEN( "There are nine slots" )
        {
            REQUIRE( manager.colorLabels().size() == 9 );
        }
    }
}
