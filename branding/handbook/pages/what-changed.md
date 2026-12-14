# What changed

This page lists every fix and improvement Harris Studio adds compared with MuseScore, grouped by version and date, starting from when MuseScore was first installed for Todd W Harris. Harris Studio was first called Harris Score. The same list is kept as `HARRIS_STUDIO_CHANGES.md` in the source and is updated whenever a change is made.

Dates are the days each change was committed, Eastern time. Where a date is not certain, it says "about".

## Starting point: MuseScore Studio 4.7

* **About Nov 27 to 29, 2026.** MuseScore Studio 4.7 was installed for Todd on Laptop_1 Linux Mint. The weekly team report for Nov 23 to 29, 2026 records the install. The exact day is not recorded.
* **Dec 2, 2026.** Work on the Harris changes began on top of the MuseScore development line (5.0).

## Speedy Entry prototype (Dec 2 to 4, 2026)

### Dec 2, 2026: Speedy Entry

* A **Speedy Entry** button starts a Speedy mode. Hold notes on a MIDI keyboard and press a duration key (1 to 9) to enter them. A duration key with nothing held enters a rest.
* Releasing one key of a chord keeps the other held keys.
* The slash key joins the note to the previous beam or breaks the beam.
* G (or ;) turns the selected note into a grace note, and the backtick key makes a slashed grace note.

### Dec 4, 2026: Finale-style features

