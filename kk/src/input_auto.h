// Automatic input: the keyboard and the controllers both work, and the button pictures follow the one used last
// (input_auto_logic.h).
#pragma once

#include <cstdint>

#include "input_auto_logic.h"

namespace rex::ui {
class Window;
}

namespace kk::input_auto {

// Listens to the window for keys, mouse buttons and mouse movement.
void Install(rex::ui::Window* window);
// The mouse moved while locked to the window (mouse_look.cpp), in pixels.
void OnMouseMotion(float dx, float dy);
// Player one's controller state as the game read it (input_remap.cpp, guest XINPUT_STATE, big endian).
void OnPadState(const uint8_t* state);
Device Last();
// kk_input_auto: Input is Automatic.
bool Enabled();

}  // namespace kk::input_auto
