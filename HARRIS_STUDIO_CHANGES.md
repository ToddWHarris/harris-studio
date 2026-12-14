# Harris Studio: running list of changes over MuseScore

Every fix and improvement Harris Studio (first called Harris Score) adds compared with upstream MuseScore,
one dated line per change. Kept for credit to Todd W Harris. Update this list whenever a Harris Studio change is made.

How to read it:

* Dates are commit dates from the Harris Studio git history (Eastern time), which is when each change was committed on the build computer. Where a date is uncertain it says "about".
* Each line names the git commit(s) it comes from. Sources: git history on `public-prep` up to `dc425502a0` and, from Dec 14, the `lf34-crash-fixes` and `speedy-fixes` branches, the patch series and `docs/NOTES-*.md`, the handbook chapters, and the project notes.
* Version labels: "Speedy Entry prototype" (Dec 2 to 4), "Harris Score" (Dec 5 to 6), "Harris Studio 1.0.0 early release" (from Dec 7). Harris Studio's own version number is 1.0.0 throughout.

## Starting point

* About Nov 27 to 29, 2026: MuseScore Studio 4.7 (portable) installed for Todd on Laptop_1 Linux Mint by the MuseScore bot, Felix. Source: the weekly team report for Nov 23 to 29, 2026 ("The new MuseScore bot installed MuseScore Studio 4.7 there"), and memory ("previously 4.7 Portable"). The exact day is not recorded in the sources found.
* Dec 2, 2026: the Harris Studio source starts from MuseScore development commit `c117dd6` (the 5.0 line). The first Harris change is committed the same evening.

## Speedy Entry prototype (Dec 2 to 4, 2026)

