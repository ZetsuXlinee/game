#pragma once
#include <cstdint>

namespace iz {

// xoshiro256** seeded through splitmix64. Deterministic for a given seed.
class Rng {
public:
    explicit Rng(uint64_t seed = 1) { reseed(seed); }

    void reseed(uint64_t seed);
    uint64_t next();
    float uniform01();
    float range(float lo, float hi);
    int rangeInt(int lo, int hi); // inclusive

private:
    uint64_t s_[4] = { 1, 2, 3, 4 };
};

inline uint64_t rotl64(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

inline void Rng::reseed(uint64_t seed) {
    uint64_t z = seed + 0x9E3779B97F4A7C15ULL;
    for (int i = 0; i < 4; ++i) {
        z += 0x9E3779B97F4A7C15ULL;
        uint64_t x = z;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        s_[i] = x ^ (x >> 31);
    }
}

inline uint64_t Rng::next() {
    const uint64_t result = rotl64(s_[1] * 5ULL, 7) * 9ULL;
    const uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = rotl64(s_[3], 45);
    return result;
}

inline float Rng::uniform01() {
    return (float)((next() >> 40) * (1.0 / 16777216.0));
}

inline float Rng::range(float lo, float hi) { return lo + (hi - lo) * uniform01(); }

inline int Rng::rangeInt(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + (int)(next() % (uint64_t)(hi - lo + 1));
}

} // namespace iz
