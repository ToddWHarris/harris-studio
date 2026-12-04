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
#include "printplan.h"

namespace mu::print {
std::vector<PrintSide> makePrintPlan(const std::vector<PrintPlanInput>& items, const PrintPlanOptions& options)
{
    std::vector<PrintSide> sides;
    const int perSide = options.twoUp ? 2 : 1;

    for (int item = 0; item < int(items.size()); ++item) {
        const PrintPlanInput& in = items[item];
        if (in.pageCount <= 0 || in.copies <= 0) {
            continue;
        }

        for (int copy = 0; copy < in.copies; ++copy) {
            size_t firstSide = sides.size();
            for (int page = 0; page < in.pageCount; page += perSide) {
                PrintSide side;
                for (int s = 0; s < perSide; ++s) {
                    if (page + s < in.pageCount) {
                        side.slots[s] = PrintSlot { item, page + s };
                    }
                }
                sides.push_back(side);
            }

            const size_t sidesUsed = sides.size() - firstSide;
            if (options.duplex && (sidesUsed % 2) == 1) {
                sides.push_back(PrintSide()); // blank back side
            }
        }
    }

    return sides;
}
}
