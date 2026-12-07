# Network off, and how to allow it

Harris Studio works fully offline. It never contacts any server on its own.

## What is off

- No update checker, "what's new" or news feeds. **Help > Check for updates** shows a local page with your version instead.
- No MuseScore.com sign-in, cloud saving, uploads or score manager. **Save** always writes a file on your computer.
- No Muse Sounds or MuseHub downloads or update checks, no Learn page, no telemetry or crash uploads.
- No open network port. The developer remote-control port is closed.
- The handbook, Getting started, keyboard shortcuts and Ask for help pages are local files that open in your browser.

As a safety net, the app blocks every request to a remote server, even from parts not listed above.

## Allowing the network (advanced)

Most people never need this. Start Harris Studio from a terminal with:

    HARRIS_STUDIO_ALLOW_NETWORK=1 ./harris-studio

That lifts the safety net for that session only. The removed online features stay removed because they are not built in. It only matters for things such as extensions that fetch data.

To open the developer remote-control port (for testing tools) use `HARRIS_STUDIO_REMOTE_CONTROL=1`. It listens only on this computer (127.0.0.1).

## Settings folders

Harris Studio keeps its own settings in `~/.config/HarrisStudio` and its data in `~/.local/share/HarrisStudio`. It never reads or changes MuseScore's folders, so both apps can be installed side by side.
