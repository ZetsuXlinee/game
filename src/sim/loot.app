#pragma once
#include "core/math.hpp"
#include "core/rng.hpp"
#include "sim/weapons.hpp"

namespace iz {

enum class LootType : uint8_t { Weapon, Ammo, Helmet, Vest, Medkit, Attachment, Count };

struct LootItem {
    LootType type = LootType::Weapon;
    WeaponType weapon = WeaponType::AR;
    Attachment attachment = Attachment::None;
    int ammoType = 0;
    int amount = 0;     // ammo rounds, or armour level for helmet/vest
    Vec2 pos;
    bool taken = false;
};

LootItem makeLootItem(Rng& rng, Vec2 pos);

} // namespace iz
