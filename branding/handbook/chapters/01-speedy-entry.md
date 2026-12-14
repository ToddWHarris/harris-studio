# Speedy Entry (round 2 keys)

Speedy Entry is a fast way to enter notes with a MIDI keyboard and the number keys. Hold the pitches on the MIDI keyboard, then press a duration key. Harris Studio adds the note or chord, clears the held keys, and moves on.

## Turning it on

Click the **Speedy Entry** button. It is the first button of the note input toolbar, in its own orange box. The status bar then shows an orange **SPEEDY ENTRY** badge with the current duration and voice. Press **Esc** to leave note input.

While Speedy Entry is on, only the Speedy Entry button is lit. The blue **By duration** button is not, because clicking in the score does not enter notes (see below). Clicking **By duration** while Speedy Entry is on switches to ordinary By duration note input, where a click enters a note again.

## Hearing the MIDI keyboard

While Speedy Entry is on, every key you play on the MIDI keyboard (for example the KeyLab) sounds with the instrument of the staff the cursor is on. Move the cursor to another staff and the keyboard plays that instrument. A note sounds as long as you hold the key, at the strength you play it, and the sustain pedal works too.

This works even when **Hear playback when adding, editing, and selecting notes**, **Play MIDI input** or **Play when setting pitch** are turned off in **Preferences > Note input > Note preview**, so you can turn those off to keep clicks quiet and still hear the keyboard. Playing keys never changes the score. The keys you hold are only entered when you press a duration number.

The MIDI keyboard has to be chosen as the **MIDI input** device in **Preferences > Audio & MIDI**, and **Enable MIDI input** has to be on in **Preferences > Note input**.

## Clicking in the score

In Speedy Entry, a click never adds a note or a rest. Clicking (or right-clicking) on a note, a rest or an empty spot in a measure moves the cursor there, on the staff you clicked, and selects what is there. The gray "ghost" note that follows the mouse in ordinary note input is not shown, because a click does not enter anything.

## Notes already in the score are safe

Speedy Entry only fills rests. It never changes a note or chord that is already in the score:

- If the cursor is on a note or chord, pressing a duration number does nothing, with or without keys held. A message **Delete the notes first** explains why. You can tick **Don't show this again**.
- If the value you pick is long enough to run into a note further on, nothing is entered either. Pick a shorter value, or delete that note first.
- Holding keys, pressing **0** (rest), **.** (dot), or picking a duration on the toolbar only gets the next entry ready. They do not change notes in the score.

To change notes that are there: select them and press **Delete** (they become rests), put the cursor on the first rest, then hold the new note or chord on the MIDI keyboard and press the duration number.

The Speedy editing keys in the next table are the exception. They are meant to change the note they work on: **t**, **=** and **Shift+T** (ties), **s**, **f**, **n**, **x**, **v** (accidentals), **Enter** and **Shift+Enter** with keys held (add to or replace the chord), **/** (beams), **g**, **;** and the backtick (grace notes). Undo (**Ctrl+Z**) takes back any of them.

## Entering notes

| Key | What it does |
|---|---|
| **1** to **9** | Commit the held MIDI keys with that duration (4 eighth, 5 quarter, 6 half, 7 whole). With no keys held, it enters a rest. |
| **0** | Rest |
| **.** | Dot |
| **Up** / **Down** | Move the pitch (also a way to enter notes without a MIDI keyboard) |

### One key press, one note

Each duration key enters one note or rest. The rest of the measure is still filled with rests behind the scenes,
because every measure in a score must add up. While Speedy Entry is on, those placeholder rests after the cursor
are not drawn in the measure you are working on, so a quarter rest at the start of a measure looks like one quarter
rest, not two. They show again when you move on or leave Speedy Entry, and they always print.

## Round 2 keys

These keys only work while the Speedy Entry button is on. They are lowercase. Shift+S, for example, is still staccato.

| Key | What it does |
|---|---|
| **t** or **=** | Tie or untie the note to the next note of the same pitch. Pressed just after entering a note, the tie is added to the next note you enter. |
| **Shift+T** | Tie or untie to the previous note |
| Hold MIDI keys + **Enter** | Add the held pitches to the chord at the cursor (a rest becomes those notes) |
| Hold MIDI keys + **Shift+Enter** | Replace the chord at the cursor with the held pitches and keep its duration |
| **s** / **f** / **n** | Sharp, flat, natural on the selected or just-entered note |
| **x** / **v** | Double sharp, double flat |
| **]** / **[** | Next measure, previous measure |
| **/** | Join the note to the previous beam, or break the beam |
| **g** or **;** | Turn the selected note into a grace note (appoggiatura) of the next note. Its time is removed from the measure. |
| **\`** (backtick) | Turn it into a slashed grace note (acciaccatura) |

## Compared with Finale

Finale's Speedy Entry tool works in a similar way. Here are the differences, in our own words:

- Finale changes a chord with plain Enter. Harris Studio uses Enter to add notes and Shift+Enter to replace them.
- Finale also ties to the previous note with Ctrl+=. Harris Studio keeps Ctrl+= for Zoom in and uses Shift+T.
- In Speedy Entry the letter **g** makes a grace note. To enter the pitch G, use the MIDI keyboard, Up/Down or Shift+G.

## Known limits

- Hearing the keyboard, clicks that only move the cursor, and the "notes already in the score are safe" rule were tested on the build computer with a virtual MIDI keyboard and automatic tests, not yet with a real KeyLab. Please report anything that sounds or behaves differently on your keyboard.
- If you saved a custom note input toolbar before, reset it (Customize toolbar > Reset) to see the Speedy Entry button.
