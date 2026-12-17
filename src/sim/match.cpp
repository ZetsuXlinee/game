#include "sim/match.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace iz {

Match::Match(const MatchConfig& c) : cfg(c), rng(c.seed) {}

void Match::init() {
    rng.reseed(cfg.seed);
    players.clear();
    vehicles.clear();
    loot.clear();
    events.clear();
    pois.clear();
    tickCount = 0;
    time = 0.f;
    winnerTeam = -1;
    finished_ = false;

    zone.init(cfg, rng);

    pois.resize((size_t)cfg.poiCount);
    for (int i = 0; i < cfg.poiCount; ++i) {
        const float ang = rng.range(0.f, 6.2831853f);
        const float r = std::sqrt(rng.uniform01()) * cfg.mapHalfExtent * 0.85f;
        pois[(size_t)i] = { std::cos(ang) * r, std::sin(ang) * r };
    }

    spawnLoot();
    spawnVehicles();
    spawnPlayers();
}

void Match::spawnLoot() {
    const int cells = cfg.lootCells;
    const float half = cfg.mapHalfExtent;
    const float cellSize = (2.f * half) / (float)cells;

    for (int gx = 0; gx < cells; ++gx) {
        for (int gy = 0; gy < cells; ++gy) {
            if (rng.uniform01() >= cfg.lootDensity) continue;
            const int count = 1 + rng.rangeInt(0, 1);
            for (int k = 0; k < count; ++k) {
                Vec2 pos{ -half + ((float)gx + rng.uniform01()) * cellSize,
                          -half + ((float)gy + rng.uniform01()) * cellSize };
                if (!pois.empty() && rng.uniform01() < 0.5f) {
                    const Vec2& poi = pois[(size_t)rng.rangeInt(0, (int)pois.size() - 1)];
                    pos = { poi.x + rng.range(-60.f, 60.f), poi.y + rng.range(-60.f, 60.f) };
                }
                pos.x = std::clamp(pos.x, -half, half);
                pos.y = std::clamp(pos.y, -half, half);
                loot.push_back(makeLootItem(rng, pos));
            }
        }
    }
}

void Match::spawnVehicles() {
    const float half = cfg.mapHalfExtent * 0.9f;
    for (int i = 0; i < cfg.initialVehicles; ++i) {
        Vehicle v;
        v.id = (uint32_t)i;
        v.type = (VehicleType)rng.rangeInt(0, 2);
        switch (v.type) {
        case VehicleType::Car:        v.speed = 24.f; v.hp = 800.f; v.seats = 4; break;
        case VehicleType::Motorcycle: v.speed = 32.f; v.hp = 250.f; v.seats = 2; break;
        default:                      v.speed = 18.f; v.hp = 600.f; v.seats = 4; break;
        }
        v.pos = { rng.range(-half, half), rng.range(-half, half) };
        vehicles.push_back(v);
    }
}

void Match::spawnPlayers() {
    const float half = cfg.mapHalfExtent;
    for (int i = 0; i < cfg.playerCount; ++i) {
        Player p;
        p.id = (PlayerId)i;
        p.team = (TeamId)(i / cfg.teamSize);
        if (i == 0) {
            p.name = "KizzuRyuichi";
        } else {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "Pilot_%03d", i);
            p.name = buf;
        }
        const Vec2 base = pois.empty() ? Vec2{ 0.f, 0.f } : pois[(size_t)(p.team % (TeamId)pois.size())];
        p.pos = { std::clamp(base.x + rng.range(-45.f, 45.f), -half, half),
                  std::clamp(base.y + rng.range(-45.f, 45.f), -half, half) };
        p.anchor = { rng.range(-250.f, 250.f), rng.range(-250.f, 250.f) };
        p.hp = 100.f;
        players.push_back(std::move(p));
    }
}

void Match::tick() {
    if (finished_) return;
    const float dt = 1.f / (float)cfg.tickRate;
    tickCount++;
    time += dt;

    zone.update(dt, rng);

    for (auto& p : players) {
        if (p.state != PlayerState::Alive) continue;
        updatePlayer(p, dt);
        if (finished_) return;
    }

    updateVehicles(dt);
    applyZoneDamage(dt);
    checkEnd();
}

