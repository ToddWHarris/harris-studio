/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Harris Studio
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
#include "scorereader.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>

#include "engraving/dom/articulation.h"
#include "engraving/dom/box.h"
#include "engraving/dom/chord.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/input.h"
#include "engraving/dom/instrument.h"
#include "engraving/dom/key.h"
#include "engraving/dom/keylist.h"
#include "engraving/dom/lyrics.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/note.h"
#include "engraving/dom/part.h"
#include "engraving/dom/pitchspelling.h"
#include "engraving/dom/rest.h"
#include "engraving/dom/score.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/select.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/tempotext.h"
#include "engraving/dom/text.h"
#include "engraving/dom/tuplet.h"
#include "engraving/types/symnames.h"

using namespace mu::notation;
using namespace mu::engraving;
using muse::Val;
using muse::ValList;
using muse::ValMap;

namespace {
Val str(const char* s) { return Val(std::string(s)); }
Val str(const std::string& s) { return Val(s); }
Val str(const muse::String& s) { return Val(s.toStdString()); }
Val frac(const Fraction& f) { return Val(f.reduced().toString().toStdString()); }

double round3(double v) { return std::round(v * 1000.0) / 1000.0; }

// Beat number within the measure, counted in units of the time signature's denominator (1 = downbeat)
double beatOf(const Fraction& rel, const Fraction& timesig)
{
    return round3(1.0 + rel.toDouble() * timesig.denominator());
}

const char* durationName(DurationType t)
{
    switch (t) {
    case DurationType::V_LONG: return "longa";
    case DurationType::V_BREVE: return "breve";
    case DurationType::V_WHOLE: return "whole";
    case DurationType::V_HALF: return "half";
    case DurationType::V_QUARTER: return "quarter";
    case DurationType::V_EIGHTH: return "eighth";
    case DurationType::V_16TH: return "16th";
    case DurationType::V_32ND: return "32nd";
    case DurationType::V_64TH: return "64th";
    case DurationType::V_128TH: return "128th";
    case DurationType::V_256TH: return "256th";
    case DurationType::V_512TH: return "512th";
    case DurationType::V_1024TH: return "1024th";
    case DurationType::V_ZERO: return "zero";
    case DurationType::V_MEASURE: return "measure";
    case DurationType::V_INVALID: return "invalid";
    }
    return "invalid";
}

// ABC-like short form for the text listing: 1 whole, 2 half, 4 quarter, 8 eighth ... M measure rest
std::string durationShort(const TDuration& d)
{
    std::string s;
    switch (d.type()) {
    case DurationType::V_LONG: s = "L"; break;
    case DurationType::V_BREVE: s = "B"; break;
    case DurationType::V_WHOLE: s = "1"; break;
    case DurationType::V_HALF: s = "2"; break;
    case DurationType::V_QUARTER: s = "4"; break;
    case DurationType::V_EIGHTH: s = "8"; break;
    case DurationType::V_16TH: s = "16"; break;
    case DurationType::V_32ND: s = "32"; break;
    case DurationType::V_64TH: s = "64"; break;
    case DurationType::V_128TH: s = "128"; break;
    case DurationType::V_256TH: s = "256"; break;
    case DurationType::V_512TH: s = "512"; break;
    case DurationType::V_1024TH: s = "1024"; break;
    case DurationType::V_MEASURE: return "M";
    default: return "?";
    }
    s.append(static_cast<size_t>(std::max(0, d.dots())), '.');
    return s;
}

std::vector<Measure*> measureList(const Score* score)
{
    std::vector<Measure*> list;
    for (Measure* m = score->firstMeasure(); m; m = m->nextMeasure()) {
        list.push_back(m);
    }
    return list;
}

// 1-based index of the measure that contains tick, 0 if none
int measureIndexAt(const std::vector<Measure*>& measures, const Fraction& tick)
{
    for (size_t i = 0; i < measures.size(); ++i) {
        const Measure* m = measures[i];
        if (tick >= m->tick() && tick < m->endTick()) {
            return static_cast<int>(i) + 1;
        }
    }
    if (!measures.empty() && tick == measures.back()->endTick()) {
        return static_cast<int>(measures.size());
    }
    return 0;
}

ValMap noteMap(const Note* n, ScoreReader::PitchMode mode)
{
    const int concert = n->pitch();
    const int written = concert - n->transposition();
    const int concertTpc = n->tpc1();
    const int writtenTpc = n->tpc2();

    ValMap nm;
    if (mode == ScoreReader::PitchMode::Written) {
        nm["pitch"] = Val(written);
        nm["name"] = str(ScoreReader::pitchName(written, writtenTpc));
    } else {
        nm["pitch"] = Val(concert);
        nm["name"] = str(ScoreReader::pitchName(concert, concertTpc));
        if (mode == ScoreReader::PitchMode::Both && (written != concert || writtenTpc != concertTpc)) {
            nm["written"] = Val(written);
            nm["writtenName"] = str(ScoreReader::pitchName(written, writtenTpc));
        }
    }

    if (n->tieFor() && n->tieBack()) {
        nm["tie"] = str("continue");
    } else if (n->tieFor()) {
        nm["tie"] = str("start");
    } else if (n->tieBack()) {
        nm["tie"] = str("stop");
    }
    return nm;
}

ValList notesList(const Chord* chord, ScoreReader::PitchMode mode)
{
    ValList notes;
    for (const Note* n : chord->notes()) {
        notes.push_back(Val(noteMap(n, mode)));
    }
    return notes;
}

std::string notesText(const Chord* chord, ScoreReader::PitchMode mode)
{
    std::vector<std::string> names;
    for (const Note* n : chord->notes()) {
        int pitch = n->pitch();
        int tpc = n->tpc1();
        if (mode == ScoreReader::PitchMode::Written) {
            pitch -= n->transposition();
            tpc = n->tpc2();
        }
        names.push_back(ScoreReader::pitchName(pitch, tpc));
    }
    std::string s;
    if (names.size() == 1) {
        s = names.front();
    } else {
        s = "[";
        for (size_t i = 0; i < names.size(); ++i) {
            s += (i ? " " : "") + names[i];
        }
        s += "]";
    }
    for (const Note* n : chord->notes()) {
        if (n->tieFor()) {
            s += "~";
            break;
        }
    }
    return s;
}

// "articStaccatoAbove" -> "staccato", "articAccentBelow" -> "accent"; other symbols keep their SMuFL name.
std::string articulationName(const Articulation* a)
{
    std::string name = SymNames::nameForSymId(a->symId()).ascii();
    for (const char* suffix : { "Above", "Below" }) {
        const std::string sfx(suffix);
        if (name.size() > sfx.size() && name.compare(name.size() - sfx.size(), sfx.size(), sfx) == 0) {
            name.erase(name.size() - sfx.size());
        }
    }
    if (name.rfind("artic", 0) == 0 && name.size() > 5) {
        name = name.substr(5);
        name[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(name[0])));
    }
    return name;
}

