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

// PROTOTYPE, not verified: pure page-placement logic for "Print score and parts" (finale-top5 branch).
// Kept free of Qt and notation types so it can be unit tested.
namespace mu::print {
struct PrintPlanInput {
    int pageCount = 0; // pages of this score or part
    int copies = 1;
};

struct PrintSlot {
    int item = -1; // index into the input list, -1 = blank
    int page = -1; // 0-based page of that item
};

// One printed side of a sheet. In 1-up only slots[0] is used; in 2-up slots[0] is left, slots[1] right.
struct PrintSide {
    PrintSlot slots[2];
};

struct PrintPlanOptions {
    bool twoUp = false;
    // Start each copy on the front of a new sheet: in duplex this adds a blank side after a copy that
    // ends on a front side, so copies can be stapled separately (Finale's "collate" behavior for parts).
    bool duplex = false;
};

std::vector<PrintSide> makePrintPlan(const std::vector<PrintPlanInput>& items, const PrintPlanOptions& options);
}
