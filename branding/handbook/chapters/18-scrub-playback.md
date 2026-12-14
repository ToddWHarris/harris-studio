# Scrub playback: hear the music as you point at it

Scrub playback lets you hear any part of the score without starting playback. Hold down a key combination, point at the music, and the notes under the pointer sound. It works like Finale's audio spot check ("scrubbing playback"), and it uses the instrument sounds of your score.

## How to use it

1. Click once on the score, so the score has the keyboard.
2. Put the pointer on the music, for example on beat 1 of a measure.
3. **Hold Ctrl+Space** to hear everything that sounds at that spot, on all staves.
4. **Keep holding the keys and move the pointer** along the music to hear it at your own pace. You can also hold the left mouse button and drag. You can move in any direction, at any speed, and from one staff to another.
5. **Let go of the keys** to stop. Anything still ringing is cut off.

To hear one staff on its own, hold **Ctrl+Shift+Space** instead. Only the staff under the pointer sounds. Move the pointer from staff to staff to hear each line by itself.

## What you hear

* **Every note.** Chords sound in full, and all staves sound together (or just the one staff with Ctrl+Shift+Space).
* **Anywhere in the measure.** The pointer does not have to be on a beat. You hear the notes that start at or just before the pointer.
* **Held notes ring for their written length.** A dotted half note keeps sounding for its three beats and is not struck again while you move forward over the notes it covers. Tied notes ring through the tie.
* **Moving backward.** When you move back, everything sounding at the new spot is played again from the start, and what was ringing before is cut off.
* **Tempo and dynamics.** Note lengths follow the tempo of the score, and the notes use the dynamics of the score, such as piano and forte. This follows the preference **Play preview notes with score dynamics**.
* **It makes sound even when the note preview preferences are off,** because scrubbing is something you asked for.

## When it stops

Scrub playback stops, and every note it started is cut off, as soon as any of these happens:

* you let go of Ctrl or Space,
* the Harris Studio window loses the keyboard (for example you switch to another program),
* the score is closed or you switch to another score.

Notes cut off this way include a long note on an instrument that is resting at the spot where you let go.

## When it does not start

* While the score is playing, Ctrl+Space keeps its usual job (pause and select).
* While you are typing text or lyrics, or changing an element, Ctrl+Space types a space as usual.
* If nothing happens, click once on the score. Ctrl+Space only reaches the score when the score has the keyboard.

## With Speedy Entry

Scrub playback works while Speedy Entry is on. While you scrub, clicks and drags only play the notes under the pointer. They never move the input cursor, add a note or rest, or change the score. Speedy Entry on its own keeps its own rule that a click only moves the cursor.

## Differences from Finale

* Finale plays scrubbed notes on your MIDI keyboard or the sound card. Harris Studio plays them through the instrument sounds of the score.

## Related fix on Dec 12, 2026

Harris Studio used to crash when you pressed **Play right after Save** in continuous view. This is fixed. See [What changed](what-changed.html).
