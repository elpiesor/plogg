// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <mutex>
#include <shared_mutex>
#include <vector>

#include "logfiltereddata.h"
#include "pythonplugin.h"

// A sparse merge. Keep transformed rows and separators in plugin order. Only
// source marks absent from the output need an additional display row.
class PluginRows final : public AbstractLogData {
  public:
    PluginRows( LogData& source, LogData& output, bool sorted,
                std::shared_ptr<const SearchResultArray> matches )
        : source_( source ), output_( output ), sorted_( sorted ), matches_( std::move( matches ) ) {}

    void setMarks( const QList<LineNumber>& marks, bool combined )
    {
        std::unique_lock lock( mutex_ );
        marks_ = marks;
        extra_.clear();
        if ( !combined || marks.empty() )
            return;
        const auto count = output_.getNbLine().get();
        if ( !sorted_ ) {
            // Custom scripts can reorder or repeat rows.
            for ( auto mark : marks ) {
                if ( !matches_->contains( mark.get() ) )
                    extra_.emplace_back( count + extra_.size(), mark );
            }
            return;
        }
        // Bundled numbered filters emit ascending source rows. A grep separator
        // belongs to the group following it.
        for ( auto mark : marks ) {
            uint64_t lo = 0, hi = count;
            bool found = false;
            while ( lo < hi ) {
                auto mid = lo + ( hi - lo ) / 2;
                auto row = mid;
                auto n = PythonPlugin::sourceLine( output_, LineNumber( row ) );
                while ( !n && ++row < hi )
                    n = PythonPlugin::sourceLine( output_, LineNumber( row ) );
                if ( n && *n == mark ) {
                    found = true;
                    break;
                }
                if ( n && *n < mark )
                    lo = row + 1;
                else
                    hi = mid;
            }
            if ( !found )
                extra_.emplace_back( lo + extra_.size(), mark );
        }
    }

    OptionalLineNumber sourceLine( LineNumber index ) const
    {
        std::shared_lock lock( mutex_ );
        return link( resolve( index ) );
    }

    LineType type( LineNumber index ) const
    {
        std::shared_lock lock( mutex_ );
        const auto row = resolve( index );
        if ( row.source )
            return LineTypeFlags::Mark;
        LineType flags = LineTypeFlags::Match;
        if ( !marks_.empty() ) {
            const auto n = link( row );
            if ( n && std::binary_search( marks_.begin(), marks_.end(), *n ) )
                flags |= LineTypeFlags::Mark;
        }
        return flags;
    }

  private:
    struct Row { bool source; LineNumber line; };
    Row resolve( LineNumber index ) const
    {
        const auto it = std::lower_bound( extra_.begin(), extra_.end(), index.get(),
            []( const auto& item, uint64_t value ) { return item.first < value; } );
        if ( it != extra_.end() && it->first == index.get() )
            return { true, it->second };
        return { false, LineNumber( index.get() - static_cast<uint64_t>( it - extra_.begin() ) ) };
    }
    OptionalLineNumber link( Row row ) const
    {
        if ( row.source )
            return row.line;
        return PythonPlugin::sourceLine( output_, row.line );
    }
    QString text( LineNumber index, bool expanded ) const
    {
        const auto row = resolve( index );
        const auto& data = row.source ? source_ : output_;
        return expanded ? data.getExpandedLineString( row.line ) : data.getLineString( row.line );
    }
    klogg::vector<QString> lines( LineNumber first, LinesCount count, bool expanded ) const
    {
        std::shared_lock lock( mutex_ );
        if ( extra_.empty() )
            return expanded ? output_.getExpandedLines( first, count ) : output_.getLines( first, count );
        klogg::vector<QString> result;
        result.reserve( count.get() );
        for ( auto i = first; i < first + count; ++i )
            result.push_back( text( i, expanded ) );
        return result;
    }
    QString doGetLineString( LineNumber i ) const override
    {
        std::shared_lock lock( mutex_ );
        return text( i, false );
    }
    QString doGetExpandedLineString( LineNumber i ) const override
    {
        std::shared_lock lock( mutex_ );
        return text( i, true );
    }
    klogg::vector<QString> doGetLines( LineNumber i, LinesCount n ) const override
    { return lines( i, n, false ); }
    klogg::vector<QString> doGetExpandedLines( LineNumber i, LinesCount n ) const override
    { return lines( i, n, true ); }
    LineNumber doGetLineNumber( LineNumber i ) const override { return i; }
    LinesCount doGetNbLine() const override
    {
        std::shared_lock lock( mutex_ );
        return output_.getNbLine() + LinesCount( extra_.size() );
    }
    LineLength doGetMaxLength() const override
    {
        std::shared_lock lock( mutex_ );
        return extra_.empty() ? output_.getMaxLength()
                              : std::max( output_.getMaxLength(), source_.getMaxLength() );
    }
    LineLength doGetLineLength( LineNumber i ) const override
    { return LineLength( doGetExpandedLineString( i ).size() ); }
    void doSetDisplayEncoding( const char* ) override {}
    QTextCodec* doGetDisplayEncoding() const override { return output_.getDisplayEncoding(); }
    void doAttachReader() const override { output_.attachReader(); source_.attachReader(); }
    void doDetachReader() const override { source_.detachReader(); output_.detachReader(); }

    LogData& source_;
    LogData& output_;
    bool sorted_;
    std::shared_ptr<const SearchResultArray> matches_;
    mutable std::shared_mutex mutex_;
    QList<LineNumber> marks_;
    std::vector<std::pair<uint64_t, LineNumber>> extra_;
};
