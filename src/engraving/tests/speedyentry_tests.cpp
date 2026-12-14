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
#include "engraving/editing/edittie.h"
#include "engraving/editing/noteinput.h"
#include "engraving/editing/speedyfiller.h"
#include "engraving/dom/rest.h"
#include "engraving/dom/tie.h"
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

    // PROTOTYPE, not verified: like fillMeasure, but every note gets the given pitch
    void fillMeasureSamePitch(const Fraction& len, int count, int pitch)
    {
        m_score->startCmd(TranslatableString::untranslatable("Speedy Entry tests fill"));
        Fraction tick = m_measure->tick();
        for (int i = 0; i < count; ++i) {
            Segment* seg = m_measure->findSegment(SegmentType::ChordRest, tick);
            ASSERT_TRUE(seg);
            m_score->setNoteRest(seg, 0, NoteVal(pitch), len);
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

    // Harris Studio: a one-staff score whose measures hold only rests
    void useEmptyScore()
    {
        delete m_score;
        m_score = ScoreRW::readScore(u"note_data/empty.mscx");
        ASSERT_TRUE(m_score);
        m_measure = m_score->firstMeasure();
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

// ---------------------------------------------------------------------------------------------
// PROTOTYPE, not verified: Speedy Entry round 2 (finale-top5 branch)
// ---------------------------------------------------------------------------------------------

TEST_F(Engraving_SpeedyEntryTests, SpeedyTie_TiesToNextSamePitchThenUnties)
{
    const Fraction quarter(1, 4);
    fillMeasureSamePitch(quarter, 4, 62);
    Chord* first = chordAt(0, quarter);
    Chord* second = chordAt(1, quarter);
    ASSERT_TRUE(first && second);

    m_score->startCmd(TranslatableString::untranslatable("tie"));
    EXPECT_TRUE(EditTie::speedyToggleTie(m_score, first->notes(), false));
    m_score->endCmd();
    ASSERT_TRUE(first->upNote()->tieFor());
    EXPECT_EQ(first->upNote()->tieFor()->endNote(), second->upNote());
    // no new notes were created: the measure still has four quarters
    EXPECT_EQ(chordAt(3, quarter)->upNote()->pitch(), 62);

    m_score->startCmd(TranslatableString::untranslatable("untie"));
    EXPECT_TRUE(EditTie::speedyToggleTie(m_score, first->notes(), false));
    m_score->endCmd();
    EXPECT_FALSE(first->upNote()->tieFor());
}

TEST_F(Engraving_SpeedyEntryTests, SpeedyTie_DoesNothingWhenNextPitchDiffers)
{
    const Fraction quarter(1, 4);
    fillMeasure(quarter, 4); // 60, 61, 62, 63
    Chord* first = chordAt(0, quarter);
    ASSERT_TRUE(first);

    m_score->startCmd(TranslatableString::untranslatable("tie"));
    EXPECT_FALSE(EditTie::speedyToggleTie(m_score, first->notes(), false));
    m_score->endCmd(true);
    EXPECT_FALSE(first->upNote()->tieFor());
}

TEST_F(Engraving_SpeedyEntryTests, SpeedyTie_TieToPrevious)
{
    const Fraction quarter(1, 4);
    fillMeasureSamePitch(quarter, 4, 65);
    Chord* first = chordAt(0, quarter);
    Chord* second = chordAt(1, quarter);
    ASSERT_TRUE(first && second);

    m_score->startCmd(TranslatableString::untranslatable("tie back"));
    EXPECT_TRUE(EditTie::speedyToggleTie(m_score, second->notes(), true));
    m_score->endCmd();
    ASSERT_TRUE(second->upNote()->tieBack());
    EXPECT_EQ(second->upNote()->tieBack()->startNote(), first->upNote());

    // addOnly never removes
    m_score->startCmd(TranslatableString::untranslatable("tie back add only"));
    EXPECT_FALSE(EditTie::speedyToggleTie(m_score, second->notes(), true, true));
    m_score->endCmd();
    EXPECT_TRUE(second->upNote()->tieBack());
}

TEST_F(Engraving_SpeedyEntryTests, SpeedyHeld_AddsPitchesToChord)
{
    const Fraction quarter(1, 4);
    fillMeasure(quarter, 4);
    Chord* first = chordAt(0, quarter);
    ASSERT_TRUE(first);

    m_score->startCmd(TranslatableString::untranslatable("add held"));
    Chord* c = EditNote::addPitchesToChordRest(m_score, first, { NoteVal(64), NoteVal(67), NoteVal(60) }, false);
    m_score->endCmd();
    ASSERT_EQ(c, first);
    ASSERT_EQ(first->notes().size(), 3u); // 60 was already there, not doubled
    EXPECT_TRUE(first->findNote(64));
    EXPECT_TRUE(first->findNote(67));
    EXPECT_EQ(first->ticks(), quarter);
}

TEST_F(Engraving_SpeedyEntryTests, SpeedyHeld_ReplaceKeepsDuration)
{
    const Fraction half(1, 2);
    fillMeasure(half, 2);
    Chord* first = chordAt(0, half);
    ASSERT_TRUE(first);

    m_score->startCmd(TranslatableString::untranslatable("replace held"));
    Chord* c = EditNote::addPitchesToChordRest(m_score, first, { NoteVal(55), NoteVal(59) }, true);
    m_score->endCmd();
    ASSERT_TRUE(c);
    ASSERT_EQ(c->notes().size(), 2u);
    EXPECT_FALSE(c->findNote(60));
    EXPECT_TRUE(c->findNote(55));
    EXPECT_EQ(c->ticks(), half);
}

TEST_F(Engraving_SpeedyEntryTests, SpeedyHeld_TurnsRestIntoChord)
{
    const Fraction quarter(1, 4);
    fillMeasure(quarter, 4);
    Chord* second = chordAt(1, quarter);
    ASSERT_TRUE(second);
    m_score->startCmd(TranslatableString::untranslatable("delete"));
    m_score->deleteItem(second->upNote());
    m_score->endCmd();

    Segment* seg = m_measure->findSegment(SegmentType::ChordRest, m_measure->tick() + quarter);
    ASSERT_TRUE(seg && seg->element(0) && seg->element(0)->isRest());

    m_score->startCmd(TranslatableString::untranslatable("rest to chord"));
    Chord* c = EditNote::addPitchesToChordRest(m_score, toChordRest(seg->element(0)), { NoteVal(69), NoteVal(72) }, false);
    m_score->endCmd();
    ASSERT_TRUE(c);
    EXPECT_EQ(c->notes().size(), 2u);
    EXPECT_EQ(c->ticks(), quarter);
    ASSERT_TRUE(chordAt(1, quarter));
    EXPECT_TRUE(chordAt(1, quarter)->findNote(69));
    // the rest of the measure is untouched
    EXPECT_EQ(chordAt(2, quarter)->upNote()->pitch(), 62);
}

// Harris Studio: one duration key press in Speedy Entry enters exactly one note or rest.
// Same steps as NotationNoteInput::setDuration in Speedy Entry: nothing held means a rest, then the
// held-pitch buffer is cleared after the commit.
namespace {
void speedyPress(MasterScore* score, DurationType duration)
{
    MScore::setError(MsError::MS_NO_ERROR);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Speedy press"), [&](Transaction& tx) {
        InputState& is = score->inputState();
        is.setRest(is.notes().empty());
        NoteInput::setDuration(tx, score, duration);
        is.setNotes({});
        is.setRest(false);
    });
}

void startSpeedy(MasterScore* score)
{
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_QUARTER);
    is.setNotes({});
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
}

// the chord/rests of track 0 in the first measure, as (tick, length, isRest)
struct Entry {
    Fraction tick;
    Fraction len;
    bool rest;
};
std::vector<Entry> entries(Measure* m)
{
    std::vector<Entry> out;
    for (Segment* s = m->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
        EngravingItem* e = s->element(0);
        if (e && e->isChordRest()) {
            out.push_back({ s->tick(), toChordRest(e)->ticks(), e->isRest() });
        }
    }
    return out;
}
}

