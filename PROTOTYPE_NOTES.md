# Speedy Entry PROTOTYPE notes

Status: PROTOTYPE, not verified in the running app. Compiles and passes the unit tests listed at the end; nobody has
used it in a GUI session.

Base: MuseScore c117dd6 (dev branch, 5.0 line), branch `speedy-entry-proto`.
muse_framework: pinned f226c372fe33eff16fdd1f232344557f9e15ec3a was fetched and unpacked into ./muse (not a git
submodule in this copy, excluded from commits). muse_deps pinned 2af14597d74bdccb5cf0ca81297c6a324aa2412e unpacked
into ./muse_deps. No mismatch with the pinned versions.
Plan and research: /workspace/quire/research/musescore-speedy-entry-research.md (sections "Line-level change map"
and "Speedy Entry button"). Every code change carries the tag "PROTOTYPE, not verified".
No Finale code or assets were used; behavior comes from the Finale manual description only.

## What it does

A new toolbar button "Speedy Entry" (first item of the default note input toolbar, icon MIDI_INPUT, command
`command://notation/toggle-speedy-entry`) starts or switches to Input by duration and turns on a Speedy Entry flag
(`INotationNoteInput::isSpeedyEntry`). While the flag is on:

1. Held-pitch buffer follows the keys physically down (patch 2). NoteOff removes only its own key; NoteOn with
   velocity 0 counts as NoteOff.