// Tempo marks show notes as music-font symbols. Spell the common ones out, e.g. "quarter = 96".
std::string tempoTextPlain(const muse::String& text)
{
    muse::String out;
    for (size_t i = 0; i < text.size(); ++i) {
        const char16_t c = text.at(i).unicode();
        switch (c) {
        case 0xECA2: out += u"whole";
            break;
        case 0xECA3: case 0xECA4: out += u"half";
            break;
        case 0xECA5: case 0xECA6: out += u"quarter";
            break;
        case 0xECA7: case 0xECA8: out += u"eighth";
            break;
        case 0xECA9: case 0xECAA: out += u"16th";
            break;
        case 0xECB7: out += u" dotted";
            break;
        default:
            if (c < 0xE000 || c > 0xF8FF) { // skip other music-font symbols
                out += c;
            }
        }
    }
    return out.toStdString();
}

ValMap eventMap(const ChordRest* cr, const Measure* m, ScoreReader::PitchMode mode, int measureIndex)
{
    ValMap ev;
    if (measureIndex > 0) {
        ev["measure"] = Val(measureIndex);
    }
    ev["staff"] = Val(static_cast<int>(cr->staffIdx()) + 1);
    ev["voice"] = Val(static_cast<int>(cr->voice()) + 1);
    const Fraction rel = cr->tick() - m->tick();
    ev["beat"] = Val(beatOf(rel, m->timesig()));
    ev["pos"] = frac(rel);
    ev["tick"] = Val(cr->tick().ticks());

    const TDuration d = cr->durationType();
    ev["dur"] = str(durationName(d.type()));
    if (d.dots() > 0) {
        ev["dots"] = Val(d.dots());
    }
    ev["frac"] = frac(cr->actualTicks());

    if (cr->isRest()) {
        ev["type"] = str("rest");
        if (!cr->visible()) {
            ev["hidden"] = Val(true);
        }
    } else if (cr->isChord()) {
        const Chord* chord = toChord(cr);
        ev["type"] = str(chord->notes().size() > 1 ? "chord" : "note");
        ev["notes"] = Val(notesList(chord, mode));

        if (!chord->graceNotes().empty()) {
            ValList graces;
            for (const Chord* g : chord->graceNotes()) {
                ValMap gm;
                gm["when"] = str(g->isGraceAfter() ? "after" : "before");
                gm["dur"] = str(durationName(g->durationType().type()));
                gm["notes"] = Val(notesList(g, mode));
                graces.push_back(Val(gm));
            }
            ev["grace"] = Val(graces);
        }

        if (!chord->articulations().empty()) {
            ValList arts;
            for (const Articulation* a : chord->articulations()) {
                arts.push_back(str(articulationName(a)));
            }
            ev["articulations"] = Val(arts);
        }
    } else {
        ev["type"] = str(cr->typeName());
    }

    if (const Tuplet* t = cr->tuplet()) {
        ValMap tm;
        tm["ratio"] = str(std::to_string(t->ratio().numerator()) + ":" + std::to_string(t->ratio().denominator()));
        tm["start"] = frac(t->tick() - m->tick());
        tm["len"] = frac(t->ticks());
        ev["tuplet"] = Val(tm);
    }

    if (!cr->lyrics().empty()) {
        ValList lyr;
        for (const Lyrics* l : cr->lyrics()) {
            ValMap lm;
            lm["verse"] = Val(l->verse() + 1);
            lm["text"] = str(l->plainText());
            lyr.push_back(Val(lm));
        }
        ev["lyrics"] = Val(lyr);
    }
    return ev;
}

