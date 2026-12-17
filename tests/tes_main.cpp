#include "core/rng.hpp"
#include "net/protocol.hpp"
#include "sim/match.hpp"
#include "sim/weapons.hpp"
#include "sim/zone.hpp"
#include <cmath>
#include <cstdio>

static int g_failures = 0;

#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); ++g_failures; } } while (0)
#define CHECK_NEAR(a, b, eps) do { const double a_ = (a), b_ = (b); if (std::fabs(a_ - b_) > (eps)) { std::printf("FAIL %s:%d: %s=%.4f vs %s=%.4f\n", __FILE__, __LINE__, #a, a_, #b, b_); ++g_failures; } } while (0)

using namespace iz;

static bool runMatch(Match& m, int maxTicks) {
    while (!m.finished() && (int)m.tickCount < maxTicks) m.tick();
    return m.finished();
}

static void testRng() {
    Rng a(123), b(123), c(124);
    for (int i = 0; i < 100; ++i) CHECK(a.next() == b.next());

    bool diff = false;
    for (int i = 0; i < 10; ++i) if (a.next() != c.next()) diff = true;
    CHECK(diff);

    Rng d(7);
    for (int i = 0; i < 1000; ++i) {
        const float v = d.uniform01();
        CHECK(v >= 0.f && v < 1.f);
        const int k = d.rangeInt(3, 5);
        CHECK(k >= 3 && k <= 5);
    }
}

static void testZone() {
    MatchConfig cfg;
    Rng rng(1);
    Zone z;
    z.init(cfg, rng);

    CHECK(z.contains({ 0.f, 0.f }));
    CHECK(!z.contains({ cfg.mapHalfExtent + 1.f, 0.f }));

    const float r0 = z.radius();
    for (int i = 0; i < 30 * 70; ++i) z.update(1.f / 30.f, rng); // 70 s in
    CHECK(z.radius() < r0);

    int guard = 0;
    while (!z.finished() && guard++ < 30 * 700) z.update(1.f / 30.f, rng);
    CHECK(z.finished());
    CHECK(!z.contains({ 0.f, 0.f }));
    CHECK(z.dps() > 0.f);
}

static void testWeapons() {
    CHECK_NEAR(armorAppliedDamage(100.f, 0), 100.f, 1e-4);
    CHECK_NEAR(armorAppliedDamage(100.f, 3), 60.f, 1e-4);
    CHECK_NEAR(armorAppliedDamage(100.f, 7), 60.f, 1e-4);

    WeaponSlot w;
    w.type = WeaponType::AR;
    CHECK(magazineCapacity(w) == 30);
    w.extended = true;
    CHECK(magazineCapacity(w) == 40);

    WeaponSlot melee;
    melee.type = WeaponType::Melee;
    CHECK(magazineCapacity(melee) == 1);

    WeaponSlot sniper;
    sniper.type = WeaponType::Sniper;
    const float baseRange = effectiveRange(sniper);
    sniper.scope = true;
    CHECK(effectiveRange(sniper) > baseRange);
}

static void testProtocol() {
    Snapshot s;
    s.tick = 42;
    s.zoneCenter = { 12.5f, -7.25f };
    s.zoneRadius = 500.f;
    s.players = { { 1, 0, { 1.f, 2.f }, 100.f, 1 }, { 2, 1, { 3.f, 4.f }, 55.5f, 0 } };

    const auto bytes = encodeSnapshot(s);
    Snapshot t;
    CHECK(decodeSnapshot(bytes, t));
    CHECK(t.tick == s.tick);
    CHECK(t.players.size() == 2);
    CHECK_NEAR(t.zoneCenter.x, s.zoneCenter.x, 1e-6);
    CHECK_NEAR(t.players[1].hp, 55.5f, 1e-6);
    CHECK(t.players[1].alive == 0);

    const std::vector<uint8_t> truncated(bytes.begin(), bytes.end() - 3);
    Snapshot u;
    CHECK(!decodeSnapshot(truncated, u));

    std::vector<uint8_t> bad = bytes;
    bad[0] ^= 0xFF;
    Snapshot v;
    CHECK(!decodeSnapshot(bad, v));
}

static void testMatchSolo() {
    MatchConfig cfg;
    cfg.seed = 0xA11CE;
    cfg.teamSize = 1;
    cfg.playerCount = 50;

    Match m(cfg);
    m.init();
    CHECK(m.aliveTeams() == 50);
    CHECK(m.alivePlayers() == 50);

    const bool ok = runMatch(m, cfg.tickRate * 700);
    CHECK(ok);
    CHECK(m.aliveTeams() <= 1);

    int dead = 0;
    for (const auto& p : m.players) if (p.state == PlayerState::Dead) dead++;
    CHECK(dead >= 49);
    CHECK(m.winnerTeam >= 0 || m.alivePlayers() == 0);

    std::printf("  solo: ticks=%u time=%.1fs winnerTeam=%d alive=%d dead=%d events=%zu\n",
        m.tickCount, m.time, m.winnerTeam, m.alivePlayers(), dead, m.events.size());
}

static void testTeamModes() {
    for (int ts = 2; ts <= 4; ++ts) {
        MatchConfig cfg;
        cfg.seed = 0xBEEF + (uint64_t)ts;
        cfg.teamSize = ts;
        cfg.playerCount = 50;

        Match m(cfg);
        m.init();
        const int expectedTeams = (50 + ts - 1) / ts;
        CHECK(m.aliveTeams() == expectedTeams);

        const bool ok = runMatch(m, cfg.tickRate * 700);
        CHECK(ok);
        CHECK(m.aliveTeams() <= 1);

        uint32_t team = 0xFFFFFFFFu;
        bool same = true;
        for (const auto& p : m.players) {
            if (p.state != PlayerState::Alive) continue;
            if (team == 0xFFFFFFFFu) team = p.team;
            else if (p.team != team) same = false;
        }
        CHECK(same);

        std::printf("  %s: ticks=%u winnerTeam=%d alive=%d\n",
            modeName(ts), m.tickCount, m.winnerTeam, m.alivePlayers());
    }
}

static void testDeterminism() {
    MatchConfig cfg;
    cfg.seed = 0x1234567;
    cfg.teamSize = 4;
    cfg.playerCount = 50;

    Match a(cfg);
    a.init();
    Match b(cfg);
    b.init();

    CHECK(a.loot.size() == b.loot.size());
    for (size_t i = 0; i < a.loot.size() && i < 64; ++i) {
        CHECK_NEAR(a.loot[i].pos.x, b.loot[i].pos.x, 1e-6);
        CHECK_NEAR(a.loot[i].pos.y, b.loot[i].pos.y, 1e-6);
    }

    runMatch(a, cfg.tickRate * 700);
    runMatch(b, cfg.tickRate * 700);
    CHECK(a.tickCount == b.tickCount);
    CHECK(a.winnerTeam == b.winnerTeam);
    CHECK(a.alivePlayers() == b.alivePlayers());
}

int main() {
    std::printf("islezero tests\n");
    testRng();
    testZone();
    testWeapons();
    testProtocol();
    testMatchSolo();
    testTeamModes();
    testDeterminism();

    if (g_failures == 0) {
        std::printf("ALL TESTS PASSED\n");
    } else {
        std::printf("%d FAILURE(S)\n", g_failures);
    }
    return g_failures == 0 ? 0 : 1;
}
