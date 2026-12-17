#pragma once
#include <cstdint>

namespace iz {

enum class WeaponType : uint8_t { AR, SMG, Sniper, Shotgun, Melee, Count };

enum class Attachment : uint8_t { None, ExtendedMag, Scope, Foregrip, Count };

struct WeaponDef {
    const char* name;
    float damage;
    int pellets;
    float rpm;
    int magSize;
    float rangeMeters;
    float baseHitChance;  // at point blank, before distance falloff
    float moveSpeedScale;
    int ammoType;         // -1 for melee
};

struct WeaponSlot {
    WeaponType type = WeaponType::Count;
    int magAmmo = 0;
    bool extended = false;
    bool scope = false;
    bool foregrip = false;

    bool valid() const { return type != WeaponType::Count; }
};

const WeaponDef& weaponDef(WeaponType t);

int magazineCapacity(const WeaponSlot& w);
float effectiveRange(const WeaponSlot& w);
float effectiveHitChance(const WeaponSlot& w);

// Armour reduces incoming damage: vest level 1/2/3 -> 20/30/40 percent.
float armorAppliedDamage(float raw, int vestLevel);

} // namespace iz
