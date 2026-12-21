// Classic PC keys (src/classic_keys_logic.h, issue 59): who is played from the player's AI tracks, the steady swap,
// and the two key sets (every button bound in both, no key doing two buttons for one character apart from menus).
#include "classic_keys_logic.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>

using namespace kk::classic_keys;

namespace {

void Check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", what);
    std::exit(1);
  }
}

std::set<std::string> Keys(std::string_view list) {
  std::set<std::string> out;
  size_t start = 0;
  while (start <= list.size()) {
    size_t end = list.find(',', start);
    if (end == std::string_view::npos) end = list.size();
    if (end > start) out.insert(std::string(list.substr(start, end - start)));
    start = end + 1;
  }
  return out;
}

void CheckSet(const KeySet& set, const char* name) {
  std::map<std::string, std::string> owner;
  std::set<std::string> buttons;
  for (const auto& [button, keys] : set) {
    Check(buttons.insert(std::string(button)).second, "a button listed twice");
    Check(!keys.empty(), "every button has a key");
    for (const std::string& key : Keys(keys)) {
      Check(key.find('+') == std::string::npos && key != "Shift" && key != "Control" && key != "Alt",
            "no modifier keys (the SDK matches modifiers exactly, a held one silences the others)");
      const auto [it, fresh] = owner.emplace(key, std::string(button));
      if (!fresh) std::fprintf(stderr, "%s: %s on %s and %s\n", name, key.c_str(), it->second.c_str(), std::string(button).c_str());
      Check(fresh, "no key on two buttons");
    }
  }
  Check(buttons.size() == 24, "all 24 bindings");
}

std::string KeysOf(const KeySet& set, std::string_view button) {
  for (const auto& [b, k] : set)
    if (b == button) return std::string(k);
  return "?";
}

}  // namespace

int main() {
  // Jack: the hero tracks as seen in play (level 201).
  const std::array<uint32_t, 5> jack = {0x826718B8, 0x826C12C8, 0x826CA0E8, 0x826755F0, 0x826B5EA8};
  Check(HeroFromTracks(jack) == Hero::kJack, "Jack from the hero tracks");
  // Kong (level 304): his own functions, none of the hero's.
  const std::array<uint32_t, 5> kong = {0x82549C60, 0x8258B208, 0x825C2120, 0x8256FF80, 0};
  Check(HeroFromTracks(kong) == Hero::kKong, "Kong from his tracks");
  const std::array<uint32_t, 5> none = {0, 0, 0, 0, 0};
  Check(HeroFromTracks(none) == Hero::kUnknown, "no tracks: unknown");
  const std::array<uint32_t, 2> joueur_only = {0, 0x826CA0E8};
  Check(HeroFromTracks(joueur_only) == Hero::kJack, "one hero track is enough");

  // The swap waits for a steady reading and ignores unknown reads.
  Steady s;
  for (int i = 0; i < kSteadyReads - 1; ++i) Check(s.Update(Hero::kJack) == Hero::kUnknown, "not yet");
  Check(s.Update(Hero::kJack) == Hero::kJack, "Jack after the steady reads");
  for (int i = 0; i < 10; ++i) s.Update(Hero::kKong);
  Check(s.Update(Hero::kJack) == Hero::kJack, "a short Kong reading does not swap");
  for (int i = 0; i < kSteadyReads - 1; ++i) Check(s.Update(Hero::kKong) == Hero::kJack, "still Jack");
  Check(s.Update(Hero::kUnknown) == Hero::kJack, "unknown keeps the keys");
  Check(s.Update(Hero::kKong) == Hero::kKong, "Kong once steady (unknown reads do not reset the count)");

  CheckSet(kJack, "Jack");
  CheckSet(kKong, "Kong");
  // The original PC keys.
  Check(KeysOf(kJack, "keybind_right_trigger") == "LMB", "Jack fires with the left mouse button");
  Check(KeysOf(kJack, "keybind_left_trigger") == "Space", "Jack raises his gun with Space");
  Check(KeysOf(kJack, "keybind_rstick_press") == "RMB", "Jack aims precisely with the right mouse button");
  Check(Keys(KeysOf(kJack, "keybind_a")).count("E"), "Jack asks for help with E");
  Check(Keys(KeysOf(kJack, "keybind_b")).count("I"), "Jack checks his magazines with I");
  Check(KeysOf(kJack, "keybind_right_shoulder") == "R", "Jack reloads with R");
  Check(KeysOf(kJack, "keybind_lstick_press") == "C", "Jack crouches with C");
  Check(Keys(KeysOf(kKong, "keybind_a")).count("LMB"), "Kong hits with the left mouse button");
  Check(Keys(KeysOf(kKong, "keybind_b")).count("Space"), "Kong jumps with Space");
  Check(KeysOf(kKong, "keybind_x") == "RMB", "Kong grabs with the right mouse button");
  Check(KeysOf(kKong, "keybind_y") == "Delete", "Kong's fury on Delete");
  // Menus work the same with either set.
  for (const KeySet* set : {&kJack, &kKong}) {
    Check(Keys(KeysOf(*set, "keybind_a")).count("Return"), "Return selects");
    Check(Keys(KeysOf(*set, "keybind_b")).count("Backspace"), "Backspace goes back");
    Check(Keys(KeysOf(*set, "keybind_start")).count("Escape"), "Escape pauses");
  }
  Check(&KeysFor(Hero::kKong) == &kKong && &KeysFor(Hero::kJack) == &kJack && &KeysFor(Hero::kUnknown) == &kJack,
        "the set for each character");
  std::puts("classic keys: ok");
  return 0;
}