std::string eventText(const ChordRest* cr, ScoreReader::PitchMode mode)
{
    std::string s;
    if (cr->tuplet()) {
        s += "(" + std::to_string(cr->tuplet()->ratio().numerator()) + ")";
    }
    if (cr->isChord()) {
        s += notesText(toChord(cr), mode);
    } else {
        s += "r";
    }
    s += ":" + durationShort(cr->durationType());
    return s;
}

bool staffWanted(const Score* score, staff_idx_t staffIdx, const ScoreReader::MeasuresOptions& o)
{
    if (o.staff > 0 && static_cast<int>(staffIdx) + 1 != o.staff) {
        return false;
    }
    if (o.part > 0) {
        const auto& parts = score->parts();
        if (o.part > static_cast<int>(parts.size())) {
            return false;
        }
        const Staff* st = score->staff(staffIdx);
        if (!st || st->part() != parts.at(o.part - 1)) {
            return false;
        }
    }
    return true;
}

ValMap measureHeader(const Measure* m, int index)
{
    ValMap mm;
    mm["index"] = Val(index);
    // A pickup does not count in the printed measure numbers, so call it measure 0 like the score does.
    const bool pickup = index == 1 && m->isIrregular() && m->ticks() < m->timesig();
    mm["number"] = Val(pickup ? 0 : m->measureNumber() + 1);
    mm["tick"] = Val(m->tick().ticks());
    mm["timeSig"] = Val(m->timesig().toString().toStdString());
    mm["len"] = Val(m->ticks().toString().toStdString());
    if (m->isIrregular()) {
        mm["irregular"] = Val(true);
        if (pickup) {
            mm["pickup"] = Val(true);
        }
    }
    return mm;
}

std::string frameText(const Score* score, TextStyleType type)
{
    const MeasureBase* mb = score->first();
    for (; mb && !mb->isMeasure(); mb = mb->next()) {
        for (const EngravingItem* e : mb->el()) {
            if (e->isText() && toText(e)->textStyleType() == type) {
                return toText(e)->plainText().toStdString();
            }
        }
    }
    return {};
}

