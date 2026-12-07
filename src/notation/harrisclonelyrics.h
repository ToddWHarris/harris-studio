/*
 * Harris Studio: "Clone lyrics" (Finale-style). Copies the lyrics of the top staff of a range selection
 * to the other selected staves, on notes that fall on the same beats.
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include "notationcommands.h"

namespace mu::notation {
struct CloneLyricsCommand {
    cprop_decl id = muse::rcommand::Command("command://notation/clone-lyrics");
    cprop_decl title = muse::MnemonicString("action", "Clo&ne lyrics to selected staves");
    cprop_decl description = muse::TranslatableString("action",
                                                      "Copy the lyrics of the top selected staff to the other selected staves");
    cprop_decl availabilities = muse::rcommand::Availability::All;
};
}
