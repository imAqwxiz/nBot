#include "../src/core.hpp"
#include <cassert>
#include <cstdio>

int main() {
    nbm::Macro m;
    m.levelId = 7;
    m.events = {{10, 1, 1, true}, {20, 1, 1, false}};
    auto data = nbm::encode(m);
    nbm::Macro out;
    std::string err;
    assert(nbm::decode(data, out, err) && out.events == m.events && out.levelId == 7);
    for (std::size_t i = 0; i < data.size(); i++) {
        auto bad = data;
        bad[i] ^= 0x40;
        assert(!nbm::decode(bad, out, err));
        assert(!nbm::decode({data.begin(), data.begin() + i}, out, err));
    }
    assert(nbm::analyze(m).clean());
    m.events.pop_back();
    assert(nbm::analyze(m).unreleased == 1);

    auto dir = std::filesystem::temp_directory_path() / "nbot_test";
    std::filesystem::remove_all(dir);
    auto& e = nbot::Engine::get();
    e.setDirectory(dir);
    assert(e.record("a"));
    e.onInput(5, 1, true, true);
    e.onInput(50, 1, true, false);
    e.onReset(30);  // respawn: later release dropped, held button released
    assert(e.inputs() == 2);
    e.stop();
    assert(!e.record("a"));  // never overwrite
    assert(e.play("a"));
    nbm::Event ev{};
    assert(!e.next(4, ev));
    assert(e.next(5, ev) && ev.down);
    assert(e.next(30, ev) && !ev.down);
    assert(!e.next(99, ev));
    std::filesystem::remove_all(dir);
    std::puts("all tests passed");
}
