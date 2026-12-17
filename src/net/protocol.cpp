#include "net/protocol.hpp"
#include <cstring>

namespace iz {

namespace {
constexpr uint32_t kMagic = 0x495A534Eu; // "IZSN"
constexpr uint32_t kVersion = 1u;

void putU32(std::vector<uint8_t>& b, uint32_t v) {
    b.push_back((uint8_t)(v & 0xFF));
    b.push_back((uint8_t)((v >> 8) & 0xFF));
    b.push_back((uint8_t)((v >> 16) & 0xFF));
    b.push_back((uint8_t)((v >> 24) & 0xFF));
}

void putF32(std::vector<uint8_t>& b, float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    putU32(b, u);
}

bool getU32(const std::vector<uint8_t>& b, size_t& off, uint32_t& v) {
    if (off + 4 > b.size()) return false;
    v = (uint32_t)b[off] | ((uint32_t)b[off + 1] << 8) | ((uint32_t)b[off + 2] << 16) | ((uint32_t)b[off + 3] << 24);
    off += 4;
    return true;
}

bool getF32(const std::vector<uint8_t>& b, size_t& off, float& f) {
    uint32_t u;
    if (!getU32(b, off, u)) return false;
    std::memcpy(&f, &u, 4);
    return true;
}
} // namespace

std::vector<uint8_t> encodeSnapshot(const Snapshot& s) {
    std::vector<uint8_t> b;
    b.reserve(32 + s.players.size() * 24);
    putU32(b, kMagic);
    putU32(b, kVersion);
    putU32(b, s.tick);
    putF32(b, s.zoneCenter.x);
    putF32(b, s.zoneCenter.y);
    putF32(b, s.zoneRadius);
    putU32(b, (uint32_t)s.players.size());
    for (const auto& p : s.players) {
        putU32(b, p.id);
        putU32(b, p.team);
        putF32(b, p.pos.x);
        putF32(b, p.pos.y);
        putF32(b, p.hp);
        b.push_back(p.alive);
    }
    return b;
}

bool decodeSnapshot(const std::vector<uint8_t>& b, Snapshot& out) {
    size_t off = 0;
    uint32_t magic = 0, ver = 0;
    if (!getU32(b, off, magic) || magic != kMagic) return false;
    if (!getU32(b, off, ver) || ver != kVersion) return false;
    if (!getU32(b, off, out.tick)) return false;
    if (!getF32(b, off, out.zoneCenter.x)) return false;
    if (!getF32(b, off, out.zoneCenter.y)) return false;
    if (!getF32(b, off, out.zoneRadius)) return false;

    uint32_t count = 0;
    if (!getU32(b, off, count) || count > 1024) return false;

    out.players.clear();
    out.players.resize(count);
    for (uint32_t i = 0; i < count; ++i) {
        PlayerSnapshot& p = out.players[i];
        if (!getU32(b, off, p.id)) return false;
        if (!getU32(b, off, p.team)) return false;
        if (!getF32(b, off, p.pos.x)) return false;
        if (!getF32(b, off, p.pos.y)) return false;
        if (!getF32(b, off, p.hp)) return false;
        if (off >= b.size()) return false;
        p.alive = b[off++];
    }
    return true;
}

} // namespace iz
