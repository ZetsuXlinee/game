#pragma once
#include "core/math.hpp"
#include "sim/types.hpp"
#include "sim/weapons.hpp"
#include <string>

namespace iz {

enum class PlayerState : uint8_t { Alive, Dead };

struct Player {
    PlayerId id = 0;
    TeamId team = 0;
    std::string name;

    Vec2 pos, vel;
    float aimAngle = 0.f;

    float hp = 100.f;
    int vest = 0;    // 0..3, reduces damage
    int helmet = 0;  // stored; headshot model not implemented yet
    int medkits = 0;

    WeaponSlot slots[2];
    int activeSlot = -1;
    int ammo[kAmmoTypes] = { 0, 0, 0, 0 };

    float fireCooldown = 0.f;
    float reloadTimer = 0.f;
    float healTimer = 0.f;

    int targetId = -1;
    float thinkTimer = 0.f;
    Vec2 moveTarget;
    Vec2 anchor; // personal offset around the zone centre, keeps bots spread out
    bool hasMoveTarget = false;

    int vehicleId = -1;

    PlayerState state = PlayerState::Alive;

    float damageDealt = 0.f;
    float damageTaken = 0.f;
    int kills = 0;
};

} // namespace iz