TEST_F(Engraving_SpeedyEntryTests, OnePress_QuarterRest_EntersOne)
{
    useEmptyScore();
    startSpeedy(m_score);
    speedyPress(m_score, DurationType::V_QUARTER);

    InputState& is = m_score->inputState();
    // the input position moved by exactly one quarter
    EXPECT_EQ(is.tick(), Fraction(1, 4));

    // one quarter rest at beat 1; the rest of the measure is the automatic filler (quarter + half)
    std::vector<Entry> e = entries(m_measure);
    ASSERT_EQ(e.size(), 3u);
    EXPECT_EQ(e[0].tick, Fraction(0, 1));
    EXPECT_EQ(e[0].len, Fraction(1, 4));
    EXPECT_TRUE(e[0].rest);

    // only the automatic rests after the input position count as filler, not the entered one
    const SpeedyFillerRange range = speedyFillerRange(is);
    ASSERT_TRUE(range.active);
    int filler = 0;
    for (Segment* s = m_measure->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
        EngravingItem* item = s->element(0);
        if (isSpeedyFillerRest(item, range)) {
            ++filler;
            EXPECT_GE(s->tick(), Fraction(1, 4));
        }
    }
    EXPECT_EQ(filler, 2);
    m_score->deselectAll();
    Segment* first = m_measure->first(SegmentType::ChordRest);
    EXPECT_FALSE(isSpeedyFillerRest(first->element(0), range));
}

