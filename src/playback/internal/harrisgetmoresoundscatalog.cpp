/*
#include "harrisgetmoresoundscatalog.h"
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
#include "harrisgetmoresoundscatalog.h"

std::vector<mu::playback::GetMoreSoundsEntry> mu::playback::getMoreSoundsCatalog()
{
    return {
        { "Timbres of Heaven",
          "Large General MIDI, GS and XG SoundFont by Don Allen, known for warm, realistic instruments.",
          "about 440 MB (SF2)",
          "Free to download for your own use. The author does not allow redistribution.",
          "https://midkar.com/SoundFonts/TOH.html" },
        { "Arachno SoundFont",
          "General MIDI SoundFont by Maxime Abbey with 128 instruments and 9 drum kits.",
          "about 136 MB (SF2), 79 MB as sfArk",
          "Free for private, non-commercial use.",
          "https://www.arachnosoft.com/main/soundfont.php" },
        { "FluidR3 GM",
          "Classic General MIDI SoundFont by Frank Wen, the base of many other SoundFonts.",
          "about 148 MB (SF2)",
          "MIT license.",
          "https://github.com/pianobooster/fluid-soundfont/releases" },
        { "MuseScore General",
          "The General MIDI and GS SoundFont that came with MuseScore 3, by S. Christian Collins. Included with Harris Studio.",
          "about 38 MB (SF3)",
          "MIT license.",
          "https://ftp.osuosl.org/pub/musescore/soundfont/MuseScore_General/" },
        { "GeneralUser GS",
          "Small, well balanced General MIDI and GS SoundFont by S. Christian Collins. Included with Harris Studio and used by default.",
          "about 32 MB (SF2)",
          "Free to use and share.",
          "https://schristiancollins.com/generaluser.php" },
    };
}