void addEvents(const Score* score, const Measure* m, int index, const ScoreReader::MeasuresOptions& o,
               ValList& events, std::string* text, size_t& count)
{
    for (staff_idx_t staffIdx = 0; staffIdx < score->nstaves(); ++staffIdx) {
        if (!staffWanted(score, staffIdx, o)) {
            continue;
        }
        for (voice_idx_t v = 0; v < VOICES; ++v) {
            if (o.voice > 0 && static_cast<int>(v) + 1 != o.voice) {
                continue;
            }
            const track_idx_t track = staffIdx * VOICES + v;
            std::string line;
            for (const Segment* s = m->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
                const EngravingItem* e = s->element(track);
                if (!e || !e->isChordRest()) {
                    continue;
                }
                const ChordRest* cr = toChordRest(e);
                events.push_back(Val(eventMap(cr, m, o.pitchMode, 0)));
                ++count;
                if (text) {
                    line += (line.empty() ? "" : " ") + eventText(cr, o.pitchMode);
                }
            }
            if (text && !line.empty()) {
                *text += "m" + std::to_string(index) + " s" + std::to_string(staffIdx + 1) + " v" + std::to_string(v + 1)
                         + ": " + line + "\n";
            }
        }
    }
}
}

ScoreReader::PitchMode ScoreReader::pitchModeFromString(const std::string& s)
{
    if (s == "concert") {
        return PitchMode::Concert;
    }
    if (s == "written") {
        return PitchMode::Written;
    }
    return PitchMode::Both;
}

std::string ScoreReader::pitchName(int pitch, int tpc)
{
    if (!tpcIsValid(tpc)) {
        static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return std::string(names[((pitch % 12) + 12) % 12]) + std::to_string(pitch / 12 - 1);
    }
    const int alter = static_cast<int>(tpc2alter(tpc));
    std::string s(1, static_cast<char>(tpc2stepName(tpc).unicode()));
    if (alter > 0) {
        s.append(static_cast<size_t>(alter), '#');
    } else if (alter < 0) {
        s.append(static_cast<size_t>(-alter), 'b');
    }
    const int base = pitch - alter; // the natural note's pitch
    const int octave = static_cast<int>(std::floor(base / 12.0)) - 1;
    return s + std::to_string(octave);
}

std::string ScoreReader::keyName(int fifths)
{
    static const char* major[] = { "Cb", "Gb", "Db", "Ab", "Eb", "Bb", "F", "C", "G", "D", "A", "E", "B", "F#", "C#" };
    static const char* minor[] = { "Ab", "Eb", "Bb", "F", "C", "G", "D", "A", "E", "B", "F#", "C#", "G#", "D#", "A#" };
    if (fifths < -7 || fifths > 7) {
        return "custom";
    }
    return std::string(major[fifths + 7]) + " major / " + minor[fifths + 7] + " minor";
}