TEST_F(Engraving_SpeedyEntryTests, OnePress_EighthNote_EntersOne)
{
    useEmptyScore();
    startSpeedy(m_score);
    InputState& is = m_score->inputState();
    is.setNotes({ NoteVal(72) });
    speedyPress(m_score, DurationType::V_EIGHTH);

    EXPECT_EQ(is.tick(), Fraction(1, 8));
    std::vector<Entry> e = entries(m_measure);
    ASSERT_GE(e.size(), 2u);
    EXPECT_FALSE(e[0].rest);
    EXPECT_EQ(e[0].len, Fraction(1, 8));
    // exactly one chord in the measure; everything after it is rest
    int chords = 0;
    for (const Entry& x : e) {
        chords += x.rest ? 0 : 1;
    }
    EXPECT_EQ(chords, 1);
    EXPECT_TRUE(is.notes().empty());

    // a second press enters a second item, not two
    speedyPress(m_score, DurationType::V_EIGHTH);
    EXPECT_EQ(is.tick(), Fraction(2, 8));
    e = entries(m_measure);
    EXPECT_EQ(e[1].tick, Fraction(1, 8));
    EXPECT_TRUE(e[1].rest);
    EXPECT_EQ(e[1].len, Fraction(1, 8));
}

TEST_F(Engraving_SpeedyEntryTests, FillerRange_InactiveAtMeasureStart)
{
    useEmptyScore();
    startSpeedy(m_score);
    // nothing entered in the measure yet: its rest stays visible
    EXPECT_FALSE(speedyFillerRange(m_score->inputState()).active);
}

// Harris Studio (all note input modes): the filler range covers only the rests after the input
// position in the measure being entered. When the input position is at the start of a later measure,
// the rests left in the earlier measure are not in the range, so they are drawn.
TEST_F(Engraving_SpeedyEntryTests, FillerRange_EarlierMeasureRestsAreDrawnWhenCursorMovesOn)
{
    useEmptyScore();
    startSpeedy(m_score);
    InputState& is = m_score->inputState();
    is.setNotes({ NoteVal(72) });
    speedyPress(m_score, DurationType::V_QUARTER);
    ASSERT_EQ(is.tick(), Fraction(1, 4));

    // move the input position to the start of the second measure (as if the user clicked there)
    Measure* second = m_measure->nextMeasure();
    ASSERT_TRUE(second);
    is.setSegment(second->first(SegmentType::ChordRest));
    EXPECT_EQ(is.tick(), second->tick());
    EXPECT_FALSE(speedyFillerRange(is).active);

    // the automatic rests in the first measure after the entered quarter are not filler any more
    const SpeedyFillerRange range = speedyFillerRange(is);
    int filler = 0;
    int rests = 0;
    for (Segment* s = m_measure->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
        EngravingItem* item = s->element(0);
        if (item && item->isRest()) {
            ++rests;
        }
        if (isSpeedyFillerRest(item, range)) {
            ++filler;
        }
    }
    EXPECT_GT(rests, 0);
    EXPECT_EQ(filler, 0);
}


