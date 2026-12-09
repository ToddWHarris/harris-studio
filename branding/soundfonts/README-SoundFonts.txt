Harris Studio SoundFonts folder
===============================
Harris Studio plays scores with SoundFonts (.sf2 / .sf3). Put SoundFont files in this folder
(harris-studio/SoundFonts, which is share/mscore-5.0/sound inside the app folder) or in
~/Documents/HarrisStudio5/SoundFonts (~/Documents/HarrisStudio5Development/SoundFonts for development
builds). Then restart Harris Studio, open View > Mixer, and pick the
SoundFont for each instrument. GeneralUser GS is the default.

Included in the Linux release bundle
------------------------------------
GeneralUser-GS.sf2   GeneralUser GS v2.0.3 by S. Christian Collins (about 31 MB). It is in the release bundle but
                     not in the source repository. If you build from source, download it from
                     https://schristiancollins.com/generaluser.php and put GeneralUser-GS.sf2 here.
                     License: GeneralUser GS License v2.0 (free to use for private or commercial music, free to
                     use in software and to modify), see GeneralUser-GS-LICENSE.txt in the bundle.
MuseScore_General.sf3  MuseScore General v0.2.0 by S. Christian Collins (about 38 MB, the official compressed SF3,
                     from https://ftp.osuosl.org/pub/musescore/soundfont/MuseScore_General/). MIT license, see
                     MuseScore_General-LICENSE.md.

Not included (add the file here yourself, it is picked up automatically)
-----------------------------------------------------------------------
Timbres of Heaven    by Don Allen (version 4.00(G), about 440 MB, GM/GS/XG). Free to download and use from the
                     official page https://midkar.com/SoundFonts/TOH.html . It is NOT shipped with Harris Studio:
                     that page says it "may not be distributed on any site without the express written permission
                     of Don Allen, or Wayne Knazek" (All Rights Reserved), even though the file itself says
                     "GNU-GPL 2.0" and "Contains few Arachno samples". So keep your copy for your own use and do
                     not share it.
FluidR3_GM.sf2       FluidR3 GM by Frank Wen (about 141 MB, MIT license). On Linux Mint/Ubuntu:
                     sudo apt install fluid-soundfont-gm   (installs /usr/share/sounds/sf2/FluidR3_GM.sf2),
                     then copy or link it here:  ln -s /usr/share/sounds/sf2/FluidR3_GM.sf2 .

To make another SoundFont the default for new instruments, start the app with
HARRIS_STUDIO_DEFAULT_SOUNDFONT=Timbres (any part of the file name).

Muse Sounds (MuseSampler) are not available in Harris Studio: they need MuseHub / Muse Sounds Manager,
an online account and the official MuseScore build. See the handbook chapter "Network off".
