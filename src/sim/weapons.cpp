#include "sim/weapons.hpp"
#include <array>

namespace iz {

namespace {
const std::array<WeaponDef, (size_t)WeaponType::Count> kDefs = { {
    // name       dmg  pel  rpm    mag range  hit    move   ammo
    { "AR-15",    24.f, 1, 600.f, 30, 300.f, 0.55f, 0.95f,  0 },
    { "SMG-9",    18.f, 1, 900.f, 35, 150.f, 0.50f, 0.98f,  0 },
    { "SNPR-7",   95.f, 1,  45.f,  5, 800.f, 0.75f, 0.85f,  2 },
    { "SG-12",    12.f, 8,  70.f,  5,  40.f, 0.90f, 0.90f,  3 },
    { "Kukri",    35.f, 1, 120.f,  1,   2.5f, 1.00f, 1.00f, -1 },
} };
} // namespace

const WeaponDef& weaponDef(WeaponType t) {
    size_t i = (size_t)t;
    if (i >= kDefs.size()) i = 0;
    return kDefs[i];
}

int magazineCapacity(const WeaponSlot& w) {
    if (!w.valid()) return 0;
    const WeaponDef& d = weaponDef(w.type);
    if (d.ammoType < 0) return 1;
    return d.magSize + (w.extended ? 10 : 0);
}

float effectiveRange(const WeaponSlot& w) {
    if (!w.valid()) return 0.f;
    const WeaponDef& d = weaponDef(w.type);
    return d.rangeMeters * (w.scope ? 1.25f : 1.f);
}

float effectiveHitChance(const WeaponSlot& w) {
    if (!w.valid()) return 0.f;
    const WeaponDef& d = weaponDef(w.type);
    return d.baseHitChance * (w.foregrip ? 1.15f : 1.f);
}

float armorAppliedDamage(float raw, int vestLevel) {
    static const float kReduction[4] = { 0.f, 0.20f, 0.30f, 0.40f };
    int v = vestLevel < 0 ? 0 : (vestLevel > 3 ? 3 : vestLevel);
    return raw * (1.f - kReduction[v]);
}

} // namespace iz
