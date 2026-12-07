/*
 * Harris Studio: Page View styles (Finale-style book and looseleaf layouts of pages on screen).
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

namespace mu::engraving {
enum class HarrisPageViewStyle {
    BookRow = 0,      // facing-page spreads side by side (MuseScore default)
    BookColumn,       // facing-page spreads stacked top to bottom
    LooseleafRow,     // single pages side by side, even gaps
    LooseleafColumn,  // single pages top to bottom
    Tiled,            // single pages in rows of four
};
HarrisPageViewStyle harrisPageViewStyle();
void setHarrisPageViewStyle(HarrisPageViewStyle style);
inline bool harrisPageViewStyleIsVertical(HarrisPageViewStyle s)
{
    return s == HarrisPageViewStyle::BookColumn || s == HarrisPageViewStyle::LooseleafColumn || s == HarrisPageViewStyle::Tiled;
}
}
