#include "sim/match.hpp"
#include <algorithm>
#include <cmath>

namespace iz {

int Match::findTarget(const Player& p) const {
    if (p.activeSlot < 0) return -1;
    const WeaponSlot& w = p.slots[p.activeSlot];
    if (!w.valid()) return -1;

    const float maxRange = std::min(effectiveRange(w), 300.f);
    int best = -1;
    float bestD = 1e9f;
    for (const auto& o : players) {
        if (o.state != PlayerState::Alive || o.team == p.team || o.id == p.id) continue;
        const float d = distance(p.pos, o.pos);
        if (d <= maxRange && d < bestD) {
            bestD = d;
            best = (int)o.id;
        }
    }
    return best;
}

void Match::enterVehicle(Player& p, Vehicle& v) {
    if (p.vehicleId >= 0) return;
    if ((int)v.occupants.size() >= v.seats) return;
    v.occupants.push_back(p.id);
    p.vehicleId = (int)v.id;
    p.pos = v.pos;
    p.hasMoveTarget = false;
}

void Match::exitVehicle(Player& p) {
    if (p.vehicleId < 0) return;
    if (Vehicle* v = vehicleById((uint32_t)p.vehicleId)) {
        v->occupants.erase(std::remove(v->occupants.begin(), v->occupants.end(), p.id), v->occupants.end());
        p.pos = v->pos;
    }
    p.vehicleId = -1;
}

void Match::tryPickup(Player& p) {
    for (auto& l : loot) {
        if (l.taken) continue;
        if (distance(p.pos, l.pos) > 4.f) continue;

        switch (l.type) {
        case LootType::Weapon:
            if (!p.slots[0].valid()) {
                p.slots[0].type = l.weapon;
                p.slots[0].magAmmo = 0;
                p.activeSlot = 0;
                l.taken = true;
            } else if (!p.slots[1].valid()) {
                p.slots[1].type = l.weapon;
                p.slots[1].magAmmo = 0;
                if (p.activeSlot < 0) p.activeSlot = 1;
                l.taken = true;
            }
            break;
        case LootType::Ammo:
            p.ammo[std::clamp(l.ammoType, 0, kAmmoTypes - 1)] += l.amount;
            l.taken = true;
            break;
        case LootType::Medkit:
            if (p.medkits < cfg.maxMedkits) { p.medkits++; l.taken = true; }
            break;
        case LootType::Vest:
            if (l.amount > p.vest) { p.vest = l.amount; l.taken = true; }
            break;
        case LootType::Helmet:
            if (l.amount > p.helmet) { p.helmet = l.amount; l.taken = true; }
            break;
        case LootType::Attachment:
            if (p.activeSlot >= 0 && p.slots[p.activeSlot].valid()) {
                WeaponSlot& w = p.slots[p.activeSlot];
                if (l.attachment == Attachment::ExtendedMag) w.extended = true;
                else if (l.attachment == Attachment::Scope) w.scope = true;
                else if (l.attachment == Attachment::Foregrip) w.foregrip = true;
                l.taken = true;
            }
            break;
        default:
            break;
        }
    }
}

void Match::fireAt(Player& p, Player& target) {
    WeaponSlot& w = p.slots[p.activeSlot];
    const WeaponDef& def = weaponDef(w.type);
    if (def.ammoType >= 0 && w.magAmmo > 0) w.magAmmo--;
    p.fireCooldown = 60.f / def.rpm;

    const float d = distance(p.pos, target.pos);
    const float range = effectiveRange(w);
    const float chance = effectiveHitChance(w) * std::clamp(1.f - 0.6f * (d / range), 0.05f, 1.f);

    float raw = 0.f;
    if (def.pellets > 1) {
        for (int i = 0; i < def.pellets; ++i) {
            if (rng.uniform01() < chance) raw += def.damage;
        }
    } else if (rng.uniform01() < chance) {
        raw = def.damage;
    }
    if (raw <= 0.f) return;

    const float finalDmg = armorAppliedDamage(raw, target.vest);
    target.hp -= finalDmg;
    target.damageTaken += finalDmg;
    p.damageDealt += finalDmg;

    if (target.hp <= 0.f) killPlayer(target, &p);
}

void Match::updateBot(Player& p, float dt) {
    p.thinkTimer -= dt;

    if (p.thinkTimer <= 0.f) {
        p.thinkTimer = 0.2f;

        // keep the active slot sane
        if (p.activeSlot < 0 || !p.slots[p.activeSlot].valid()) {
            if (p.slots[0].valid()) p.activeSlot = 0;
            else if (p.slots[1].valid()) p.activeSlot = 1;
            else p.activeSlot = -1;
        }

        // swap to the other weapon when the active one is dry and has no reserve
        if (p.activeSlot >= 0) {
            WeaponSlot& w = p.slots[p.activeSlot];
            const WeaponDef& def = weaponDef(w.type);
            const int other = 1 - p.activeSlot;
            if (w.magAmmo == 0 && p.reloadTimer <= 0.f && def.ammoType >= 0 &&
                p.ammo[def.ammoType] <= 0 && p.slots[other].valid()) {
                const WeaponDef& od = weaponDef(p.slots[other].type);
                if (p.slots[other].magAmmo > 0 || (od.ammoType >= 0 && p.ammo[od.ammoType] > 0)) {
                    p.activeSlot = other;
                }
            }
        }

        tryPickup(p);

        const int target = findTarget(p);
        p.targetId = target;

        // vehicle decisions
        if (p.vehicleId < 0) {
            if (distance(p.pos, zone.center()) > 600.f) {
                Vehicle* best = nullptr;
                float bd = 40.f;
                for (auto& v : vehicles) {
                    if ((int)v.occupants.size() >= v.seats) continue;
                    const float d = distance(p.pos, v.pos);
                    if (d < bd) { bd = d; best = &v; }
                }
                if (best) enterVehicle(p, *best);
            }
        } else {
            Vehicle* v = vehicleById((uint32_t)p.vehicleId);
            if (!v || distance(v->pos, zone.center()) < 150.f) exitVehicle(p);
        }

        // movement goal: zone safety first, combat second
        if (p.vehicleId < 0) {
            if (!zone.contains(p.pos)) {
                p.moveTarget = zone.center();
                p.hasMoveTarget = true;
            } else if (target >= 0) {
                p.hasMoveTarget = false;
                if (const Player* t = playerById((PlayerId)target)) {
                    p.aimAngle = std::atan2(t->pos.y - p.pos.y, t->pos.x - p.pos.x);
                }
            } else {
                p.moveTarget = { zone.center().x + p.anchor.x, zone.center().y + p.anchor.y };
                p.hasMoveTarget = true;
            }
        }

        // start reload when the magazine is empty and reserve ammo exists
        if (p.activeSlot >= 0 && p.reloadTimer <= 0.f) {
            WeaponSlot& w = p.slots[p.activeSlot];
            const WeaponDef& def = weaponDef(w.type);
            if (def.ammoType >= 0 && w.magAmmo <= 0 && p.ammo[def.ammoType] > 0) {
                p.reloadTimer = (w.type == WeaponType::Sniper) ? 2.5f : 2.0f;
            }
        }
    }

    // healing
    if (p.healTimer > 0.f) {
        p.healTimer -= dt;
        if (p.healTimer <= 0.f) {
            p.hp = std::min(100.f, p.hp + 50.f);
            p.medkits = std::max(0, p.medkits - 1);
            p.healTimer = 0.f;
        }
    } else if (p.hp < 45.f && p.medkits > 0 && p.targetId < 0 && p.reloadTimer <= 0.f) {
        p.healTimer = 3.f;
    }

    // shooting
    if (p.targetId >= 0 && p.activeSlot >= 0 && p.fireCooldown <= 0.f && p.reloadTimer <= 0.f) {
        Player* t = playerById((PlayerId)p.targetId);
        if (t && t->state == PlayerState::Alive) {
            WeaponSlot& w = p.slots[p.activeSlot];
            const WeaponDef& def = weaponDef(w.type);
            const float d = distance(p.pos, t->pos);
            if (d <= effectiveRange(w) && (def.ammoType < 0 || w.magAmmo > 0)) {
                fireAt(p, *t);
            } else {
                p.moveTarget = t->pos;
                p.hasMoveTarget = true;
            }
        } else {
            p.targetId = -1;
        }
    }
}

} // namespace iz
