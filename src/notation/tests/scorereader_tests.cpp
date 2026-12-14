/*
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Harris Studio
 * Music Composition & Notation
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

#include <memory>

#include "engraving/tests/utils/scorerw.h"
#include "engraving/dom/masterscore.h"

#include "notation/internal/scorereader.h"

using namespace mu::notation;
using namespace mu::engraving;
using namespace muse;

namespace {
// Clarinet in Bb (pickup, lyrics) and a two-staff piano with a chord, a triplet,
// a tie across the barline, two voices and a key and time change in measure 4.
const String READBACK_SCORE(u"data/readback.mscx");

ValMap mapAt(const ValList& list, size_t i) { return list.at(i).toMap(); }
}

TEST(Notation_ScoreReaderTests, PitchAndKeyNames)
{
    EXPECT_EQ(ScoreReader::pitchName(60, 14), "C4");
    EXPECT_EQ(ScoreReader::pitchName(61, 21), "C#4");
    EXPECT_EQ(ScoreReader::pitchName(61, 9), "Db4");
    EXPECT_EQ(ScoreReader::pitchName(60, 26), "B#3");   // B sharp sounds as C4 but belongs to octave 3
    EXPECT_EQ(ScoreReader::pitchName(59, 7), "Cb4");    // C flat sounds as B3 but belongs to octave 4
    EXPECT_EQ(ScoreReader::keyName(0), "C major / A minor");
    EXPECT_EQ(ScoreReader::keyName(-3), "Eb major / C minor");
    EXPECT_EQ(ScoreReader::pitchModeFromString("written"), ScoreReader::PitchMode::Written);
    EXPECT_EQ(ScoreReader::pitchModeFromString("nonsense"), ScoreReader::PitchMode::Both);
}

TEST(Notation_ScoreReaderTests, SummaryAndMeasures)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(READBACK_SCORE));
    ASSERT_TRUE(score);

    const ValMap sum = ScoreReader::summary(score.get(), {});
    EXPECT_EQ(sum.at("title").toString(), "Readback Test");
    EXPECT_EQ(sum.at("composer").toString(), "T. Tester");
    EXPECT_EQ(sum.at("measures").toInt(), 5);
    EXPECT_TRUE(sum.at("pickup").toBool());
    const ValList parts = sum.at("parts").toList();
    ASSERT_EQ(parts.size(), 2u);
    EXPECT_TRUE(mapAt(parts, 0).at("transposing").toBool());
    EXPECT_EQ(mapAt(parts, 0).at("transposeSemitones").toInt(), -2);
    EXPECT_EQ(mapAt(parts, 1).at("staves").toList().size(), 2u);
    EXPECT_EQ(sum.at("keySignatures").toList().size(), 2u);
    EXPECT_EQ(sum.at("timeSignatures").toList().size(), 2u);
    EXPECT_EQ(sum.at("startTempoBpm").toDouble(), 96.0);

    ScoreReader::MeasuresOptions o;
    o.text = true;
    const ValMap all = ScoreReader::measures(score.get(), o);
    EXPECT_EQ(all.at("eventCount").toInt(), 27);
    EXPECT_FALSE(all.at("truncated").toBool());
    const std::string text = all.at("text").toString();
    EXPECT_NE(text.find("m2 s2 v1: [G4 B4 D5]:2 (3)A4:8 (3)B4:8 (3)C5:8 G4~:4"), std::string::npos) << text;
    EXPECT_NE(text.find("m3 s2 v2: D4:4 E4:4 F#4:2"), std::string::npos) << text;
    EXPECT_NE(text.find("m5 s2 v1: Bb4:4 A4:4 F4:4"), std::string::npos) << text;

    const ValList measures = all.at("measureList").toList();
    ASSERT_EQ(measures.size(), 5u);
    EXPECT_TRUE(mapAt(measures, 0).at("pickup").toBool());
    EXPECT_EQ(mapAt(measures, 0).at("number").toInt(), 0);
    EXPECT_EQ(mapAt(measures, 1).at("number").toInt(), 1);

    // Clarinet: concert and written pitch
    const ValMap clarinetFirst = mapAt(mapAt(measures, 0).at("events").toList(), 0);
    const ValMap note = mapAt(clarinetFirst.at("notes").toList(), 0);
    EXPECT_EQ(note.at("pitch").toInt(), 74);
    EXPECT_EQ(note.at("name").toString(), "D5");
    EXPECT_EQ(note.at("written").toInt(), 76);
    EXPECT_EQ(note.at("writtenName").toString(), "E5");

    o.pitchMode = ScoreReader::PitchMode::Written;
    o.part = 1;
    o.text = true;
    const ValMap written = ScoreReader::measures(score.get(), o);
    EXPECT_EQ(written.at("text").toString(), "m1 s1 v1: E5:4\nm2 s1 v1: A4:2 B4:2\nm3 s1 v1: C#5:1\nm4 s1 v1: G4:2.\nm5 s1 v1: C5:2.\n");

    // Paging stops at whole measures
    ScoreReader::MeasuresOptions page;
    page.maxEvents = 5;
    const ValMap p1 = ScoreReader::measures(score.get(), page);
    EXPECT_TRUE(p1.at("truncated").toBool());
    EXPECT_EQ(p1.at("to").toInt(), 2);  // measure 1 has 3 events, measure 2 brings it to 12
    EXPECT_EQ(p1.at("nextFrom").toInt(), 3);
}
