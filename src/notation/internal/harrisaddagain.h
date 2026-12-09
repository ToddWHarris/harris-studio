/*
 * Harris Studio: "Add again". Remembers the last palette item applied to the score
 * so it can be applied again to a new selection with one command.
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

namespace mu::engraving {
class EngravingItem;
}

namespace mu::notation {
//! Copy of the palette item most recently applied in any score, or nullptr.
mu::engraving::EngravingItem* harrisLastAppliedPaletteElement();
}
