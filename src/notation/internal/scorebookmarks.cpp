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
#include "scorebookmarks.h"

#include <algorithm>

using namespace mu::notation;
using namespace muse;

// Format: one bookmark per line, "<measure>\t<name>". Tabs and newlines in names are replaced by spaces.
static String cleanName(const String& name)
{
    String s = name;
    s.replace(u'\t', u' ');
    s.replace(u'\n', u' ');
    s.replace(u'\r', u' ');
    return s.trimmed();
}

ScoreBookmarkList bookmarks::parse(const String& stored)
{
    ScoreBookmarkList list;
    for (const String& line : stored.split(u'\n')) {
        const size_t tab = line.indexOf(u'\t');
        if (tab == muse::nidx || tab == 0) {
            continue;
        }
        bool ok = false;
        const int measureNo = line.left(tab).toInt(&ok);
        if (!ok || measureNo < 1) {
            continue;
        }
        ScoreBookmark b;
        b.measureNo = measureNo;
        b.name = cleanName(line.mid(tab + 1));
        if (b.name.empty()) {
            b.name = defaultName(measureNo);
        }
        addOrReplace(list, b);
    }
    return list;
}

String bookmarks::serialize(const ScoreBookmarkList& list)
{
    String out;
    for (const ScoreBookmark& b : list) {
        if (!out.empty()) {
            out += u"\n";
        }
        out += String::number(b.measureNo) + u"\t" + cleanName(b.name);
    }
    return out;
}

String bookmarks::defaultName(int measureNo)
{
    return String(u"Measure %1").arg(measureNo);
}

void bookmarks::addOrReplace(ScoreBookmarkList& list, const ScoreBookmark& bookmark)
{
    ScoreBookmark b = bookmark;
    b.measureNo = std::max(1, b.measureNo);
    b.name = cleanName(b.name);
    if (b.name.empty()) {
        b.name = defaultName(b.measureNo);
    }

    const String key = b.name.toLower();
    list.erase(std::remove_if(list.begin(), list.end(), [&key](const ScoreBookmark& x) {
        return x.name.toLower() == key;
    }), list.end());
    list.push_back(b);
    std::stable_sort(list.begin(), list.end(), [](const ScoreBookmark& a, const ScoreBookmark& c) {
        return a.measureNo != c.measureNo ? a.measureNo < c.measureNo : a.name < c.name;
    });
}

bool bookmarks::remove(ScoreBookmarkList& list, const String& name)
{
    const String key = cleanName(name).toLower();
    const size_t before = list.size();
    list.erase(std::remove_if(list.begin(), list.end(), [&key](const ScoreBookmark& x) {
        return x.name.toLower() == key;
    }), list.end());
    return list.size() != before;
}
