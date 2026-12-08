/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2022 MuseScore Limited and others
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

#include <set>

#include "internal/harrisgetmoresoundscatalog.h"

using namespace mu::playback;

namespace {
bool hasEmDash(const QString& s)
{
    return s.contains(QChar(0x2014)) || s.contains(QChar(0x2013));
}
}

TEST(Playback_GetMoreSoundsTests, Catalog_ListsRequiredSoundFonts)
{
    const auto catalog = getMoreSoundsCatalog();

    std::set<QString> names;
    for (const auto& e : catalog) {
        names.insert(e.name);
    }

    EXPECT_TRUE(names.count("Timbres of Heaven"));
    EXPECT_TRUE(names.count("Arachno SoundFont"));
    EXPECT_TRUE(names.count("FluidR3 GM"));
    EXPECT_TRUE(names.count("MuseScore General"));
}

TEST(Playback_GetMoreSoundsTests, Catalog_EntriesAreComplete_HttpsOnly_NoDashes)
{
    for (const auto& e : getMoreSoundsCatalog()) {
        EXPECT_FALSE(e.name.isEmpty());
        EXPECT_FALSE(e.description.isEmpty());
        EXPECT_FALSE(e.size.isEmpty());
        EXPECT_FALSE(e.license.isEmpty());
        EXPECT_TRUE(e.url.startsWith("https://")) << e.url.toStdString();
        EXPECT_FALSE(hasEmDash(e.name + e.description + e.size + e.license)) << e.name.toStdString();
    }
}
