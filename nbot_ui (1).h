#pragma once
#include <imgui.h> // provided by imgui-cocos (gd-imgui-cocos)

namespace nbot {

struct State {
    int tab = 0;                       // 0 Recorder, 1 Macros, 2 Assist, 3 Settings
    char name[64] = "my_macro";
    int tps = 240;
    float speed = 1.0f;
    bool frameAdvance = false;
    bool hitboxes = false;
    bool practiceFix = true;
    bool inputDisplay = true;
    bool open = true;                  // set to false by the UI when the user taps the close button
    float tabAnim = 1.0f;              // internal: tab fade-in
};

struct Insets { float left = 0, top = 0, right = 0, bottom = 0; }; // notch / home bar, in pixels

// Picks a UI scale from the current display size (mobile and desktop).
float AutoScale();

// Call from ImGuiCocos::draw(), i.e. between NewFrame() and Render().
// scale = UI density multiplier (see AutoScale), safe = notch / home bar insets in pixels.
void Draw(State& s, float scale, Insets safe = {});

// Convenience: AutoScale() + no insets.
void Draw(State& s);

} // namespace nbot
