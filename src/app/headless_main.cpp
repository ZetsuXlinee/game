#include "core/config.hpp"
#include "sim/match.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

int main(int argc, char** argv) {
    iz::MatchConfig cfg;
    bool quiet = false;

    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) {
            cfg.seed = std::strtoull(argv[++i], nullptr, 10);
        } else if (!std::strcmp(argv[i], "--team-size") && i + 1 < argc) {
            cfg.teamSize = std::atoi(argv[++i]);
        } else if (!std::strcmp(argv[i], "--players") && i + 1 < argc) {
            cfg.playerCount = std::atoi(argv[++i]);
        } else if (!std::strcmp(argv[i], "--quiet")) {
            quiet = true;
        } else if (!std::strcmp(argv[i], "--help")) {
            std::printf("%s v%s (dev: %s)\n", iz::kGameTitle, iz::kVersion, iz::kDeveloper);
            std::printf("Usage: islezero_sim [--seed N] [--team-size 1..4] [--players 2..50] [--quiet]\n");
            return 0;
        }
    }

    if (cfg.teamSize < 1 || cfg.teamSize > 4 || cfg.playerCount < 2 || cfg.playerCount > 50) {
        std::fprintf(stderr, "invalid config: team-size must be 1..4, players 2..50\n");
        return 2;
    }

    iz::Match m(cfg);
    m.init();

    const int maxTicks = 700 * cfg.tickRate;
    while (!m.finished() && (int)m.tickCount < maxTicks) m.tick();

    std::printf("== %s v%s (dev: %s) == mode=%s players=%d seed=%llu\n",
        iz::kGameTitle, iz::kVersion, iz::kDeveloper, iz::modeName(cfg.teamSize),
        cfg.playerCount, (unsigned long long)cfg.seed);

    if (!quiet) {
        const size_t limit = std::min<size_t>(m.events.size(), 60);
        for (size_t i = 0; i < limit; ++i) {
            std::printf("[%6.1fs] %s\n", m.events[i].tick / (float)cfg.tickRate, m.events[i].text.c_str());
        }
        if (m.events.size() > limit) {
            std::printf("... %zu more events\n", m.events.size() - limit);
        }
    }

    std::vector<const iz::Player*> ranked;
    ranked.reserve(m.players.size());
    for (const auto& p : m.players) ranked.push_back(&p);
    std::sort(ranked.begin(), ranked.end(),
        [](const iz::Player* a, const iz::Player* b) { return a->kills > b->kills; });

    std::printf("-- top fraggers --\n");
    for (size_t i = 0; i < ranked.size() && i < 5; ++i) {
        std::printf("%-14s team=%-2u kills=%-2d dmg=%-5.0f hp=%-3.0f %s\n",
            ranked[i]->name.c_str(), ranked[i]->team, ranked[i]->kills,
            ranked[i]->damageDealt, ranked[i]->hp,
            ranked[i]->state == iz::PlayerState::Alive ? "ALIVE" : "dead");
    }

    std::printf("-- result --\n");
    std::printf("finished=%d ticks=%u time=%.1fs winnerTeam=%d alivePlayers=%d aliveTeams=%d events=%zu\n",
        m.finished() ? 1 : 0, m.tickCount, m.time, m.winnerTeam,
        m.alivePlayers(), m.aliveTeams(), m.events.size());

    return m.finished() ? 0 : 1;
}
