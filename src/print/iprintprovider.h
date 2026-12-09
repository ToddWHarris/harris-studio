/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#ifndef MU_PRINT_IPRINTPROVIDER_H
#define MU_PRINT_IPRINTPROVIDER_H

#include <functional>
#include <vector>

#include <QString>

#include "modularity/imoduleinterface.h"
#include "types/ret.h"
#include "notation/inotation.h"

namespace mu::print {
class IPrintProvider : MODULE_CONTEXT_INTERFACE
{
    INTERFACE_ID(IPrintProvider)

public:
    virtual ~IPrintProvider() = default;

    virtual muse::Ret printNotation(notation::INotationPtr notation) = 0;

    // PROTOTYPE, not verified: Finale-style "print score and parts" in one job (finale-top5 branch).
    // Shows a dialog to pick scores/parts, copies per row, 2-up; then the system print dialog.
    // prepare() is called with the chosen notations before they are painted (init parts, layout, page view).
    struct PrintItem {
        QString name;
        notation::INotationPtr notation;
        int copies = 1;
        bool selected = true;
    };
    using PrepareFunc = std::function<void (const std::vector<notation::INotationPtr>&)>;
    virtual muse::Ret printNotations(std::vector<PrintItem> items, const PrepareFunc& prepare) = 0;
};
}

#endif // MU_PRINT_IPRINTPROVIDER_H
