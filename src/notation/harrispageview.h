/*
 * Harris Studio: View > Page view style commands.
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include "notationcommands.h"
#include "async/notification.h"

namespace mu::notation {
struct PageViewBookRowCommand {
    cprop_decl id = Command("command://notation/page-view-style/book-row");
    cprop_decl title = MnemonicString("action", "&Book style: row");
    cprop_decl description = TranslatableString("action", "Page view: facing-page spreads side by side");
    cprop_decl decoration = Decoration(Checkable::Yes);
    cprop_decl availabilities = Availability::All;
};
struct PageViewBookColumnCommand {
    cprop_decl id = Command("command://notation/page-view-style/book-column");
    cprop_decl title = MnemonicString("action", "B&ook style: column");
    cprop_decl description = TranslatableString("action", "Page view: facing-page spreads stacked top to bottom");
    cprop_decl decoration = Decoration(Checkable::Yes);
    cprop_decl availabilities = Availability::All;
};
struct PageViewLooseleafRowCommand {
    cprop_decl id = Command("command://notation/page-view-style/looseleaf-row");
    cprop_decl title = MnemonicString("action", "&Looseleaf style: row");
    cprop_decl description = TranslatableString("action", "Page view: single pages side by side");
    cprop_decl decoration = Decoration(Checkable::Yes);
    cprop_decl availabilities = Availability::All;
};
struct PageViewLooseleafColumnCommand {
    cprop_decl id = Command("command://notation/page-view-style/looseleaf-column");
    cprop_decl title = MnemonicString("action", "Looseleaf style: &column");
    cprop_decl description = TranslatableString("action", "Page view: single pages top to bottom");
    cprop_decl decoration = Decoration(Checkable::Yes);
    cprop_decl availabilities = Availability::All;
};
struct PageViewTiledCommand {
    cprop_decl id = Command("command://notation/page-view-style/tiled");
    cprop_decl title = MnemonicString("action", "&Tiled (four pages per row)");
    cprop_decl description = TranslatableString("action", "Page view: single pages in rows of four");
    cprop_decl decoration = Decoration(Checkable::Yes);
    cprop_decl availabilities = Availability::All;
};

inline muse::async::Notification& harrisPageViewStyleChanged()
{
    static muse::async::Notification n;
    return n;
}
}