2. A duration key (1 to 9, MuseScore's own mapping, 4 eighth, 5 quarter, 6 half, 7 whole) commits the buffer; with an
   empty buffer (no key held) it enters a rest. After the commit the buffer is cleared, inside the same undo
   transaction (patch 1). The first Up/Down press after a clear starts from the staff middle line.
3. Shortcut scope NOTATION_SPEEDY_ENTRY (priority 10, active only in Speedy Entry) holds the Speedy preset:
   - `/` and `Num+/`: `toggle-beam-join` (join to previous if not beamed to it, else break left). Outranks the
     acciaccatura binding on `/` in NOTATION_SELECTION (priority 6), so normal input is unchanged.
   - `G` and `;`: `convert-to-grace-note/appoggiatura`. In Speedy Entry the letter G no longer sets the pitch G;
     use the MIDI keyboard, Up/Down, or Shift+G (add G to the chord) for that. A..F letters are unchanged.
   - backtick: `convert-to-grace-note/acciaccatura` (slashed). Overrides next-section navigation in Speedy only.
   - Number keys, 0 (rest), `.` (dot) are not rebound; they fall through to the NOTATION scope.
4. Convert to grace (`EditNote::convertSelectedNoteToGrace`): the selected note (in note input, the one just
   entered) becomes a grace chord (all notes of the chord kept) of the FOLLOWING chord in the same measure and voice,
   and the time of the converted note is deleted (the measure gets shorter, via `Score::cmdTimeDelete`). Refused (no
   change, command returns NotAllowed) if there is no following chord, the next entry is a rest, it is in another
   measure, a tuplet is involved, or the note is already a grace note.

## Commits (in order)

1. Speedy Entry flag, rest when nothing held, clear held pitches after duration commit
   (notationnoteinput.cpp/.h, inotationnoteinput.h)
2. Keep the remaining held MIDI keys when one key releases (notationmidiinput.cpp/.h)
3. Slash toggles beam join + NOTATION_SPEEDY_ENTRY scope (editbeam, notationcommands.h, register, controller,
   interaction, mock, appshortcutsscopes, shortcuts.json)
4. G converts the selected note into a grace note (editnote, commands, interaction, shortcuts.json)
5. Speedy Entry toolbar toggle button (command, controller, commands state, noteinputbarmodel)
6. Engraving unit tests (speedyentry_tests.cpp)
7. This file

## Known limits and open decisions

- Not Finale-verified: what Finale does when the next entry is a rest, whether it shortens the measure or leaves
  space, whether `/` acts on the note under the insertion bar versus the just entered note. Here `/` and G act on the
  selected note, which in note input is the last note entered.
- After a commit the buffer is cleared even if the MIDI keys are still held, so a second duration key with the keys
  still down enters a rest. Release and press again to repeat.
- Converting a grace note back to a normal note is not implemented.
- The Speedy Entry button stays pressed together with the Input by duration button. The M key (by duration) turns
  Speedy off, because endNoteInput clears the flag. There is no keyboard shortcut for the Speedy button itself.
- A user who saved a custom note input toolbar may not see the new button (merge behavior not checked).
- The web/appshell copy of appshortcutsscopes (web build) and the legacy shortcuts.xml, shortcuts_mac.json and
  shortcuts_azerty.json were not touched.
- Not tested: staves with transposition (written pitch), drum and tab staves, linked staves, tuplets, ties, multiple
  voices, realtime/rhythm input methods, undo/redo through the UI for the note-input changes (patches 1 and 2).
- Preferences UI entry was skipped: Speedy behavior is tied to the mode, not to a setting.

## Build and tests (box only)

Build dir /workspace/musescore-build/b (Qt 6.11.2 via aqtinstall, gcc 14, Ninja, Release -O1, non-unity, unit tests on).
Binary: /workspace/musescore-build/b/src/app/mscore (195 MB, "MuseScoreStudio5Development 5.0.0"). The full
`ninja src/app/mscore` finished (814 steps after the earlier library build).
Build fix needed: four notationscene qml headers (notationruler.h, noteinputcursor.h, pendingtupletmarker.h,
playbackcursor.h) were not self-contained and only compile in unity builds; includes added (separate commit).

Unit tests that passed: notation_tests 25/25, muse_shortcuts_tests 24/24, existing beam/note/tuplet/duration/note-input
engraving suites 145/145, new Engraving_SpeedyEntryTests 8/8.

Headless smoke test (QT_QPA_PLATFORM=offscreen, private HOME): `mscore --version` works, `mscore -o out.musicxml in.mscx`
converts a test score (exit 0). GUI under Xvfb (software rendering, private HOME), logs in
gui_shortcut_log_excerpt.txt, screenshots saved next to the patches:
- shortcuts.json with the new NOTATION_SPEEDY_ENTRY scope loaded with no parse, scope or command warnings.
- The toolbar shows the "Speedy Entry" button first (tooltip "Speedy Entry"); clicking it turns it, and Input by
  duration, on (both highlighted) with the input cursor shown.
- `5` with nothing held entered a quarter REST (status bar "Rest(s); Duration: Quarter").
- `/` in Speedy mode dispatched toggle-beam-join, although acciaccatura on `/` was also a candidate (scope priority
  works). It was pressed while a rest was selected, so the beam effect itself was not checked in the GUI.
- `G` on a selected note dispatched convert-to-grace-note and the note became a small grace note on the next note;
  Ctrl+Z reverted it visually.
- Unrelated log noise: missing braille tables, soundfont, workspace and audio synth asserts (app is not installed).

Not verifiable without a person with a MIDI keyboard: holding keys while pressing a duration key, releasing one key of
a chord, velocity/preview playback, chord entry, repeated durations with keys held, real timing of the 20 ms batch,
feel of the Finale-style flow. Also untested: the toolbar Customise dialog, a saved custom toolbar, transposing
instruments, tuplets, multiple voices.

## Windows build plan (not started, nothing installed)

Toolchain: Visual Studio 2022 (MSVC 14.4x, Desktop C++ workload), CMake 3.24+, Ninja, Git, Python 3, 7-Zip; Qt 6.11.2
msvc2022_64 with modules qt5compat, qtnetworkauth, qtshadertools, qtwebsockets (aqtinstall works); fetch ./muse and
./muse_deps at the pinned commits (they provide the prebuilt Windows libraries); run `ninja_build.bat -t install` style
build via the repo's buildscripts/ci/windows scripts; installer via the WiX-based package step in
buildscripts/ci/windows (needs WiX and Windeployqt), or just zip the install folder for a test. Note: use unity build ON
like upstream, or keep the header fixes in this branch. Allow 10 to 20 GB disk and about 1 to 2 hours.
