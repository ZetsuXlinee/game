#include "sim/loot.hpp"

namespace iz {

LootItem makeLootItem(Rng& rng, Vec2 pos) {
    LootItem l;
    l.pos = pos;
    const float r = rng.uniform01();
    if (r < 0.35f) {
        l.type = LootType::Weapon;
        l.weapon = (WeaponType)rng.rangeInt(0, 4);
    } else if (r < 0.65f) {
        l.type = LootType::Ammo;
        l.ammoType = rng.rangeInt(0, 3);
        l.amount = rng.rangeInt(20, 60);
    } else if (r < 0.73f) {
        l.type = LootType::Vest;
        l.amount = rng.rangeInt(1, 3);
    } else if (r < 0.79f) {
        l.type = LootType::Helmet;
        l.amount = rng.rangeInt(1, 3);
    } else if (r < 0.89f) {
        l.type = LootType::Medkit;
        l.amount = 1;
    } else {
        l.type = LootType::Attachment;
        l.attachment = (Attachment)rng.rangeInt(1, 3);
    }
    return l;
}

} // namespace iz
