/*
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Harris Studio, built on MuseScore Studio
 * Copyright (C) 2026 Todd W Harris and MuseScore Limited
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */
#pragma once

// Harris Studio: in Speedy Entry, MuseScore fills the rest of the measure being entered with
// automatic rests. After the first quarter (or eighth) of an empty 4/4 measure the first filler rest has
// the same length as the note just entered, so one key press looked like two entries. These helpers
// find those filler rests so the screen view can leave them out while Speedy Entry is on (like the empty
// space after the cursor in Finale). Printing, PDF and the saved file are not affected.

#include "engraving/dom/chordrest.h"
#include "engraving/dom/engravingitem.h"
#include "engraving/dom/input.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/notedot.h"
#include "engraving/dom/rest.h"
#include "engraving/dom/score.h"
#include "engraving/dom/segment.h"

namespace mu::engraving {
struct SpeedyFillerRange {
    bool active = false;
    track_idx_t track = muse::nidx;
    Fraction from;   // input position (first tick not entered yet)
    Fraction to;     // end of the measure being entered
};

// The part of the current measure after the input position, on the input track. Inactive when the
// input position is at the start of a measure (nothing entered there yet, so its rest stays visible).
inline SpeedyFillerRange speedyFillerRange(const InputState& is)
{
    SpeedyFillerRange r;
    const Segment* seg = is.segment();
    const Measure* m = seg ? seg->measure() : nullptr;
    if (!m) {
        return r;
    }
    const Fraction tick = seg->tick();
    if (tick <= m->tick() || tick >= m->endTick()) {
        return r;
    }
    r.active = true;
    r.track = is.track();
    r.from = tick;
    r.to = m->endTick();
    return r;
}

// True for a rest (or the dot of a rest) in the range, which Speedy Entry has not reached yet.
inline bool isSpeedyFillerRest(const EngravingItem* item, const SpeedyFillerRange& r)
{
    if (!r.active || !item) {
        return false;
    }
    const EngravingItem* e = item;
    if (e->isNoteDot() && e->parent() && e->parent()->isRest()) {
        e = toRest(e->parent());
    }
    // Note input selects the chord/rest at the input position, so a selected rest is hidden as well.
    if (!e->isRest() || e->track() != r.track) {
        return false;
    }
    const Fraction t = toRest(e)->tick();
    return t >= r.from && t < r.to;
}

// Harris Studio (LF-38): Speedy Entry never changes notes that are already in the score. A note or rest
// entered at the input position would replace (or cut short) whatever sounds there on the input track,
// so Speedy Entry first asks: is there a note or chord (not a rest) on this track anywhere in
// [from, from + len)? Rests may be replaced; notes must be deleted by the user first.
inline bool speedyRangeHasNotes(const Score* score, track_idx_t track, const Fraction& from, const Fraction& len)
{
    if (!score || track == muse::nidx || len <= Fraction(0, 1)) {
        return false;
    }
    const Fraction to = from + len;
    const Measure* m = score->tick2measure(from);
    if (!m) {
        return false;
    }
    for (const Segment* s = m->first(SegmentType::ChordRest); s; s = s->next1(SegmentType::ChordRest)) {
        if (s->tick() >= to) {
            break;
        }
        const EngravingItem* e = s->element(track);
        if (!e || !e->isChord()) {
            continue;
        }
        const ChordRest* cr = toChordRest(e);
        const Fraction start = s->tick();
        const Fraction end = start + cr->actualTicks();
        if (start < to && end > from) {
            return true;
        }
    }
    return false;
}
}
