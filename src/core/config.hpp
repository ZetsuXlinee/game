#pragma once
#include <cstdint>

namespace iz {

inline constexpr const char* kGameTitle = "ZERO ISLE";
inline constexpr const char* kDeveloper = "KizzuRyuichi";
inline constexpr const char* kVersion = "0.1.0";

struct MatchConfig {
    int playerCount = 50;
    int teamSize = 1;              // 1 Solo, 2 Duo, 3 Trio, 4 Squad
    uint64_t seed = 0x5EED1234ULL;
    int tickRate = 30;             // fixed simulation rate
    float mapHalfExtent = 2000.f;  // metres, map is [-H, H]^2
    int poiCount = 24;
    int lootCells = 30;            // loot grid is lootCells x lootCells
    float lootDensity = 0.35f;
    int initialVehicles = 40;
    int maxMedkits = 5;
};

inline const char* modeName(int teamSize) {
    switch (teamSize) {
    case 1: return "Solo";
    case 2: return "Duo";
    case 3: return "Trio";
    case 4: return "Squad";
    default: return "Custom";
    }
}

} // namespace iz
