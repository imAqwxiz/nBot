#pragma once
#include <imgui.h>
#include <string>

namespace nbot {

struct State {
    char name[64] = "my_macro";
    std::string report;
    bool open = true;      // false when the close button is tapped
    bool restart = false;  // set after Record/Play so the level restarts
};

void Draw(State& s);

}
