/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Harris Studio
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

#include <string>

#include "global/types/val.h"

namespace mu::engraving {
class Score;
class InputState;
}

namespace mu::notation {
//! Harris Studio: read-only views of a score for the remote-control (MCP) read-back commands.
//! Nothing here edits the score, so the undo stack and the saved/unsaved state stay as they are.
class ScoreReader
{
public:
    enum class PitchMode {
        Concert,  // "pitch"/"name" are concert pitch
        Written,  // "pitch"/"name" are written pitch (what the player reads)
        Both      // concert in "pitch"/"name", plus "written"/"writtenName" on transposing staves
    };

    struct MeasuresOptions {
        int from = 1;        // 1-based measure index (the first measure, pickup or not, is 1)
        int to = 0;          // 0 = to the end
        int part = 0;        // 1-based part, 0 = all
        int staff = 0;       // 1-based staff of the whole score, 0 = all
        int voice = 0;       // 1..4, 0 = all
        int maxEvents = 400; // page size; reading stops after the measure that reaches it
        PitchMode pitchMode = PitchMode::Both;
        bool text = false;   // also return a plain text listing
    };

    struct ProjectInfo {
        std::string path;
        std::string displayName;
        bool dirty = false;
    };

    static PitchMode pitchModeFromString(const std::string& s);

    static muse::ValMap summary(const mu::engraving::Score* score, const ProjectInfo& project);
    static muse::ValMap measures(const mu::engraving::Score* score, const MeasuresOptions& options);
    static muse::ValMap selection(const mu::engraving::Score* score, bool noteInputMode, PitchMode pitchMode, int maxEvents);

    static std::string pitchName(int pitch, int tpc); // "C#4", "Bb3"
    static std::string keyName(int fifths);           // "D major / B minor"
};
}
