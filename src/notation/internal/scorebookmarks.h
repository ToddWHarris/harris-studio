/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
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

#include "global/types/string.h"

namespace mu::notation {
// PROTOTYPE, not verified: named bookmarks saved in the score, like Finale View > Bookmarks
// (F:db-add-bookmark.txt, F:sub-bookmarks.txt). A bookmark keeps an absolute measure number, as in Finale:
// "If you add or delete measures after the bookmark is created, the music at the marked measure could be different."
struct ScoreBookmark {
    muse::String name;
    int measureNo = 1; // 1-based, absolute

    bool operator==(const ScoreBookmark&) const = default;
};

using ScoreBookmarkList = std::vector<ScoreBookmark>;

namespace bookmarks {
// Stored in the score's meta tags under this key, so it is saved in the .mscz with no file format change.
inline const muse::String META_TAG_KEY = u"protoBookmarks";

ScoreBookmarkList parse(const muse::String& stored);
muse::String serialize(const ScoreBookmarkList& list);

// Adds a bookmark, or replaces the one with the same name (case-insensitive). Empty names become "Measure N".
// The list stays sorted by measure number, then name.
void addOrReplace(ScoreBookmarkList& list, const ScoreBookmark& bookmark);
bool remove(ScoreBookmarkList& list, const muse::String& name);
muse::String defaultName(int measureNo);
}
}