void Match::updatePlayer(Player& p, float dt) {
    if (p.fireCooldown > 0.f) p.fireCooldown -= dt;

    if (p.reloadTimer > 0.f) {
        p.reloadTimer -= dt;
        if (p.reloadTimer <= 0.f) {
            p.reloadTimer = 0.f;
            if (p.activeSlot >= 0) {
                WeaponSlot& w = p.slots[p.activeSlot];
                const WeaponDef& def = weaponDef(w.type);
                if (def.ammoType >= 0) {
                    const int cap = magazineCapacity(w);
                    const int need = cap - w.magAmmo;
                    const int take = std::min(need, p.ammo[def.ammoType]);
                    w.magAmmo += take;
                    p.ammo[def.ammoType] -= take;
                }
            }
        }
    }

    updateBot(p, dt);

    if (p.vehicleId < 0 && p.hasMoveTarget) {
        float speed = 7.f;
        if (p.activeSlot >= 0) speed *= weaponDef(p.slots[p.activeSlot].type).moveSpeedScale;
        const Vec2 d = p.moveTarget - p.pos;
        const float len = length(d);
        if (len < 2.f) {
            p.hasMoveTarget = false;
        } else {
            const Vec2 dir = d * (1.f / len);
            p.pos = p.pos + dir * (speed * dt);
            p.pos.x = std::clamp(p.pos.x, -cfg.mapHalfExtent, cfg.mapHalfExtent);
            p.pos.y = std::clamp(p.pos.y, -cfg.mapHalfExtent, cfg.mapHalfExtent);
        }
    }
}

void Match::updateVehicles(float dt) {
    for (auto& v : vehicles) {
        if (v.occupants.empty()) {
            v.vel = { 0.f, 0.f };
            continue;
        }
        const Vec2 goal = zone.center();
        const float d = distance(v.pos, goal);
        if (d > 20.f) {
            const Vec2 dir = normalized(goal - v.pos);
            v.vel = dir * v.speed;
            v.pos = v.pos + v.vel * dt;
            v.pos.x = std::clamp(v.pos.x, -cfg.mapHalfExtent, cfg.mapHalfExtent);
            v.pos.y = std::clamp(v.pos.y, -cfg.mapHalfExtent, cfg.mapHalfExtent);
        } else {
            v.vel = { 0.f, 0.f };
        }
        for (PlayerId id : v.occupants) {
            if (Player* o = playerById(id)) {
                o->pos = v.pos;
                o->vel = v.vel;
            }
        }
    }
}

void Match::applyZoneDamage(float dt) {
    const float dps = zone.dps();
    for (auto& p : players) {
        if (p.state != PlayerState::Alive) continue;
        if (zone.contains(p.pos)) continue;
        const float dmg = dps * dt;
        p.hp -= dmg;
        p.damageTaken += dmg;
        if (p.hp <= 0.f) {
            killPlayer(p, nullptr);
            if (finished_) return;
        }
    }
}

void Match::killPlayer(Player& p, Player* killer) {
    if (p.state != PlayerState::Alive) return;
    p.state = PlayerState::Dead;
    p.hp = 0.f;
    if (p.vehicleId >= 0) exitVehicle(p);

    if (killer && killer != &p) {
        killer->kills++;
        events.push_back({ tickCount, killer->name + " eliminated " + p.name });
    } else {
        events.push_back({ tickCount, p.name + " was consumed by the storm" });
    }
    checkEnd();
}

void Match::checkEnd() {
    if (finished_) return;

    std::vector<TeamId> teams;
    int alive = 0;
    for (const auto& p : players) {
        if (p.state != PlayerState::Alive) continue;
        alive++;
        if (std::find(teams.begin(), teams.end(), p.team) == teams.end()) teams.push_back(p.team);
    }

    if (teams.size() <= 1 && tickCount > 0) {
        finished_ = true;
        winnerTeam = teams.empty() ? -1 : (int)teams[0];
        if (winnerTeam >= 0) {
            events.push_back({ tickCount, std::string("TEAM ") + std::to_string(winnerTeam) + " WINS (Booyah)" });
        } else {
            events.push_back({ tickCount, "NO SURVIVORS" });
        }
    }
    (void)alive;
}

int Match::alivePlayers() const {
    int n = 0;
    for (const auto& p : players) if (p.state == PlayerState::Alive) n++;
    return n;
}

int Match::aliveTeams() const {
    std::vector<TeamId> teams;
    for (const auto& p : players) {
        if (p.state != PlayerState::Alive) continue;
        if (std::find(teams.begin(), teams.end(), p.team) == teams.end()) teams.push_back(p.team);
    }
    return (int)teams.size();
}

Player* Match::playerById(PlayerId id) {
    for (auto& p : players) if (p.id == id) return &p;
    return nullptr;
}

const Player* Match::playerById(PlayerId id) const {
    for (const auto& p : players) if (p.id == id) return &p;
    return nullptr;
}

Vehicle* Match::vehicleById(uint32_t id) {
    for (auto& v : vehicles) if (v.id == id) return &v;
    return nullptr;
}

} // namespace iz
