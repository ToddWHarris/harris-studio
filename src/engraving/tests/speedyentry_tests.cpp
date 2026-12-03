/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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

// PROTOTYPE, not verified: tests for the Speedy Entry prototype engraving changes
// (EditBeam::toggleBeamJoin and EditNote::convertSelectedNoteToGrace).

#include <gtest/gtest.h>

#include "engraving/dom/chord.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/note.h"
#include "engraving/dom/segment.h"

#include "engraving/dom/engravingitem.h"
#include "engraving/editing/editbeam.h"
#include "engraving/editing/editnote.h"
#include "engraving/editing/transaction/transaction.h"
#include "engraving/types/types.h"

#include "utils/scorerw.h"

using namespace mu::engraving;

class Engraving_SpeedyEntryTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_score = ScoreRW::readScore(u"parts_data/part-empty-parts.mscx");
        ASSERT_TRUE(m_score);
        m_measure = m_score->firstMeasure();
    }

    void TearDown() override
    {
        delete m_score;
    }

    Transaction& tx()
    {
        return m_score->transactionManager()->currentOrDummyTransaction();
    }

    // fills the first measure of the first staff with notes of the given length, pitches rising from 60
    void fillMeasure(const Fraction& len, int count)
    {
        m_score->startCmd(TranslatableString::untranslatable("Speedy Entry tests fill"));
        Fraction tick = m_measure->tick();
        for (int i = 0; i < count; ++i) {
            Segment* seg = m_measure->findSegment(SegmentType::ChordRest, tick);
            ASSERT_TRUE(seg);
            m_score->setNoteRest(seg, 0, NoteVal(60 + i), len);
            tick += len;
        }
        m_score->endCmd();
    }

    Chord* chordAt(int index, const Fraction& len)
    {
        Segment* seg = m_measure->findSegment(SegmentType::ChordRest, m_measure->tick() + len * index);
        EngravingItem* e = seg ? seg->element(0) : nullptr;
        return e && e->isChord() ? toChord(e) : nullptr;
    }

    MasterScore* m_score = nullptr;
    Measure* m_measure = nullptr;
};

TEST_F(Engraving_SpeedyEntryTests, ToggleBeamJoin_BreaksThenJoins)
{
    const Fraction eighth(1, 8);
    fillMeasure(eighth, 8);

    // the second eighth of a pair is beamed to the first one by default
    Chord* second = chordAt(1, eighth);
    ASSERT_TRUE(second);

    m_score->select(second->upNote(), SelectType::SINGLE, 0);
    m_score->startCmd(TranslatableString::untranslatable("toggle 1"));
    EditBeam::toggleBeamJoin(tx(), m_score);
    m_score->endCmd();
    EXPECT_EQ(second->beamMode(), BeamMode::BEGIN); // broken on its left

    m_score->select(second->upNote(), SelectType::SINGLE, 0);
    m_score->startCmd(TranslatableString::untranslatable("toggle 2"));
    EditBeam::toggleBeamJoin(tx(), m_score);
    m_score->endCmd();
    EXPECT_EQ(second->beamMode(), BeamMode::MID); // joined again
}

TEST_F(Engraving_SpeedyEntryTests, ToggleBeamJoin_JoinsAcrossDefaultGroupBoundary)
{
    const Fraction eighth(1, 8);
    fillMeasure(eighth, 8);

    // the fifth eighth starts the second default group of four in 4/4, so it is not beamed to the fourth one
    Chord* third = chordAt(4, eighth);
    ASSERT_TRUE(third);

    m_score->select(third->upNote(), SelectType::SINGLE, 0);
    m_score->startCmd(TranslatableString::untranslatable("toggle"));
    EditBeam::toggleBeamJoin(tx(), m_score);
    m_score->endCmd();
    EXPECT_EQ(third->beamMode(), BeamMode::MID);
}

TEST_F(Engraving_SpeedyEntryTests, ToggleBeamJoin_QuarterNoteIsLeftAlone)
{
    const Fraction quarter(1, 4);
    fillMeasure(quarter, 4);

    Chord* second = chordAt(1, quarter);
    ASSERT_TRUE(second);
    const BeamMode before = second->beamMode();

    m_score->select(second->upNote(), SelectType::SINGLE, 0);
    m_score->startCmd(TranslatableString::untranslatable("toggle"));
    EditBeam::toggleBeamJoin(tx(), m_score);
    m_score->endCmd();
    EXPECT_EQ(second->beamMode(), before);
}

