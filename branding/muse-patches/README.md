# Changes to the `muse/` framework

`muse/` is a git submodule that points at the upstream MuseScore framework
(https://github.com/musescore/muse_framework, commit `f226c372fe33eff16fdd1f232344557f9e15ec3a`).
Harris Studio needs a few edits inside it. They are kept here as a patch so the published source is
complete and a fresh clone builds the same app.

What the patch changes (16 files):

* Network is always off unless you set `HARRIS_STUDIO_ALLOW_NETWORK=1`, and the remote control port is off
  unless you set `HARRIS_STUDIO_REMOTE_CONTROL=1` (`framework/network`, `framework/rcontrol`).
* SoundFont fallback: when MuseScore's default "MS Basic" SoundFont is not installed, play with another
  installed SoundFont (`framework/audio/engine/.../fluidresolver.cpp`).
* Audio and MIDI client names read "Harris Studio" (ALSA, JACK, PipeWire) and the shortcuts file filter
  (`framework/audio`, `framework/midi`, `framework/shortcuts_v2`).
* The modern look: boxed toolbar groups and softer controls (`framework/uicomponents`, `framework/ui`).

One more change is a file copy, not a patch: the icon font
`muse/framework/ui/data/MusescoreIcon.ttf` is replaced by `branding/icons/MusescoreIcon.lucide.ttf`
(Lucide outline icons, ISC license).

## Apply it

After `git submodule update --init`, run this from the top of the repository:

    buildscripts/harris-studio/apply-muse-patches.sh

It is safe to run more than once. Use `--check` to only report whether the framework is already patched.
After you move the `muse` submodule to a newer upstream commit, run it again and fix any hunk that no
longer applies.