// Harris Studio (LF-38): Speedy Entry never overwrites notes already in the score. speedyRangeHasNotes is
// what NotationNoteInput::setDuration asks before a duration key enters anything in Speedy Entry.
TEST_F(Engraving_SpeedyEntryTests, NoOverwrite_EmptyMeasureIsFree)
{
    useEmptyScore();
    // only rests in the measure: a duration key may fill them
    EXPECT_FALSE(speedyRangeHasNotes(m_score, 0, Fraction(0, 1), Fraction(1, 4)));
    EXPECT_FALSE(speedyRangeHasNotes(m_score, 0, Fraction(0, 1), Fraction(1, 1)));
}

TEST_F(Engraving_SpeedyEntryTests, NoOverwrite_NoteAtCursorIsProtected)
{
    useEmptyScore();
    startSpeedy(m_score);
    InputState& is = m_score->inputState();
    is.setNotes({ NoteVal(72) });
    speedyPress(m_score, DurationType::V_QUARTER); // C5 quarter on beat 1

    // cursor back on beat 1: a quarter (note or rest) there would replace the C5
    EXPECT_TRUE(speedyRangeHasNotes(m_score, 0, Fraction(0, 1), Fraction(1, 4)));
    // an eighth starting on beat 1 would cut it short
    EXPECT_TRUE(speedyRangeHasNotes(m_score, 0, Fraction(0, 1), Fraction(1, 8)));
    // after it (beat 2 on) there are only rests
    EXPECT_FALSE(speedyRangeHasNotes(m_score, 0, Fraction(1, 4), Fraction(3, 4)));
    // another voice is free
    EXPECT_FALSE(speedyRangeHasNotes(m_score, 1, Fraction(0, 1), Fraction(1, 4)));
}

TEST_F(Engraving_SpeedyEntryTests, NoOverwrite_LongValueReachingANoteIsProtected)
{
    useEmptyScore();
    startSpeedy(m_score);
    InputState& is = m_score->inputState();
    speedyPress(m_score, DurationType::V_QUARTER); // rest on beat 1
    is.setNotes({ NoteVal(67) });
    speedyPress(m_score, DurationType::V_QUARTER); // G4 on beat 2

    // a quarter on beat 1 only fills the rest
    EXPECT_FALSE(speedyRangeHasNotes(m_score, 0, Fraction(0, 1), Fraction(1, 4)));
    // a half on beat 1 would run over the G4
    EXPECT_TRUE(speedyRangeHasNotes(m_score, 0, Fraction(0, 1), Fraction(1, 2)));
    // starting in the middle of the G4 (beat 2 and a half) would shorten it
    EXPECT_TRUE(speedyRangeHasNotes(m_score, 0, Fraction(3, 8), Fraction(1, 8)));
}

TEST_F(Engraving_SpeedyEntryTests, NoOverwrite_DeletedNotesCanBeEnteredAgain)
{
    useEmptyScore();
    startSpeedy(m_score);
    InputState& is = m_score->inputState();
    is.setNotes({ NoteVal(72) });
    speedyPress(m_score, DurationType::V_QUARTER);
    ASSERT_TRUE(speedyRangeHasNotes(m_score, 0, Fraction(0, 1), Fraction(1, 4)));

    // the user deletes the note (it becomes a rest), then the same place is free again
    Segment* seg = m_measure->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg->element(0) && seg->element(0)->isChord());
    m_score->startCmd(TranslatableString::untranslatable("delete"));
    m_score->select(toChord(seg->element(0))->upNote(), SelectType::SINGLE, 0);
    m_score->cmdDeleteSelection();
    m_score->endCmd();
    seg = m_measure->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg->element(0) && seg->element(0)->isRest());
    EXPECT_FALSE(speedyRangeHasNotes(m_score, 0, Fraction(0, 1), Fraction(1, 4)));
}