TEST_F(Engraving_SpeedyEntryTests, ConvertToGrace_MovesNoteToGraceOfNextChord)
{
    const Fraction quarter(1, 4);
    fillMeasure(quarter, 4);

    Chord* first = chordAt(0, quarter);
    Chord* second = chordAt(1, quarter);
    ASSERT_TRUE(first && second);

    m_score->select(first->upNote(), SelectType::SINGLE, 0);
    m_score->startCmd(TranslatableString::untranslatable("convert"));
    const bool ok = EditNote::convertSelectedNoteToGrace(m_score, NoteType::APPOGGIATURA, Constants::DIVISION / 2);
    m_score->endCmd();
    ASSERT_TRUE(ok);

    // the measure now starts with the old second note, carrying one grace chord with the old first pitch
    Segment* seg = m_measure->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg && seg->element(0) && seg->element(0)->isChord());
    Chord* newFirst = toChord(seg->element(0));
    EXPECT_EQ(newFirst->upNote()->pitch(), 61);
    ASSERT_EQ(newFirst->graceNotes().size(), 1u);
    EXPECT_EQ(newFirst->graceNotes().front()->upNote()->pitch(), 60);
    EXPECT_EQ(newFirst->graceNotes().front()->noteType(), NoteType::APPOGGIATURA);

    // the time of the converted note is gone, so the measure is now 3/4 long
    EXPECT_EQ(m_measure->ticks(), Fraction(3, 4));
}

TEST_F(Engraving_SpeedyEntryTests, ConvertToGrace_KeepsAllNotesOfAChord)
{
    const Fraction quarter(1, 4);
    fillMeasure(quarter, 4);

    Chord* first = chordAt(0, quarter);
    ASSERT_TRUE(first);

    // make the first chord a triad
    m_score->startCmd(TranslatableString::untranslatable("add notes"));
    for (int pitch : { 64, 67 }) {
        Note* n = Factory::createNote(first);
        n->setTrack(first->track());
        n->setPitch(pitch);
        n->setTpcFromPitch();
        m_score->undoAddElement(n);
    }
    m_score->endCmd();
    ASSERT_EQ(first->notes().size(), 3u);

    m_score->select(first->upNote(), SelectType::SINGLE, 0);
    m_score->startCmd(TranslatableString::untranslatable("convert"));
    const bool ok = EditNote::convertSelectedNoteToGrace(m_score, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
    m_score->endCmd();
    ASSERT_TRUE(ok);

    Chord* newFirst = toChord(m_measure->first(SegmentType::ChordRest)->element(0));
    ASSERT_EQ(newFirst->graceNotes().size(), 1u);
    EXPECT_EQ(newFirst->graceNotes().front()->notes().size(), 3u);
}

TEST_F(Engraving_SpeedyEntryTests, ConvertToGrace_UndoRestoresTheNote)
{
    const Fraction quarter(1, 4);
    fillMeasure(quarter, 4);

    Chord* first = chordAt(0, quarter);
    ASSERT_TRUE(first);

    m_score->select(first->upNote(), SelectType::SINGLE, 0);
    m_score->startCmd(TranslatableString::untranslatable("convert"));
    ASSERT_TRUE(EditNote::convertSelectedNoteToGrace(m_score, NoteType::APPOGGIATURA, Constants::DIVISION / 2));
    m_score->endCmd();

    EditData ed(nullptr);
    m_score->undoRedo(true, &ed);

    Chord* restored = chordAt(0, quarter);
    ASSERT_TRUE(restored);
    EXPECT_EQ(restored->upNote()->pitch(), 60);
    EXPECT_TRUE(restored->graceNotes().empty());
    ASSERT_TRUE(chordAt(1, quarter));
    EXPECT_EQ(chordAt(1, quarter)->upNote()->pitch(), 61);
}

TEST_F(Engraving_SpeedyEntryTests, ConvertToGrace_RefusesWhenNextIsARest)
{
    const Fraction quarter(1, 4);
    fillMeasure(quarter, 4);

    Chord* first = chordAt(0, quarter);
    Chord* second = chordAt(1, quarter);
    ASSERT_TRUE(first && second);

    // turn the second note into a rest
    m_score->startCmd(TranslatableString::untranslatable("delete"));
    m_score->deleteItem(second->upNote());
    m_score->endCmd();
    ASSERT_FALSE(chordAt(1, quarter));

    m_score->select(chordAt(0, quarter)->upNote(), SelectType::SINGLE, 0);
    m_score->startCmd(TranslatableString::untranslatable("convert"));
    EXPECT_FALSE(EditNote::convertSelectedNoteToGrace(m_score, NoteType::APPOGGIATURA, Constants::DIVISION / 2));
    m_score->endCmd(true); // roll back, nothing should have changed

    EXPECT_TRUE(chordAt(0, quarter));
}

TEST_F(Engraving_SpeedyEntryTests, ConvertToGrace_RefusesForTheLastNoteOfTheMeasure)
{
    const Fraction quarter(1, 4);
    fillMeasure(quarter, 4);

    Chord* last = chordAt(3, quarter);
    ASSERT_TRUE(last);

    m_score->select(last->upNote(), SelectType::SINGLE, 0);
    m_score->startCmd(TranslatableString::untranslatable("convert"));
    EXPECT_FALSE(EditNote::convertSelectedNoteToGrace(m_score, NoteType::APPOGGIATURA, Constants::DIVISION / 2));
    m_score->endCmd(true);

    EXPECT_TRUE(chordAt(3, quarter));
}