* Dec 2, 2026: Speedy Entry added: a toolbar button turns on a Speedy mode where held MIDI keys are committed with a duration key (1 to 9), and a duration key with nothing held enters a rest. (`687966eef4`)
* Dec 2, 2026: Speedy Entry keeps the other held MIDI keys when one key of a chord is released. (`bc4c50e27e`)
* Dec 2, 2026: In Speedy Entry, the slash key joins the note to the previous beam or breaks the beam, with its own Speedy Entry shortcut group. (`975a1b97fa`)
* Dec 2, 2026: In Speedy Entry, G (or ;) turns the selected note into a grace note, and the backtick key makes a slashed grace note. (`ddc2110e28`)
* Dec 2, 2026: Speedy Entry toolbar toggle button placed first on the note input toolbar. (`11f5e70e1c`)
* Dec 4, 2026: Speedy Entry round 2 keys: t or = ties to the next note, Shift+T ties to the previous note, Enter adds held MIDI keys to the chord, Shift+Enter replaces the chord, s/f/n/x/v set accidentals, and ] and [ move by measure. (`cd52d00dbb`)
* Dec 4, 2026: Finale-style transport buttons: Stop, back and forward one measure, go to end, and a loop repeat count. (`4bb0a00099`, fix `144df2c5d2`)
* Dec 4, 2026: Palette keys (like Finale metatools): any palette item can be assigned to one of 12 palette key commands. (`70b4c2fc7a`)
* Dec 4, 2026: Print score and parts in one job, with copies per part, 2-up printing and double-sided padding. (`18c430a2a2`, build fixes `e9ac80abf3`)
* Dec 4, 2026: Finale .musx files can be opened directly (built on MuseScore's open pull request #31594 by rpatters1 and contributors, ported to the current code). (`cfea60a8b8`, `98de147075`, `5ccc94e95d`)
* Dec 4, 2026: Finale-style Click and Countoff settings: when to count in, how many measures, and click loudness. (`b292c20eec`)
* Dec 4, 2026: Export a part, or every part, as its own MuseScore .mscz file. (`13a7affde7`)
* Dec 4, 2026: Named bookmarks saved in the score (View > Bookmarks, Ctrl+Alt+K and Ctrl+Alt+J). (`1edb2cffaa`, fix `3bd56a34b7`)
* Dec 4, 2026: Modern look begins: status bar badge for Note input and Speedy Entry with duration and voice, softer light and dark colors, soft page shadow, calmer desk colors, rounder controls and slightly larger text. (`0294fdb510`, `3a87b8bd09`, `bdd2b9142b`, `0de1dd44d9`)

## Harris Score, the separate app (Dec 5, 2026)

* Dec 5, 2026: Modern look finished: boxed toolbar groups, with Speedy Entry in its own orange box, and 28 Lucide outline icons. (`042045c447`, modern-look notes)
* Dec 5, 2026: The prototype becomes its own app, Harris Score: own name, icon, splash, About box and settings folders, online modules (updates, cloud, Learn, language downloads) off, no welcome tour. (`c273d62d49`)
* Dec 5, 2026: Network off: all remote requests blocked, no MuseScore.com scores tab, no Muse Sounds catalogue or update checks, no welcome dialog, no Save to cloud, Publish online or online Score manager, and a Home screen without account, MuseSounds and Learn pages. (`55a519e9a6` to `86dbc6b2b4`)
* Dec 5, 2026: Help menu uses Harris Score's own offline handbook (F1), with Getting started, a keyboard shortcuts list, Ask for help and a version page; saving is local only. (`2ef3060bbe`)
* Dec 5, 2026: SoundFont fallback: when MS Basic is missing, playback uses GeneralUser GS or another SoundFont found on the computer. (LF-11 notes)
* Dec 5, 2026: Linux Mint and Ubuntu 24.04 GUI fix: libxcb-cursor.so.0 bundled. (`f0df2e12bd`)
* Dec 5, 2026: Add again (Ctrl+Alt+A, Add > Add again) reapplies the last palette item. (`d517c14cda`)
* Dec 5, 2026: Clone lyrics (Tools > Clone lyrics to selected staves) copies the top staff's lyrics to the other selected staves. (`d0f94287b5`)
* Dec 5, 2026: View > Page view style: book row or column, looseleaf row or column, and tiled, remembered between sessions. (`19f66aa4f4`)
* Dec 5, 2026: View > Studio view (Ctrl+Alt+U): continuous view with the playback toolbar and the mixer staff controls. (`ab38b831df`)
* Dec 5, 2026: 30 more Lucide outline icons for palettes, Properties and Home (58 in all). (`d6099c1a45`)

## Harris Studio 1.0.0 (Dec 7, 2026)

* Dec 7, 2026: Speedy Entry draws one symbol per key press; the automatic placeholder rests after the cursor are hidden on screen (fix for the "double insert" reported Dec 6). (`30c59e9354`)
* Dec 7, 2026: Duration, rest and dot picks arm the next note and no longer change a selection left by note input. (`f2498dfaa4`)
* Dec 7, 2026: Renamed from Harris Score to Harris Studio; Project properties shows the Harris Studio version; settings move over from the old folders. (`5f66409d2b`)
* Dec 7, 2026: SoundFont notes and third-party notice (GeneralUser GS included, Timbres of Heaven can be added for personal use but not redistributed). (`5f66409d2b`, `307acdf159`)
* Dec 7, 2026: MuseScore General SoundFont bundled, and a Get more sounds page in Mixer > Sound with Add a SoundFont. (`82e5ed0a11`, `42890c8eed`)
* Dec 7, 2026: Regular note input also hides the filler rests after the input position in the measure being entered. (`5c388a0d29`)

## Harris Studio 1.0.0, release preparation (Dec 9, 2026)

* Dec 9, 2026: Video export no longer adds the "Made with MuseScore Studio" ending. (`74b5304934`)
* Dec 9, 2026: Publish tab hidden. (`923c0cacb6`)
* Dec 9, 2026: Part names shown as plain text in the mixer and status bar. (`7212e7c332`)
* Dec 9, 2026: MuseScore logos and promo images replaced with Harris Studio art. (`caefde1d2a`)
* Dec 9, 2026: Release build copies development (or older Harris Score) settings into the HarrisStudio5 folders on first start. (`4ca1f03ce8`)
* Dec 9, 2026: Help menu: "Check for updates..." removed, then offered as "Version and updates (offline)"; Diagnostics hidden in release builds. (`6c0b14c371`, `b9a76a78da`)
* Dec 9, 2026: About box shows the short git commit as the revision. (`af8035a76e`, `57315a1351`)

## Harris Studio 1.0.0, plugins and remote control (Dec 10, 2026)

* Dec 10, 2026: Remote control: Preferences switch for the local MCP server, off by default and this computer only. (`7096252451`)
* Dec 10, 2026: Command line accepts "-platform offscreen" for headless conversion. (`26f1ca77d4`)
* Dec 10, 2026: Example plugin "Count notes" bundled; handbook chapter on plugins, the command line and remote control. (`aaef16c75c`)
* Dec 10, 2026: Preferences: empty Automatic updates section hidden. (`c561d84693`)
* Dec 10, 2026: Remote control read-back tools let AI assistants and scripts read the open score without changing it. (`ccf7564f1e`)

## Harris Studio 1.0.0, playback fixes (Dec 12, 2026)

* Dec 12, 2026: Fixed the crash when pressing Play right after Save in continuous view. (`2f882542a2`)
* Dec 12, 2026: Finale-style scrub playback: hold Ctrl+Space (all staves) or Ctrl+Shift+Space (staff under the pointer) and point at or drag across the music to hear it. (`288b2e774b`)
* Dec 12, 2026: Scrub playback plays everything sounding at any pointer position, chords and all staves together. (`b28cb30898`)
* Dec 12, 2026: Scrub playback lets held and tied notes ring for their written length without re-striking, and cuts ringing notes when scrub stops. (`dc425502a0`)
* Dec 14, 2026: This running list and the offline "What changed" revision notes page added. (branch `lf37-changes`)

## Harris Studio 1.0.0, crash fixes and Speedy Entry (Dec 14, 2026)

* Dec 14, 2026: Autosave recovery now works for scores saved as folders (an unpacked Name.mscz folder). Its autosave used to be read the wrong way and always failed with "[2010] empty document". (`1f28a94e73`)
* Dec 14, 2026: A bad autosave never stops a score from opening. It is kept to one side under a new name (nothing deleted), the last saved version opens, and a message says where the autosave was kept. (`1f28a94e73`)
* Dec 14, 2026: The corrupted-file message no longer links to MuseScore.org or opens a web browser. It says the file was not changed and offers OK. (`1f28a94e73`)
* Dec 14, 2026: Autosave now runs every 2 minutes by default (MuseScore uses 5). (`1f28a94e73`)
* Dec 14, 2026: Handbook chapter "Autosave and recovering unsaved changes". (`db3916c8ad`)
* Dec 14, 2026: Speedy Entry: the MIDI keyboard always sounds the instrument of the staff at the cursor (MIDI thru), for as long as each key is held, with sustain pedal, even when the note preview preferences are off. Playing keys never changes the score. (`76c99d995c`, LF-38)
* Dec 14, 2026: Speedy Entry: a click (left or right) only moves the cursor and selects. It never adds a note or rest, and the "click to add" ghost note is hidden. Only the Speedy Entry button is lit, not By duration. (`36e3f6a59e`, LF-26)
* Dec 14, 2026: Speedy Entry never overwrites notes already in the score. A duration key or toolbar pick only fills rests; where a note is in the way, nothing changes and a "Delete the notes first" message explains how. (`36e3f6a59e`, LF-38)
* Dec 14, 2026: Scrub playback: letting go of Ctrl+Space (or Ctrl+Shift+Space) now cuts off every note the scrub started, including a long note on an instrument that rests at the final pointer position (before, it rang on for its written length). (`dbf16e94f0`)
* Dec 14, 2026: Scrub playback: closing or switching the score stops a scrub in progress and cuts off its sound. (`dbf16e94f0`)
* Dec 14, 2026: Handbook chapter "Scrub playback" (how to use it, what it plays, when it stops, Speedy Entry, the Dec 12 Play-after-Save crash fix) and a pointer to it on the keyboard shortcuts page. (`d8a09aed6f`)
* Dec 14, 2026: Offline handbook has no website links. Links in the text to musescore.org and other websites now open the matching local handbook page, or are plain text when there is no match. The website credit links at the bottom of each adapted page are replaced by a plain-text credit line with a local link to a new "Credits and licenses" page (license.html), which names the MuseScore Studio Handbook and its contributors, the CC BY-SA 4.0 license, the source address as plain text, and the changes made. The full CC BY-SA 4.0 text is included as cc-by-sa-4.0.html. Embedded online videos and remote dark-mode picture sources are left out. (`3224047af6`, LF-37)
* Dec 14, 2026: Closing one of two Harris Studio windows no longer closes the other one too (the whole app crashed, and unsaved changes in the other window were lost; this is what happened on Laptop 2 on Dec 13 at 2:25 PM and 2:44 PM). The closed window's score view and panels are now deleted while its services still exist, the score view checks before it uses them, and a toolbar left over from a closed window no longer crashes the app when another window opens. Tested on the build computer: closing an empty window after a failed open, opening and closing more windows, closing the first window, and closing the last window (the app exits normally). (`581107a848`, LF-40)

## Planned or in progress (not counted yet)

These were requested but are not committed yet. Add them here with their date when they are committed.

* Two-window playback and copy and paste, garbled or stuck sound (LF-35).
* Paste replaces pedal markings instead of stacking them (LF-36).
