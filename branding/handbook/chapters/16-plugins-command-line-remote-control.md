# Plugins, the command line and remote control

Harris Studio has three ways for other programs and your own scripts to work with it. All three work fully offline.

## Plugins

Plugins are small add-ons written in QML (a kind of JavaScript). They can read a score, change it and show up in the menus. Most MuseScore Studio 4 plugins work in Harris Studio.

**Turn a plugin on**

1. Choose **Extensions > Manage extensions** (or the **Plugins** tab on the Home screen).
2. Click a plugin, then click **Enable**.
3. It now appears in the **Extensions** menu. Choose it there to run it.

Plugins are off until you enable them. To reload the list after you add a file, click **Reload plugins** on the Plugins tab.

**Add a plugin**

Put the plugin's `.qml` file (or its folder) in your Plugins folder. By default that is `Documents/HarrisStudio5/Plugins`, and you can change it in **Preferences > Folders**. Harris Studio has no online plugin store, so you add plugins by copying files.

Harris Studio comes with one small example, **Count notes**. It counts the notes in the open score and writes the total as a staff text at the start of the first staff. You can open its file in a text editor to see how a plugin is made.

A plugin can change your scores and can start other programs on your computer, so only add plugins you trust.

## The command line

Harris Studio can convert and export files without opening its window. Open a terminal in the Harris Studio folder and run, for example:

    ./harris-studio -o song.pdf song.mscz
    ./harris-studio -o song.musicxml song.mscz
    ./harris-studio -o song.mp3 song.mscz
    ./harris-studio -o song.wav song.mscz

The file type comes from the end of the output name. PDF, PNG, SVG, MusicXML (`.musicxml` or `.mxl`), MIDI, MP3, WAV, FLAC, OGG and `.mscz` all work.

On a computer without a screen (a server, for example), add `-platform offscreen`:

    ./harris-studio -platform offscreen -o song.pdf song.mscz

**Many files at once**

Write a job file, for example `jobs.json`:

    [
      { "in": "song1.mscz", "out": "song1.pdf" },
      { "in": "song2.mscz", "out": ["song2.pdf", "song2.musicxml", "song2.mp3"] }
    ]

Then run:

    ./harris-studio -platform offscreen -j jobs.json

A few more useful options: `-P` exports the score and all its parts to one PDF, `-r 300` sets the resolution for PNG pictures, and `-b 192` sets the MP3 bitrate. `./harris-studio --help` lists them all.

## Remote control for AI assistants and scripts

Harris Studio has a built-in remote-control server. AI assistants and your own scripts can use it to run Harris Studio commands, such as opening and saving scores, entering notes and starting playback. It speaks MCP (the Model Context Protocol), which many AI tools understand.

**Turn it on**

1. Open **Preferences > General**.
2. Under **AI assistants and scripts**, tick **Allow AI assistants and scripts to control Harris Studio (this computer only)**.

The server starts right away, and it stops as soon as you untick the box. You don't need to restart. It is off until you turn it on.

**How to connect**

The address is `http://127.0.0.1:2212/mcp`. Point your AI tool's MCP settings at that address (the "streamable HTTP" kind of connection). The server only answers programs running on this computer. Other computers on your network and the internet can't reach it.

Each Harris Studio command becomes a tool, for example `project.open`, `notation.add-note`, `playback.play` and `project.save`. The AI tool can ask for the full list, which has a little over 300 tools.

A few tools open a window in Harris Studio and wait for someone to click in it, so they are not much use from a script. Tools for online services (publishing, cloud saving and online sounds) are left out, because Harris Studio works offline.

**Reading a score**

Three tools let an AI assistant or script read what is in the open score. They only look. They never change the score, they add nothing to Undo, and they don't mark the score as changed.

* `notation.read-score-summary` gives the title and composer, the parts and their instruments, how many staves each part has, the number of measures, the key and time signatures (and where they change), the tempo marks, the file's location and whether there are unsaved changes.
* `notation.read-measures` lists the notes and rests in a range of measures. You can ask for one part, one staff or one voice. Each note gives its measure, beat, length and pitch (for example `C#4`), plus ties, triplets and other tuplets, grace notes, articulations and lyrics.
* `notation.read-selection` reads what is selected, in the same way, and tells where the note input cursor is: the measure, beat, staff, voice and the note length that is chosen.

Measures are counted from 1, starting with the first measure in the score. If the score starts with a pickup (a short first measure), the pickup is measure 1 here, even though the printed measure numbers start after it.

For transposing instruments such as a clarinet in B flat, pitches are given as they sound (concert pitch). The note as written in the part is added next to it. Ask for `"pitch": "written"` or `"pitch": "concert"` to get only one of the two.

Long scores come in pages. If the answer says `"truncated": true`, ask again with `from` set to the `nextFrom` number it gives.

Here is an example. A script asks for measures 2 and 3 of the piano part with a short text listing:

    notation.read-measures  {"from": 2, "to": 3, "part": 2, "format": "text"}

The `text` part of the answer reads:

    m2 s2 v1: [G4 B4 D5]:2 (3)A4:8 (3)B4:8 (3)C5:8 G4~:4
    m2 s3 v1: G2:1
    m3 s2 v1: G4:2 B4:4 A4:4
    m3 s2 v2: D4:4 E4:4 F#4:2
    m3 s3 v1: [G2 D3]:1

Each line is one measure (`m`), staff (`s`) and voice (`v`). Notes in square brackets form a chord. After the colon comes the length: `1` is a whole note, `2` a half, `4` a quarter, `8` an eighth, a dot means a dotted note and `M` a whole-measure rest. `(3)` marks a note in a triplet, `~` a note tied to the next one, and `r` a rest. The full answer also has every note in detail, with its MIDI pitch number.

**For developers**

Starting Harris Studio with `HARRIS_STUDIO_REMOTE_CONTROL=1` turns the server on for that session no matter what the switch says, and `HARRIS_STUDIO_REMOTE_CONTROL=0` keeps it off. This is handy for tests.

The remote-control server works even though Harris Studio blocks the internet, because it never leaves your computer.
