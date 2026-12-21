// Classic PC keys: the keyboard bindings follow the character being played (classic_keys_logic.h).
#include "classic_keys.h"

#include <array>
#include <string>

#include <rex/cvar.h>
#include <rex/logging.h>

#include "classic_keys_logic.h"
#include "hfr.h"
#include "settings.h"

namespace kk::classic_keys {
namespace {

constexpr uint32_t kPlayerActor = 0x82CCBF7C;  // the actor the player controls
constexpr int kTracks = 5;

bool Ok(uint32_t a) { return a >= 0x40000000 && a < 0xA0000000 && (a & 3) == 0; }
uint32_t W(const uint8_t* base, uint32_t a) { return Ok(a) ? hfr::Load32(base, a) : 0; }

// The code of each of the player's AI tracks (object +0x18 -> +4 is the AI instance; track functions at instance
// +0x18 + 4 * track, their native code at function +0x14), as dev_bug_trace.cpp reads them.
Hero ReadHero(const uint8_t* base) {
  const uint32_t actor = W(base, kPlayerActor);
  if (!actor) return Hero::kUnknown;
  const uint32_t ai = W(base, W(base, actor + 0x18) + 4);
  if (!ai) return Hero::kUnknown;
  std::array<uint32_t, kTracks> codes{};
  for (int t = 0; t < kTracks; ++t)
    if (const uint32_t fn = W(base, ai + 0x18 + 4 * t)) codes[t] = W(base, fn + 0x14);
  return HeroFromTracks(codes);
}

Steady g_steady;
Hero g_applied = Hero::kUnknown;  // the set laid over the player's bindings, unknown for none

void Apply(Hero hero) {
  if (hero == g_applied) return;
  if (hero == Hero::kUnknown) {
    for (const auto& [name, keys] : kJack) RestoreModSetting(std::string(name));
    REXLOG_INFO("KK: classic PC keys off, the player's own keys are back");
  } else {
    for (const auto& [name, keys] : KeysFor(hero)) SetModSetting(std::string(name), std::string(keys));
    REXLOG_INFO("KK: classic PC keys for {}", hero == Hero::kKong ? "Kong" : "Jack");
  }
  g_applied = hero;
}

}  // namespace

void OnPadRead(const uint8_t* base, bool playing) {
  if (!playing || !REXCVAR_GET(kk_classic_keys) || rex::cvar::GetFlagByName("mnk_mode") != "true") {
    g_steady = {};
    Apply(Hero::kUnknown);
    return;
  }
  Hero hero = g_steady.Update(ReadHero(base));
  // Until the character is known (the first half second of play), Jack's keys: most of the game is Jack's.
  if (hero == Hero::kUnknown) hero = Hero::kJack;
  Apply(hero);
}

}  // namespace kk::classic_keys
