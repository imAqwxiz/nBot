#include "nbm.hpp"
#include <cstring>

namespace nbm {
namespace {
constexpr char kMagic[4] = {'N', 'B', 'M', '\x1a'};
constexpr std::uint16_t kVersion = 1;
constexpr std::size_t kHeader = 4 + 2 + 4 + 4 + 4 + 4;  // magic, version, tps, game, level, count
constexpr std::size_t kEvent = 4 + 1 + 1 + 1;

std::uint32_t crc32(const std::uint8_t* p, std::size_t n) {
    std::uint32_t c = 0xFFFFFFFFu;
    while (n--) {
        c ^= *p++;
        for (int i = 0; i < 8; i++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}
void put(std::vector<std::uint8_t>& v, std::uint32_t x, int bytes) {
    for (int i = 0; i < bytes; i++) v.push_back(static_cast<std::uint8_t>(x >> (8 * i)));
}
std::uint32_t get(const std::uint8_t*& p, int bytes) {
    std::uint32_t x = 0;
    for (int i = 0; i < bytes; i++) x |= static_cast<std::uint32_t>(*p++) << (8 * i);
    return x;
}
}

std::vector<std::uint8_t> encode(const Macro& m) {
    std::vector<std::uint8_t> v(kMagic, kMagic + 4);
    put(v, kVersion, 2);
    put(v, m.tps, 4);
    put(v, m.gameVersion, 4);
    put(v, static_cast<std::uint32_t>(m.levelId), 4);
    put(v, static_cast<std::uint32_t>(m.events.size()), 4);
    for (auto const& e : m.events) {
        put(v, e.frame, 4);
        put(v, e.button, 1);
        put(v, e.player, 1);
        put(v, e.down, 1);
    }
    put(v, crc32(v.data(), v.size()), 4);
    return v;
}

bool decode(const std::vector<std::uint8_t>& d, Macro& out, std::string& error) {
    auto fail = [&](const char* why) { error = why; return false; };
    if (d.size() < kHeader + 4 || std::memcmp(d.data(), kMagic, 4) != 0) return fail("not an .nbm file");
    const std::uint8_t* tail = d.data() + d.size() - 4;
    if (get(tail, 4) != crc32(d.data(), d.size() - 4)) return fail("checksum mismatch (corrupted)");
    const std::uint8_t* p = d.data() + 4;
    if (get(p, 2) != kVersion) return fail("unsupported format version");
    Macro m;
    m.tps = get(p, 4);
    m.gameVersion = get(p, 4);
    m.levelId = static_cast<std::int32_t>(get(p, 4));
    std::size_t count = get(p, 4);
    if (count > kMaxEvents || d.size() != kHeader + count * kEvent + 4) return fail("bad event count");
    m.events.reserve(count);
    for (std::size_t i = 0; i < count; i++) {
        Event e{};
        e.frame = get(p, 4);
        e.button = static_cast<std::uint8_t>(get(p, 1));
        e.player = static_cast<std::uint8_t>(get(p, 1));
        auto down = get(p, 1);
        if (e.button < 1 || e.button > 3 || e.player < 1 || e.player > 2 || down > 1) return fail("invalid event");
        e.down = down == 1;
        m.events.push_back(e);
    }
    out = std::move(m);
    return true;
}

Report analyze(const Macro& m) {
    Report r;
    bool held[2][4] = {};
    std::uint32_t last = 0;
    for (auto const& e : m.events) {
        if (e.frame < last) r.outOfOrder++;
        last = e.frame;
        if (e.button > 3 || e.player < 1 || e.player > 2) continue;
        bool& h = held[e.player - 1][e.button];
        if (e.down) { r.presses++; if (h) r.duplicatePresses++; }
        else { r.releases++; if (!h) r.orphanReleases++; }
        h = e.down;
    }
    for (auto const& player : held)
        for (bool h : player) r.unreleased += h;
    return r;
}

}