ValMap ScoreReader::summary(const Score* score, const ProjectInfo& project)
{
    ValMap res;
    if (!score) {
        return res;
    }
    const std::vector<Measure*> measures = measureList(score);

    std::string title = score->metaTag(u"workTitle").toStdString();
    if (title.empty()) {
        title = frameText(score, TextStyleType::TITLE);
    }
    std::string composer = score->metaTag(u"composer").toStdString();
    if (composer.empty()) {
        composer = frameText(score, TextStyleType::COMPOSER);
    }
    res["title"] = str(title);
    res["subtitle"] = str(frameText(score, TextStyleType::SUBTITLE));
    res["composer"] = str(composer);
    res["lyricist"] = str(score->metaTag(u"lyricist"));
    res["path"] = str(project.path);
    res["displayName"] = str(project.displayName);
    res["dirty"] = Val(project.dirty);
    res["concertPitchView"] = Val(score->style().styleB(Sid::concertPitch));
    res["measures"] = Val(static_cast<int>(measures.size()));
    res["pickup"] = Val(!measures.empty() && measures.front()->ticks() < measures.front()->timesig());
    res["staves"] = Val(static_cast<int>(score->nstaves()));

    ValList parts;
    int partIndex = 0;
    for (const Part* p : score->parts()) {
        ValMap pm;
        pm["index"] = Val(++partIndex);
        pm["name"] = str(p->partName());
        const Instrument* instr = p->instrument();
        pm["instrument"] = str(instr ? instr->trackName() : muse::String());
        ValList staves;
        for (const Staff* st : p->staves()) {
            staves.push_back(Val(static_cast<int>(st->idx()) + 1));
        }
        pm["staves"] = Val(staves);
        const Interval tr = instr ? instr->transpose() : Interval();
        pm["transposing"] = Val(tr.chromatic != 0 || tr.diatonic != 0);
        if (tr.chromatic != 0 || tr.diatonic != 0) {
            // semitones from written to sounding pitch (Bb clarinet: -2)
            pm["transposeSemitones"] = Val(static_cast<int>(tr.chromatic));
            pm["transposeDiatonic"] = Val(static_cast<int>(tr.diatonic));
            if (!p->staves().empty()) {
                const int fifths = static_cast<int>(p->staves().front()->key(Fraction(0, 1)));
                pm["writtenKeyAtStart"] = str(keyName(fifths));
            }
        }
        parts.push_back(Val(pm));
    }
    res["parts"] = Val(parts);

    ValList keys;
    if (const Staff* st = score->staff(0)) {
        for (const auto& [tick, ev] : st->keyList()) {
            const Fraction t = Fraction::fromTicks(tick);
            const int idx = measureIndexAt(measures, t);
            ValMap km;
            km["measure"] = Val(idx);
            km["tick"] = Val(tick);
            const int fifths = static_cast<int>(ev.concertKey());
            km["fifths"] = Val(fifths);
            km["concertKey"] = str(keyName(fifths));
            keys.push_back(Val(km));
        }
    }
    if (keys.empty()) {
        ValMap km;
        km["measure"] = Val(1);
        km["tick"] = Val(0);
        km["fifths"] = Val(0);
        km["concertKey"] = str(keyName(0));
        keys.push_back(Val(km));
    }
    res["keySignatures"] = Val(keys);

    ValList sigs;
    Fraction last(-1, 1);
    for (size_t i = 0; i < measures.size(); ++i) {
        const Fraction ts = measures[i]->timesig();
        if (ts != last || i == 0) {
            ValMap tm;
            tm["measure"] = Val(static_cast<int>(i) + 1);
            tm["timeSig"] = Val(ts.toString().toStdString());
            sigs.push_back(Val(tm));
            last = ts;
        }
    }
    res["timeSignatures"] = Val(sigs);

    ValList tempos;
    for (size_t i = 0; i < measures.size(); ++i) {
        const Measure* m = measures[i];
        for (const Segment* s = m->first(); s; s = s->next()) {
            bool seen = false; // the same mark can be copied on several staves; list it once
            for (const EngravingItem* a : s->annotations()) {
                if (!a->isTempoText() || seen) {
                    continue;
                }
                seen = true;
                const TempoText* tt = toTempoText(a);
                ValMap tm;
                tm["measure"] = Val(static_cast<int>(i) + 1);
                tm["beat"] = Val(beatOf(s->tick() - m->tick(), m->timesig()));
                tm["bpm"] = Val(round3(tt->tempo().val * 60.0));
                tm["text"] = str(tempoTextPlain(tt->plainText()));
                tempos.push_back(Val(tm));
            }
        }
    }
    res["tempos"] = Val(tempos);
    res["startTempoBpm"] = Val(round3(score->tempo(Fraction(0, 1)).val * 60.0));
    return res;
}

ValMap ScoreReader::measures(const Score* score, const MeasuresOptions& o)
{
    ValMap res;
    if (!score) {
        return res;
    }
    const std::vector<Measure*> list = measureList(score);
    const int total = static_cast<int>(list.size());
    const int from = std::max(1, o.from);
    const int to = (o.to <= 0 || o.to > total) ? total : o.to;
    const size_t cap = static_cast<size_t>(std::clamp(o.maxEvents, 1, 5000));

    ValList measuresOut;
    std::string text;
    size_t count = 0;
    int nextFrom = 0;
    for (int idx = from; idx <= to; ++idx) {
        const Measure* m = list[idx - 1];
        ValMap mm = measureHeader(m, idx);
        ValList events;
        addEvents(score, m, idx, o, events, o.text ? &text : nullptr, count);
        mm["events"] = Val(events);
        measuresOut.push_back(Val(mm));
        if (count >= cap && idx < to) {
            nextFrom = idx + 1;
            break;
        }
    }

    res["from"] = Val(from);
    res["to"] = Val(nextFrom ? nextFrom - 1 : to);
    res["totalMeasures"] = Val(total);
    res["eventCount"] = Val(static_cast<int>(count));
    res["truncated"] = Val(nextFrom != 0);
    if (nextFrom) {
        res["nextFrom"] = Val(nextFrom);
    }
    res["pitchMode"] = str(o.pitchMode == PitchMode::Concert ? "concert" : (o.pitchMode == PitchMode::Written ? "written" : "both"));
    res["measureList"] = Val(measuresOut);
    if (o.text) {
        res["text"] = str(text);
    }
    return res;
}

