// Automatic input (src/input_auto_logic.h): when the controller counts as used, the mouse movement gate, and the
// button pictures shown for each setting and device.
#include "input_auto_logic.h"

#include <cstdio>
#include <cstdlib>

using namespace kk::input_auto;

namespace {

void Check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", what);
    std::exit(1);
  }
}

}  // namespace

int main() {
  // The controller: a button, a trigger past its rest, a stick past the dead zone; drift does not count.
  Check(!PadActive(0, 0, 0, 0, 0, 0, 0), "resting controller");
  Check(!PadActive(0, 10, 20, 3000, -5000, 7000, -8000), "drift and light triggers");
  Check(PadActive(0x1000, 0, 0, 0, 0, 0, 0), "the A button");
  Check(PadActive(0, 0, 255, 0, 0, 0, 0), "the right trigger");
  Check(PadActive(0, 0, 0, -32768, 0, 0, 0), "the left stick pushed");
  Check(PadActive(0, 0, 0, 0, 0, 0, 20000), "the right stick pushed");

  // Mouse movement: small knocks do not count, a real movement does.
  MotionGate g;
  Check(!g.Add(0.0, 5, 3), "a small movement");
  Check(!g.Add(1.0, 10, 10), "small movements far apart");
  Check(!g.Add(1.1, 10, 5), "still under the distance");
  Check(g.Add(1.2, 10, 0), "enough movement in half a second");
  Check(!g.Add(1.3, 5, 0), "starts again after counting");

  // Automatic: the pictures follow the device used last.
  Check(PromptStyle(true, Device::kKeyboard, true, "auto", "ps5") == "keyboard", "keyboard used last");
  Check(PromptStyle(true, Device::kPad, true, "auto", "ps5") == "ps5", "controller used last: its own pictures");
  Check(PromptStyle(true, Device::kPad, true, "xbox_series", "ps5") == "xbox_series", "a chosen controller style");
  Check(PromptStyle(true, Device::kPad, true, "keyboard", "ps5") == "ps5",
        "a saved keyboard style from Keyboard & mouse gives the controller's on the controller");
  Check(PromptStyle(true, Device::kUnknown, false, "auto", "xbox360") == "keyboard",
        "nothing used yet and no controller: the keys");
  Check(PromptStyle(true, Device::kUnknown, true, "auto", "ps5") == "ps5",
        "nothing used yet with a controller: the controller's");
  // Controller or Keyboard & mouse: the setting as before, whatever was used.
  Check(PromptStyle(false, Device::kKeyboard, true, "auto", "ps5") == "ps5", "Controller ignores the keyboard");
  Check(PromptStyle(false, Device::kPad, true, "keyboard", "ps5") == "keyboard", "Keyboard & mouse keeps the keys");
  std::puts("input automatic: ok");
  return 0;
}
