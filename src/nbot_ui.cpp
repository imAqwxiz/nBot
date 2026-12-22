#include "nbot_ui.hpp"
#include "core.hpp"
#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <utility>

namespace nbot {
namespace {

ImVec4 Rgb(int r, int g, int b, float a = 1) { return ImVec4(r / 255.f, g / 255.f, b / 255.f, a); }

bool Action(const char* label, ImVec4 color, ImVec2 size) {
    ImVec4 hover(color.x + .07f, color.y + .07f, color.z + .07f, 1);
    ImVec4 press(color.x * .8f, color.y * .8f, color.z * .8f, 1);
    ImGui::PushStyleColor(ImGuiCol_Button, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, press);
    bool hit = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return hit;
}

}

void Draw(State& s) {
    auto& engine = Engine::get();
    ImVec2 screen = ImGui::GetIO().DisplaySize;
    float k = std::max(1.0f, std::min(screen.x, screen.y) / 640.0f);

    const ImVec4 bg = Rgb(15, 17, 23, .98f), card = Rgb(30, 33, 44), accent = Rgb(99, 102, 241), red = Rgb(225, 62, 90);

    const std::pair<ImGuiStyleVar, float> floats[] = {
        {ImGuiStyleVar_WindowRounding, 22}, {ImGuiStyleVar_ChildRounding, 14},
        {ImGuiStyleVar_FrameRounding, 12}, {ImGuiStyleVar_ScrollbarSize, 5}};
    for (auto [var, value] : floats) ImGui::PushStyleVar(var, value * k);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20 * k, 18 * k));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14 * k, 11 * k));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10 * k, 12 * k));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, Rgb(240, 242, 248));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, Rgb(139, 146, 166));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, bg);
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1, 1, 1, .08f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, card);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, card);
    ImGui::PushStyleColor(ImGuiCol_Header, accent);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, Rgb(52, 56, 76));

    ImGui::PushFont(nullptr, 15 * k);
    ImGui::SetNextWindowPos(ImVec2(screen.x * .5f, screen.y * .5f), ImGuiCond_FirstUseEver, ImVec2(.5f, .5f));
    ImGui::SetNextWindowSize(ImVec2(330 * k, 0));
    // No title bar: drag from any empty space.
    if (ImGui::Begin("##nbot", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                            ImGuiWindowFlags_NoSavedSettings)) {
        float width = ImGui::GetContentRegionAvail().x;
        ImVec2 top = ImGui::GetCursorPos();

        ImGui::PushFont(nullptr, 26 * k);
        ImGui::TextUnformatted("nBot");
        ImGui::PopFont();
        ImGui::SetCursorPos(ImVec2(top.x + width - 34 * k, top.y));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
        if (Action("X", card, ImVec2(34 * k, 34 * k))) s.open = false;
        ImGui::PopStyleVar();

        auto mode = engine.mode();
        ImVec4 tint = mode == Mode::Recording ? red : mode == Mode::Playing ? accent : Rgb(139, 146, 166);
        const char* state = mode == Mode::Recording ? "Recording" : mode == Mode::Playing ? "Playing" : "Ready";
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(p.x + 5 * k, p.y + 10 * k), 5 * k, ImGui::GetColorU32(tint), 24);
        ImGui::Indent(18 * k);
        ImGui::TextUnformatted(state);
        ImGui::SameLine();
        ImGui::TextDisabled("frame %u  /  %zu inputs", engine.frame(), engine.inputs());
        ImGui::Unindent(18 * k);

        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputTextWithHint("##name", "Macro name", s.name, sizeof(s.name));

        ImVec2 size((width - 20 * k) / 3, 46 * k);
        if (Action("Record", red, size)) s.restart = engine.record(s.name);
        ImGui::SameLine();
        if (Action("Play", accent, size)) s.restart = engine.play(s.name);
        ImGui::SameLine();
        if (Action("Stop", card, size)) engine.stop();

        ImGui::PushTextWrapPos(0);
        if (!engine.status().empty()) ImGui::TextDisabled("%s", engine.status().c_str());

        ImGui::TextDisabled("Saved macros");
        ImGui::BeginChild("##list", ImVec2(0, 130 * k), ImGuiChildFlags_AlwaysUseWindowPadding);
        auto names = engine.list();
        if (names.empty()) ImGui::TextDisabled("Nothing saved yet");
        for (auto const& n : names) {
            if (!ImGui::Selectable(n.c_str(), n == s.name, 0, ImVec2(0, 24 * k))) continue;
            std::snprintf(s.name, sizeof(s.name), "%s", n.c_str());
            nbm::Macro m;
            if (engine.inspect(n, m)) {
                auto r = nbm::analyze(m);
                s.report = std::to_string(r.presses) + " presses, " + std::to_string(r.releases) +
                           " releases, " + (r.clean() ? "no issues" : "has input issues");
            } else {
                s.report = engine.status();
            }
        }
        ImGui::EndChild();
        if (!s.report.empty()) ImGui::TextDisabled("%s", s.report.c_str());
        ImGui::PopTextWrapPos();
    }
    ImGui::End();
    ImGui::PopFont();
    ImGui::PopStyleColor(8);
    ImGui::PopStyleVar(8);
}

}