ValMap ScoreReader::selection(const Score* score, bool noteInputMode, PitchMode pitchMode, int maxEvents)
{
    ValMap res;
    if (!score) {
        return res;
    }
    const std::vector<Measure*> measures = measureList(score);
    const Selection& sel = score->selection();
    const size_t cap = static_cast<size_t>(std::clamp(maxEvents, 1, 5000));

    std::vector<const ChordRest*> crs;
    ValList others;

    if (sel.isRange()) {
        res["state"] = str("range");
        const Fraction t1 = sel.tickStart();
        const Fraction t2 = sel.tickEnd();
        res["fromMeasure"] = Val(measureIndexAt(measures, t1));
        res["toMeasure"] = Val(measureIndexAt(measures, t2 - Fraction(1, 1920)));
        res["staffStart"] = Val(static_cast<int>(sel.staffStart()) + 1);
        res["staffEnd"] = Val(static_cast<int>(sel.staffEnd()));
        for (const Measure* m : measures) {
            if (m->endTick() <= t1 || m->tick() >= t2) {
                continue;
            }
            for (const Segment* s = m->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
                if (s->tick() < t1 || s->tick() >= t2) {
                    continue;
                }
                for (track_idx_t track = sel.staffStart() * VOICES; track < sel.staffEnd() * VOICES; ++track) {
                    const EngravingItem* e = s->element(track);
                    if (e && e->isChordRest()) {
                        crs.push_back(toChordRest(e));
                    }
                }
            }
        }
    } else if (sel.isList()) {
        res["state"] = str(sel.isSingle() ? "single" : "list");
        std::set<const ChordRest*> seen;
        for (const EngravingItem* e : sel.elements()) {
            const ChordRest* cr = nullptr;
            if (e->isNote()) {
                cr = toNote(e)->chord();
            } else if (e->isChordRest()) {
                cr = toChordRest(e);
            }
            if (cr) {
                if (seen.insert(cr).second) {
                    crs.push_back(cr);
                }
            } else {
                ValMap om;
                om["type"] = str(e->typeName());
                if (e->isTextBase()) {
                    om["text"] = str(toTextBase(e)->plainText());
                }
                others.push_back(Val(om));
            }
        }
        std::sort(crs.begin(), crs.end(), [](const ChordRest* a, const ChordRest* b) {
            if (a->tick() != b->tick()) {
                return a->tick() < b->tick();
            }
            return a->track() < b->track();
        });
    } else {
        res["state"] = str("none");
    }

    ValList events;
    for (const ChordRest* cr : crs) {
        if (events.size() >= cap) {
            res["truncated"] = Val(true);
            break;
        }
        const Measure* m = cr->measure();
        if (!m) {
            continue;
        }
        events.push_back(Val(eventMap(cr, m, pitchMode, measureIndexAt(measures, cr->tick()))));
    }
    res["events"] = Val(events);
    if (!others.empty()) {
        res["otherItems"] = Val(others);
    }

    const InputState& is = score->inputState();
    ValMap in;
    in["noteInput"] = Val(noteInputMode);
    if (is.track() != muse::nidx) {
        in["staff"] = Val(static_cast<int>(is.staffIdx()) + 1);
        in["voice"] = Val(static_cast<int>(is.voice()) + 1);
    }
    if (is.segment()) {
        const Fraction t = is.tick();
        const int idx = measureIndexAt(measures, t);
        in["measure"] = Val(idx);
        if (idx > 0) {
            const Measure* m = measures[idx - 1];
            in["beat"] = Val(beatOf(t - m->tick(), m->timesig()));
            in["pos"] = frac(t - m->tick());
        }
        in["tick"] = Val(t.ticks());
    }
    if (is.duration().isValid()) {
        in["duration"] = str(durationName(is.duration().type()));
        if (is.duration().dots() > 0) {
            in["dots"] = Val(is.duration().dots());
        }
    }
    in["rest"] = Val(is.rest());
    res["input"] = Val(in);
    res["pitchMode"] = str(pitchMode == PitchMode::Concert ? "concert" : (pitchMode == PitchMode::Written ? "written" : "both"));
    return res;
}
