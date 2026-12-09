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
#include <gtest/gtest.h>

#include "notation/internal/scorebookmarks.h"

using namespace mu::notation;
using namespace muse;

TEST(Notation_ScoreBookmarksTests, AddReplaceRemoveAndRoundTrip)
{
    ScoreBookmarkList list;
    bookmarks::addOrReplace(list, { u"Chorus", 17 });
    bookmarks::addOrReplace(list, { u"Verse", 5 });
    bookmarks::addOrReplace(list, { u"", 9 });
    ASSERT_EQ(list.size(), 3u);
    EXPECT_EQ(list[0].name, u"Verse");
    EXPECT_EQ(list[1].name, u"Measure 9");
    EXPECT_EQ(list[2].measureNo, 17);

    // Same name (any case) replaces
    bookmarks::addOrReplace(list, { u"chorus", 21 });
    ASSERT_EQ(list.size(), 3u);
    EXPECT_EQ(list[2].name, u"chorus");
    EXPECT_EQ(list[2].measureNo, 21);

    // Tabs and newlines cannot break the stored format
    bookmarks::addOrReplace(list, { u"Coda\twith\ntab", 30 });
    String stored = bookmarks::serialize(list);
    ScoreBookmarkList back = bookmarks::parse(stored);
    EXPECT_EQ(back, list);
    EXPECT_EQ(back[3].name, u"Coda with tab");

    EXPECT_TRUE(bookmarks::remove(back, u"VERSE"));
    EXPECT_FALSE(bookmarks::remove(back, u"Nope"));
    EXPECT_EQ(back.size(), 3u);
}

TEST(Notation_ScoreBookmarksTests, ParseIgnoresBadLines)
{
    ScoreBookmarkList list = bookmarks::parse(u"x\tBad\n0\tZero\n\n4\tGood\n7\t\nnoTab");
    ASSERT_EQ(list.size(), 2u);
    EXPECT_EQ(list[0], (ScoreBookmark { u"Good", 4 }));
    EXPECT_EQ(list[1], (ScoreBookmark { u"Measure 7", 7 }));
    EXPECT_TRUE(bookmarks::parse(String()).empty());
}
