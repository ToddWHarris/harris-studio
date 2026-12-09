# Opening Finale files (.musx)

Harris Studio can open Finale `.musx` files (and `.enigmaxml`) directly, without exporting MusicXML from Finale first.

## How to open one

1. Choose **File > Open** (Ctrl+O).
2. Pick a `.musx` file. If you don't see it, choose **Finale files [experimental]** in the file type list.
3. The score opens as a new, untitled Harris Studio score. Save it as `.mscz` to keep your edits.

From a terminal you can also convert in one step:

    harris-studio -o score.pdf song.musx

## What to expect

- The importer is **experimental**. It comes from MuseScore's own open source work (built on the MIT-licensed musxdom and smufl-mapping libraries). It reads the file's data. No Finale code is used.
- Notes, rhythms, articulations, chord symbols, text and repeats come across in the test files. Layout details, such as where some volta brackets sit, may need cleanup.
- Check each imported score against Finale's printout before you rely on it.
- If a file won't open, MusicXML exported from Finale is still a good fallback (**File > Open**, then pick the `.musicxml` file).
