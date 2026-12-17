#pragma once
#include "core/math.hpp"
#include "sim/types.hpp"
#include <cstdint>
#include <vector>

namespace iz {

struct PlayerSnapshot {
    uint32_t id = 0;
    uint32_t team = 0;
    Vec2 pos;
    float hp = 0.f;
    uint8_t alive = 0;
};

struct Snapshot {
    uint32_t tick = 0;
    Vec2 zoneCenter;
    float zoneRadius = 0.f;
    std::vector<PlayerSnapshot> players;
};

std::vector<uint8_t> encodeSnapshot(const Snapshot& s);
bool decodeSnapshot(const std::vector<uint8_t>& bytes, Snapshot& out);

} // namespace iz
