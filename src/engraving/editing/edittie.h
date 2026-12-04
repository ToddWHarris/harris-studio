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

#include <vector>

#include "global/allocator.h"
#include "global/types/string.h"

#include "transaction/undoablecommand.h"

namespace mu::engraving {
class Note;
class Score;
class Selection;
class Tie;
class TieJumpPointList;

class EditTie
{
public:
    static void cmdAddTie(Score* score, bool addToChord = false);
    static Tie* cmdToggleTie(Score* score);
    static void cmdToggleLaissezVib(Score* score);
    static std::vector<Note*> cmdTieNoteList(const Selection& selection, bool noteEntryMode);

    // PROTOTYPE, not verified: Finale Speedy Entry style ties between notes that already exist.
    // toPrevious=false: tie/untie each note to the same pitch in the next chord ("=" or T in Finale).
    // toPrevious=true: tie/untie each note to the same pitch in the previous chord (Shift+T in Finale).
    // addOnly=true never removes a tie (used for a tie that was waiting for the next note).
    // Never creates notes. Returns true when something changed. Must be called inside an open command.
    static bool speedyToggleTie(Score* score, const std::vector<Note*>& notes, bool toPrevious, bool addOnly = false);
};

class ChangeTieJumpPointActive : public UndoableCommand
{
    OBJECT_ALLOCATOR(engraving, ChangeTieJumpPointActive)

    TieJumpPointList* m_jumpPointList = nullptr;
    muse::String m_id;
    bool m_active = false;

    void flip() override;

public:
    ChangeTieJumpPointActive(TieJumpPointList* jumpPointList, muse::String id, bool active)
        : m_jumpPointList(jumpPointList), m_id(id), m_active(active) {}

    UNDO_TYPE(CommandType::ChangeTieEndPointActive)
    UNDO_NAME("ChangeTieEndPointActive")
};
}