* **Speedy Entry round 2 keys:** tie to the next or previous note (t or =, Shift+T), Enter adds held keys to the chord, Shift+Enter replaces the chord, s/f/n/x/v set accidentals, and ] and [ move by measure.
* **Transport buttons:** Stop, back and forward one measure, go to end, and a loop repeat count.
* **Palette keys:** put any palette item on one of 12 keys, like Finale metatools.
* **Print score and parts** in one job, with copies per part, 2-up printing and double-sided padding.
* **Open Finale .musx files** directly (built on MuseScore's open pull request #31594 by rpatters1 and contributors).
* **Click and countoff** settings: when to count in, how many measures, and click loudness.
* **Export one file per part** as its own .mscz file.
* **Bookmarks** with names, saved in the score.
* **Modern look** begins: a status bar badge for Note input and Speedy Entry, softer colors, a soft page shadow, rounder controls and slightly larger text.

## Harris Score, the separate app (Dec 5, 2026)

### Dec 5, 2026

* Modern look finished: boxed toolbar groups, with Speedy Entry in its own orange box, and Lucide outline icons (58 in all by the end of the day).
* The prototype became its own app, **Harris Score**, with its own name, icon, splash, About box and settings folders.
* **Network off:** no update checks, no MuseScore.com sign-in, cloud saving or publishing, no Muse Sounds downloads, no Learn page and no welcome tour.
* **Offline handbook** on F1, with Getting started, a keyboard shortcuts list, Ask for help and a version page. Saving is local only.
* When MuseScore's MS Basic sound is missing, playback uses GeneralUser GS or another SoundFont found on the computer.
* Linux Mint and Ubuntu 24.04 fix: a missing graphics library (libxcb-cursor) is bundled, so the window opens.
* **Add again** (Ctrl+Alt+A) reapplies the last palette item.
* **Clone lyrics** copies one staff's lyrics to the other selected staves.
* **Page view styles:** book row or column, looseleaf row or column, and tiled.
* **Studio view** (Ctrl+Alt+U): continuous view with the playback toolbar and mixer controls.

## Harris Studio 1.0.0 (from Dec 7, 2026)

### Dec 7, 2026

* Speedy Entry shows **one symbol per key press**. The automatic filler rests after the cursor are hidden while you enter notes (fix for notes appearing doubled).
* Regular note input also hides the filler rests in the measure being entered.
* Duration, rest and dot picks set up the next note and no longer change a note left selected by note input.
* Renamed from Harris Score to **Harris Studio**. Project properties shows the Harris Studio version, and settings move over from the old folders.
* **MuseScore General** SoundFont bundled, and a **Get more sounds** page in Mixer > Sound with **Add a SoundFont**.

### Dec 9, 2026: release preparation

* Video export no longer adds the "Made with MuseScore Studio" ending.
* The Publish tab is hidden.
* Part names show as plain text in the mixer and status bar.
* MuseScore logos and promo images replaced with Harris Studio art.
* A release build carries over settings from a development build or from Harris Score on first start.
* Help menu: "Check for updates..." became **Version and updates (offline)**.
* The About box shows the short git commit as the revision.

### Dec 10, 2026: plugins and remote control

* A Preferences switch for **remote control** by AI assistants and scripts, off by default and this computer only.
* Read-back tools let AI assistants and scripts read the open score without changing it.
* The command line accepts `-platform offscreen` for conversion without a screen.
* An example plugin, **Count notes**, is included.
* The empty Automatic updates section in Preferences is hidden.

### Dec 12, 2026: playback

* Fixed a crash when pressing **Play right after Save** in continuous view.
* **Scrub playback:** hold Ctrl+Space (all staves) or Ctrl+Shift+Space (the staff under the pointer) and point at or drag across the music to hear it.
* Scrub playback plays chords and all staves together, anywhere in the measure.
* Held and tied notes ring for their written length during scrub, and ringing notes stop when scrub stops.

### Dec 14, 2026: crash fixes and Speedy Entry

* This "What changed" page was added to the offline handbook.
* **Autosave recovery** now works for scores saved as folders. Before, their unsaved changes could not be brought back.
* **A bad autosave never stops a score from opening.** The bad backup is kept to one side (nothing is deleted), the last saved version opens, and a message tells you where the backup was kept. See *Autosave and recovering unsaved changes*.
* The **corrupted-file message** no longer links to MuseScore.org or opens a web browser.
* **Autosave runs every 2 minutes** (MuseScore uses 5), so less work is lost if the app closes unexpectedly.
* **Speedy Entry: hear the MIDI keyboard.** Every key sounds with the instrument of the staff the cursor is on, for as long as you hold it, with the sustain pedal, even when the note preview preferences are turned off.
* **Speedy Entry: clicks only move the cursor.** A click never adds a note or rest. Only the Speedy Entry button is lit, not By duration.
* **Speedy Entry: notes already in the score are safe.** Number keys and duration picks only fill rests. To change notes, delete them first, then hold the new notes and press the number. A "Delete the notes first" message explains this when needed.

### Dec 14, 2026: scrub playback polish

* **Scrub playback no longer leaves notes hanging.** Before, letting go of Ctrl+Space only cut off the instruments sounding at the last pointer position. A long note on an instrument that was resting at that spot kept ringing for its written length. Now every note the scrub started is cut off when it stops.
* **Closing or switching the score stops a scrub in progress** and cuts off its sound.
* **New handbook chapter, Scrub playback,** which explains how to use scrub playback, what it plays, when it stops, and how it works with Speedy Entry. It also notes the Dec 12 fix for the crash when pressing Play right after Save. See *Scrub playback*.

### Dec 14, 2026: offline handbook with no website links

* **The offline handbook no longer links to any website.** Links in the text that went to musescore.org or other websites now open the matching page in this handbook, or are plain text when there is no matching page.
* **One Credits and licenses page** replaces the website credit links that were at the bottom of each adapted page. It names the MuseScore Studio Handbook and its contributors, gives the license (Creative Commons Attribution-ShareAlike 4.0 International, CC BY-SA 4.0), writes the source address as plain text, and says the pages were adapted. Each adapted page still says it is adapted from the MuseScore Studio Handbook and links to the Credits and licenses page.
* **The full CC BY-SA 4.0 license text** is included in the handbook so it can be read offline.
* Online videos that were embedded in the original handbook pages are left out, and the dark-mode copies of pictures that loaded from the web are no longer used.

### Dec 14, 2026: closing a window no longer closes the other one

* **Closing one of two windows is safe now.** Before, when two Harris Studio windows were open and you closed one, the other one closed by itself a moment later and its unsaved changes were lost. Harris Studio was actually crashing while it tidied up the closed window. Now the other window stays open and keeps working, and you can open and close more windows as often as you like.
* When you close the last window, Harris Studio closes normally. As always, it asks first if a score has unsaved changes.
