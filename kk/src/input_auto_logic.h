// Automatic input (owner, 21 Dec 2026): Input "Automatic" (kk_input_auto, the default) keeps the keyboard and mouse
// on next to the controllers (the SDK merges every device into player one, king_kong_app.h UseOneControllerSlot)
// and follows the device used last: the game's button pictures show the keys after the keyboard or mouse was used
// and the controller's buttons after the controller was (glyphs.cpp), with no restart and no setting to change.
//
// Which device was used last: a key, a mouse button or a real mouse movement means the keyboard and mouse
// (input_auto.cpp listens to the window); the controller state moving while no key or mouse button is held means
// the controller (the keyboard's own presses reach the game through the same controller state, so they count only
// when nothing on the keyboard or mouse is held).
#pragma once

#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>

namespace kk::input_auto {

enum class Device { kUnknown, kPad, kKeyboard };

// Past the stick dead zone XInput suggests (7849 left, 8689 right), so a resting stick's drift does not count.
inline constexpr int kStickActive = 12000;
inline constexpr int kTriggerActive = 40;

// The controller state the game reads (XINPUT_GAMEPAD): is anything pressed or pushed?
inline bool PadActive(uint16_t buttons, uint8_t lt, uint8_t rt, int16_t lx, int16_t ly, int16_t rx, int16_t ry) {
  return buttons != 0 || lt > kTriggerActive || rt > kTriggerActive || std::abs(int(lx)) > kStickActive ||
         std::abs(int(ly)) > kStickActive || std::abs(int(rx)) > kStickActive || std::abs(int(ry)) > kStickActive;
}

// Mouse movement counts as using the mouse once it adds up to this many pixels within kMotionWindow seconds, so a
// knock of the desk does not swap the pictures.
inline constexpr double kMotionPixels = 40.0;
inline constexpr double kMotionWindow = 0.5;

struct MotionGate {
  double sum = 0, since = -1;
  // True when this movement (at `now` seconds) makes the mouse count as used.
  bool Add(double now, double dx, double dy) {
    if (since < 0 || now - since > kMotionWindow) {
      since = now;
      sum = 0;
    }
    sum += std::abs(dx) + std::abs(dy);
    if (sum < kMotionPixels) return false;
    since = -1;
    return true;
  }
};

// The button pictures the game shows. `setting` is kk_button_prompts ("auto", a controller's style, or "keyboard"),
// `detected` the connected controller's style. With automatic input the keyboard's pictures follow the device used
// last: before anything is used, the keyboard's when no controller is connected.
inline std::string PromptStyle(bool automatic, Device last, bool pad_connected, std::string_view setting,
                               std::string_view detected) {
  const std::string pad = setting == "auto" || setting == "keyboard" ? std::string(detected) : std::string(setting);
  if (!automatic) return setting == "auto" ? std::string(detected) : std::string(setting);
  if (last == Device::kKeyboard || (last == Device::kUnknown && !pad_connected)) return "keyboard";
  return pad;
}

}  // namespace kk::input_auto
