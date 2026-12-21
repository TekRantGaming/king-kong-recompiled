// Classic PC keys (issue 59, owner 21 Dec 2026: the keys change with the character, Jack or Kong).
//
// The original PC game had its own keys for Jack and for Kong (Space raises Jack's gun but makes Kong jump, the left
// mouse button fires for Jack and hits for Kong). With kk_classic_keys on, the keyboard bindings follow the character
// being played: classic_keys.cpp watches the player and lays the set below over the player's own bindings, as a
// value that is never saved (settings.cpp SetModSetting), so turning it off brings the player's own keys back.
//
// Who is played: the player actor (0x82CCBF7C) runs the hero script as Jack (its tracks are the H_TRACK_ functions,
// dev_bug_trace_names.inc; H_TRACK_joueur in play). As Kong the tracks are Kong's own functions, none of them H_.
//
// Not carried over from the PC game: Shift to walk (the console's stick has no walk button, and a held Shift would
// silence the other keys: the SDK matches modifiers exactly) and the mouse wheel for Kong's fury (the SDK has no
// wheel binding; Delete, its other key on PC, does it).
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>

namespace kk::classic_keys {

enum class Hero { kUnknown, kJack, kKong };

// The hero script's track functions (native code addresses, dev_bug_trace_names.inc).
inline constexpr std::array<uint32_t, 8> kJackTracks = {
    0x826678A0,  // H_TRACK_testanim
    0x826718B8,  // H_TRACK_tagoff
    0x826755F0,  // H_TRACK_tagon
    0x8268D8E8,  // H_TRACK_init
    0x8269DF88,  // H_TRACK_test_IK
    0x826B5EA8,  // H_TRACK_Post
    0x826C12C8,  // H_TRACK_Reflex
    0x826CA0E8,  // H_TRACK_joueur
};

// From the code of the player's AI tracks (0 for an empty track): Jack when one is a hero track, Kong when there are
// tracks and none is, unknown with no tracks (loading, no player).
inline Hero HeroFromTracks(std::span<const uint32_t> codes) {
  bool any = false;
  for (const uint32_t c : codes) {
    if (!c) continue;
    any = true;
    for (const uint32_t j : kJackTracks)
      if (c == j) return Hero::kJack;
  }
  return any ? Hero::kKong : Hero::kUnknown;
}

// A change of character counts only once it has been seen for this many pad reads in a row (about half a second),
// so a moment of a cutscene does not swap the keys.
inline constexpr int kSteadyReads = 30;

struct Steady {
  Hero shown = Hero::kUnknown;
  Hero seen = Hero::kUnknown;
  int count = 0;
  // The character whose keys apply after this read: unknown reads keep the last one.
  Hero Update(Hero now) {
    if (now == Hero::kUnknown) return shown;
    if (now != seen) {
      seen = now;
      count = 0;
    }
    if (now != shown && ++count >= kSteadyReads) shown = now;
    return shown;
  }
};

using KeySet = std::array<std::pair<std::string_view, std::string_view>, 24>;

// The original PC keys (Jack: WASD, E ask for help and use, left mouse fire, Space raise the gun, R reload, right mouse
// precise aim, I magazines, C crouch). Menu keys stay as in the modern set (Return, Backspace, Escape, the arrows).
// The camera keys move to the numeric keypad, since I is the magazines key.
inline constexpr KeySet kJack = {{
    {"keybind_a", "E,Return"},                 // call the companion (ask for help)
    {"keybind_b", "I,Backspace"},              // check the reserve bullets (magazines)
    {"keybind_x", "Q"},                        // (Kong only)
    {"keybind_y", "G"},                        // drop the spear
    {"keybind_left_trigger", "Space"},         // raise the gun
    {"keybind_right_trigger", "LMB"},          // shoot, take, use, repel
    {"keybind_left_shoulder", "1"},            // (unused)
    {"keybind_right_shoulder", "R"},           // reload
    {"keybind_lstick_press", "C"},             // crouch
    {"keybind_rstick_press", "RMB"},           // precise aim (zoom)
    {"keybind_start", "Escape,P"},
    {"keybind_back", "Tab"},
    {"keybind_lstick_up", "W"},
    {"keybind_lstick_down", "S"},
    {"keybind_lstick_left", "A"},
    {"keybind_lstick_right", "D"},
    {"keybind_rstick_up", "Numpad8"},
    {"keybind_rstick_down", "Numpad2"},
    {"keybind_rstick_left", "Numpad4"},
    {"keybind_rstick_right", "Numpad6"},
    {"keybind_dpad_up", "Up"},
    {"keybind_dpad_down", "Down"},
    {"keybind_dpad_left", "Left"},
    {"keybind_dpad_right", "Right"},
}};

// Kong: WASD, Space jump, left mouse hit, right mouse grab, Delete fury. The triggers, the shoulders and the stick
// presses are Jack's only; they get keys away from the mouse buttons and Space (which Kong uses), so every button
// can still be pressed.
inline constexpr KeySet kKong = {{
    {"keybind_a", "LMB,Return"},               // hit
    {"keybind_b", "Space,Backspace"},          // jump, dodge, climb
    {"keybind_x", "RMB"},                      // grab, throw, take Ann
    {"keybind_y", "Delete"},                   // push back, bite, fury
    {"keybind_left_trigger", "F"},
    {"keybind_right_trigger", "E"},
    {"keybind_left_shoulder", "1"},
    {"keybind_right_shoulder", "R"},
    {"keybind_lstick_press", "C"},
    {"keybind_rstick_press", "Z"},
    {"keybind_start", "Escape,P"},
    {"keybind_back", "Tab"},
    {"keybind_lstick_up", "W"},
    {"keybind_lstick_down", "S"},
    {"keybind_lstick_left", "A"},
    {"keybind_lstick_right", "D"},
    {"keybind_rstick_up", "Numpad8"},
    {"keybind_rstick_down", "Numpad2"},
    {"keybind_rstick_left", "Numpad4"},
    {"keybind_rstick_right", "Numpad6"},
    {"keybind_dpad_up", "Up"},
    {"keybind_dpad_down", "Down"},
    {"keybind_dpad_left", "Left"},
    {"keybind_dpad_right", "Right"},
}};

inline const KeySet& KeysFor(Hero hero) { return hero == Hero::kKong ? kKong : kJack; }

}  // namespace kk::classic_keys
