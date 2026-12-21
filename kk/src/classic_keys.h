// Classic PC keys (issue 59): the keyboard bindings change between Jack's and Kong's original PC keys while playing.
#pragma once

#include <cstdint>

namespace kk::classic_keys {

// Each read of player one's pad (input_remap.cpp, before the read): applies, swaps or takes away the classic keys.
// Not `playing` (the menu scene behind the launcher): the player's own keys, as the launcher shows them.
void OnPadRead(const uint8_t* base, bool playing);

}  // namespace kk::classic_keys
