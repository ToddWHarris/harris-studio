// SPDX-License-Identifier: GPL-3.0-only
// Harris Studio example plugin: count the notes in the score and write the total as a staff text
// at the start of the first staff. Written for Harris Studio; works the same in MuseScore Studio 4 and 5.
import QtQuick 2.0
import MuseScore 3.0

MuseScore {
    version: "1.0"
    title: "Count notes"
    description: "Counts the notes in the open score and writes the total as a staff text at the start."
    categoryCode: "composing-arranging-tools"
    requiresScore: true

    function countNotes() {
        var cursor = curScore.newCursor();
        var count = 0;
        for (var track = 0; track < curScore.ntracks; ++track) {
            cursor.track = track;
            cursor.rewind(Cursor.SCORE_START);
            while (cursor.segment) {
                var el = cursor.element;
                if (el && el.type === Element.CHORD) {
                    count += el.notes.length;
                }
                cursor.next();
            }
        }
        return count;
    }

    onRun: {
        if (!curScore) {
            quit();
            return;
        }

        var count = countNotes();
        console.log("count-notes: " + count + " notes");

        curScore.startCmd();
        var cursor = curScore.newCursor();
        cursor.track = 0;
        cursor.rewind(Cursor.SCORE_START);
        var text = newElement(Element.STAFF_TEXT);
        text.text = "Notes: " + count;
        cursor.add(text);
        curScore.endCmd();

        quit();
    }
}
