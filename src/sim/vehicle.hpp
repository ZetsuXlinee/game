#pragma once
#include "core/math.hpp"
#include "sim/types.hpp"
#include <vector>

namespace iz {

enum class VehicleType : uint8_t { Car, Motorcycle, Boat, Count };

struct Vehicle {
    uint32_t id = 0;
    VehicleType type = VehicleType::Car;
    Vec2 pos, vel;
    float speed = 0.f;
    float hp = 0.f;
    int seats = 0;
    std::vector<PlayerId> occupants;
    Vec2 target;
    bool hasTarget = false;
};

inline const char* vehicleName(VehicleType t) {
    switch (t) {
    case VehicleType::Car: return "Car";
    case VehicleType::Motorcycle: return "Motorcycle";
    case VehicleType::Boat: return "Boat";
    default: return "Vehicle";
    }
}

} // namespace iz
