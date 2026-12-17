#pragma once
#include <cstdint>

namespace iz {

using PlayerId = uint32_t;
using TeamId = uint32_t;

inline constexpr int kMaxPlayers = 50;
inline constexpr int kAmmoTypes = 4; // 0 light, 1 heavy, 2 sniper, 3 shells

} // namespace iz
