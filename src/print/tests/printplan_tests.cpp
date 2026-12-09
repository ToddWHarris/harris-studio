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
// PROTOTYPE, not verified
#include <gtest/gtest.h>

#include "internal/printplan.h"

using namespace mu::print;

TEST(Print_PrintPlanTests, OneUpCopiesInOrder)
{
    // score of 3 pages once, alto part of 2 pages twice
    auto sides = makePrintPlan({ { 3, 1 }, { 2, 2 } }, {});
    ASSERT_EQ(sides.size(), 7u);
    EXPECT_EQ(sides[0].cells[0].item, 0);
    EXPECT_EQ(sides[2].cells[0].page, 2);
    EXPECT_EQ(sides[3].cells[0].item, 1);
    EXPECT_EQ(sides[3].cells[0].page, 0);
    EXPECT_EQ(sides[5].cells[0].page, 0); // second copy starts again at page 1
    EXPECT_EQ(sides[0].cells[1].item, -1); // 1-up never uses the right slot
}

TEST(Print_PrintPlanTests, TwoUpPairsPagesAndLeavesLastRightBlank)
{
    auto sides = makePrintPlan({ { 3, 1 } }, { true, false });
    ASSERT_EQ(sides.size(), 2u);
    EXPECT_EQ(sides[0].cells[0].page, 0);
    EXPECT_EQ(sides[0].cells[1].page, 1);
    EXPECT_EQ(sides[1].cells[0].page, 2);
    EXPECT_EQ(sides[1].cells[1].item, -1);
}

TEST(Print_PrintPlanTests, TwoUpNeverMixesParts)
{
    auto sides = makePrintPlan({ { 1, 1 }, { 1, 1 } }, { true, false });
    ASSERT_EQ(sides.size(), 2u);
    EXPECT_EQ(sides[0].cells[0].item, 0);
    EXPECT_EQ(sides[0].cells[1].item, -1);
    EXPECT_EQ(sides[1].cells[0].item, 1);
}

TEST(Print_PrintPlanTests, DuplexPadsOddCopies)
{
    // 3 pages, 2 copies, duplex: each copy uses 2 sheets (4 sides), the 4th side blank
    auto sides = makePrintPlan({ { 3, 2 } }, { false, true });
    ASSERT_EQ(sides.size(), 8u);
    EXPECT_EQ(sides[3].cells[0].item, -1);
    EXPECT_EQ(sides[4].cells[0].page, 0);
    EXPECT_EQ(sides[7].cells[0].item, -1);
}

TEST(Print_PrintPlanTests, DuplexTwoUpElevenBySeventeen)
{
    // a 4-page choir part 2-up on 11x17 duplex: one sheet, front pages 1-2, back pages 3-4, no padding
    auto sides = makePrintPlan({ { 4, 3 } }, { true, true });
    ASSERT_EQ(sides.size(), 6u);
    EXPECT_EQ(sides[1].cells[0].page, 2);
    EXPECT_EQ(sides[1].cells[1].page, 3);
}

TEST(Print_PrintPlanTests, ZeroCopiesSkipsItem)
{
    auto sides = makePrintPlan({ { 2, 0 }, { 1, 1 } }, {});
    ASSERT_EQ(sides.size(), 1u);
    EXPECT_EQ(sides[0].cells[0].item, 1);
}
