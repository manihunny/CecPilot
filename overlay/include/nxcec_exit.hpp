#pragma once

#include <tesla.hpp>

namespace nxcec {

/*
 * hide() removes the overlay layer; ovlloader stays alive so the hotkey works.
 * close() returns to ovlmenu (Ultrahand menu flashes).
 * Writing exit_flag kills ovlloader - do not use that.
 */
inline void hideOverlayLayer() {
    tsl::Overlay::get()->hide();
}

} // namespace nxcec
