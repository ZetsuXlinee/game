#pragma once
#include "core/config.hpp"
#include "core/rng.hpp"
#include "sim/loot.hpp"
#include "sim/player.hpp"
#include "sim/vehicle.hpp"
#include "sim/zone.hpp"
#include <string>
#include <vector>

namespace iz {

struct MatchEvent {
    uint32_t tick = 0;
    std::string text;
};

class Match {
public:
    explicit Match(const MatchConfig& cfg);

    void init();
    void tick();

    bool finished() const { return finished_; }
    int alivePlayers() const;
    int aliveTeams() const;

    Player* playerById(PlayerId id);
    const Player* playerById(PlayerId id) const;
    Vehicle* vehicleById(uint32_t id);

    MatchConfig cfg;
    Rng rng;
    Zone zone;
    std::vector<Player> players;
    std::vector<Vehicle> vehicles;
    std::vector<LootItem> loot;
    std::vector<Vec2> pois;
    std::vector<MatchEvent> events;

    uint32_t tickCount = 0;
    float time = 0.f;
    int winnerTeam = -1;

private:
    void spawnLoot();
    void spawnVehicles();
    void spawnPlayers();

    void updatePlayer(Player& p, float dt);
    void updateBot(Player& p, float dt);   // defined in ai.cpp
    void updateVehicles(float dt);
    void applyZoneDamage(float dt);

    void tryPickup(Player& p);
    void fireAt(Player& p, Player& target);
    int findTarget(const Player& p) const;
    void enterVehicle(Player& p, Vehicle& v);
    void exitVehicle(Player& p);
    void killPlayer(Player& p, Player* killer);
    void checkEnd();

    bool finished_ = false;
};

} // namespace iz
