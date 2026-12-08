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

#pragma once

#include <vector>

#include <QString>

namespace mu::playback {
//! NOTE Harris Studio (LF-18): one entry of the "Get more sounds" page
struct GetMoreSoundsEntry {
    QString name;
    QString description;
    QString size;
    QString license;
    QString url;
};

//! NOTE Harris Studio (LF-18): the free SoundFonts listed on the "Get more sounds" page
std::vector<GetMoreSoundsEntry> getMoreSoundsCatalog();
}
