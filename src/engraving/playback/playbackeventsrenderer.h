/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2025 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include "mpe/events.h"

#include "renderingcontext.h"

namespace mu::engraving {
class Chord;
class Score;
class Note;

// PROTOTYPE, not verified: Finale-style Click and Countoff options (F:db-click-and-countoff.txt)
struct MetronomeClickOptions {
    int countInMeasures = 1;     // measures counted off before playback starts (Finale "Measures")
    int downbeatVelocity = 0;    // 1..127 MIDI velocity for down beats; 0 = default level
    int otherBeatVelocity = 0;   // 1..127 MIDI velocity for other beats; 0 = default level

    bool operator==(const MetronomeClickOptions&) const = default;
};

class PlaybackEventsRenderer
{
public:
    void setClickOptions(const MetronomeClickOptions& options) { m_clickOptions = options; } // PROTOTYPE, not verified
    const MetronomeClickOptions& clickOptions() const { return m_clickOptions; } // PROTOTYPE, not verified

    PlaybackEventsRenderer() = default;

    void render(const EngravingItem* item, const int tickPositionOffset, const muse::mpe::ArticulationsProfilePtr profile,
                const PlaybackContextPtr playbackCtx, muse::mpe::PlaybackEventsMap& result) const;

    void render(const EngravingItem* item, const muse::mpe::timestamp_t actualTimestamp, const muse::mpe::duration_t actualDuration,
                const muse::mpe::dynamic_level_t actualDynamicLevel, const PlaybackContextPtr playbackCtx,
                const muse::mpe::ArticulationsProfilePtr profile, muse::mpe::PlaybackEventsMap& result) const;

    void renderChordSymbol(const Harmony* chordSymbol, const int ticksPositionOffset, const muse::mpe::ArticulationsProfilePtr profile,
                           const PlaybackContextPtr playbackCtx, muse::mpe::PlaybackEventsMap& result) const;
    void renderChordSymbol(const Harmony* chordSymbol, const muse::mpe::timestamp_t actualTimestamp,
                           const muse::mpe::duration_t actualDuration, const muse::mpe::dynamic_level_t actualDynamicLevel,
                           const muse::mpe::ArticulationsProfilePtr profile, muse::mpe::PlaybackEventsMap& result) const;

    void renderMetronome(const Score* score, const Measure* measure, const int ticksPositionOffset,
                         const muse::mpe::ArticulationsProfilePtr profile, muse::mpe::PlaybackEventsMap& result) const;

    void renderMetronome(const Score* score, const int tick, const muse::mpe::timestamp_t actualTimestamp,
                         const muse::mpe::ArticulationsProfilePtr profile, muse::mpe::PlaybackEventsMap& result) const;

    void renderCountIn(const Score* score, const int tick, const muse::mpe::timestamp_t actualTimestamp,
                       const muse::mpe::ArticulationsProfilePtr profile, muse::mpe::PlaybackEventsMap& result,
                       muse::mpe::duration_t& countInDuration) const;

private:
    MetronomeClickOptions m_clickOptions; // PROTOTYPE, not verified

    void renderNoteEvents(const Chord* chord, const int tickPositionOffset, const muse::mpe::ArticulationsProfilePtr profile,
                          const PlaybackContextPtr playbackCtx, muse::mpe::PlaybackEventsMap& result) const;

    void renderFixedNoteEvent(const Note* note, const muse::mpe::timestamp_t actualTimestamp, const muse::mpe::duration_t actualDuration,
                              const muse::mpe::dynamic_level_t actualDynamicLevel, const PlaybackContextPtr playbackCtx,
                              const muse::mpe::ArticulationsProfilePtr profile, muse::mpe::PlaybackEventList& result) const;
};
}
