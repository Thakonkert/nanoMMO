#ifndef NANOMMO_CLIENT_UI_PAGE_PARTS_H_
#define NANOMMO_CLIENT_UI_PAGE_PARTS_H_

#include <span>

#include <imgui.h>

#include "client/ui/game_menu.h"

namespace nanommo {

/// Height of the title of a menu page.
float PageHead(const MenuPage& page);

/// A TextBox with a button of the same width under it. True once Enter or the
/// button sends a text, which stays in the box. Neither does while it isn't
/// enabled.
bool AskBox(const char* id, const char* hint, std::span<char> text,
            const char* button, ImVec2 at, float wide, bool enabled = true);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_PAGE_PARTS_H_
