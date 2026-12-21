// Automatic input: which device was used last (input_auto_logic.h).
#include "input_auto.h"

#include <atomic>
#include <chrono>
#include <mutex>
#include <set>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ui/ui_event.h>
#include <rex/ui/window.h>
#include <rex/ui/window_listener.h>

#include "settings.h"

namespace kk::input_auto {
namespace {

std::atomic<Device> g_last{Device::kUnknown};
std::mutex g_mutex;
std::set<int> g_keys_held;  // virtual keys down now (under g_mutex)
std::atomic<int> g_buttons_held{0};
MotionGate g_motion;  // under g_mutex

double Now() {
  static const auto start = std::chrono::steady_clock::now();
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

void Use(Device d) {
  if (g_last.exchange(d, std::memory_order_relaxed) != d)
    REXLOG_INFO("KK: input in use: {}", d == Device::kKeyboard ? "keyboard and mouse" : "controller");
}

// Sees every key and mouse event first and passes it on untouched.
class Listener final : public rex::ui::WindowInputListener {
 public:
  void OnKeyDown(rex::ui::KeyEvent& e) override {
    {
      std::lock_guard lock(g_mutex);
      g_keys_held.insert(int(e.virtual_key()));
    }
    Use(Device::kKeyboard);
  }
  void OnKeyUp(rex::ui::KeyEvent& e) override {
    std::lock_guard lock(g_mutex);
    g_keys_held.erase(int(e.virtual_key()));
  }
  void OnMouseDown(rex::ui::MouseEvent&) override {
    g_buttons_held.fetch_add(1, std::memory_order_relaxed);
    Use(Device::kKeyboard);
  }
  void OnMouseUp(rex::ui::MouseEvent&) override {
    if (g_buttons_held.fetch_sub(1, std::memory_order_relaxed) <= 0) g_buttons_held.store(0);
  }
  void OnMouseMove(rex::ui::MouseEvent& e) override { OnMouseMotion(float(e.dx()), float(e.dy())); }
};
Listener g_listener;

// A focus change can lose a key's release: nothing counts as held after it.
class FocusListener final : public rex::ui::WindowListener {
 public:
  void OnLostFocus(rex::ui::UISetupEvent&) override {
    std::lock_guard lock(g_mutex);
    g_keys_held.clear();
    g_buttons_held.store(0);
  }
};
FocusListener g_focus;

uint16_t Be16(const uint8_t* p) { return uint16_t(p[0] << 8 | p[1]); }

}  // namespace

void Install(rex::ui::Window* window) {
  static bool done = false;
  if (!window || done) return;
  done = true;
  window->AddInputListener(&g_listener, 1000);
  window->AddListener(&g_focus);
}

void OnMouseMotion(float dx, float dy) {
  if (dx == 0.0f && dy == 0.0f) return;
  bool used;
  {
    std::lock_guard lock(g_mutex);
    used = g_motion.Add(Now(), dx, dy);
  }
  if (used) Use(Device::kKeyboard);
}

void OnPadState(const uint8_t* s) {
  if (!s) return;
  // XINPUT_STATE: +4 wButtons, +6 bLeftTrigger, +7 bRightTrigger, +8 sThumbLX, +10 LY, +12 RX, +14 RY.
  const uint8_t* g = s + 4;
  if (!PadActive(Be16(g), g[2], g[3], int16_t(Be16(g + 4)), int16_t(Be16(g + 6)), int16_t(Be16(g + 8)),
                 int16_t(Be16(g + 10))))
    return;
  {
    std::lock_guard lock(g_mutex);
    if (!g_keys_held.empty()) return;  // the keyboard's own presses
  }
  if (g_buttons_held.load(std::memory_order_relaxed) > 0) return;
  Use(Device::kPad);
}

Device Last() { return g_last.load(std::memory_order_relaxed); }

bool Enabled() { return REXCVAR_GET(kk_input_auto); }

}  // namespace kk::input_auto
