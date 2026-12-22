#include "nbot_ui.hpp"
#include "core.hpp"
#include <algorithm>
#include <cfloat>
#include <cstdio>

namespace nbot {
namespace {

bool Action(const char* label, ImVec4 color, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_Button, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(color.x + .08f, color.y + .08f, color.z + .08f, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(color.x * .8f, color.y * .8f, color.z * .8f, 1));
    bool hit = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return hit;
}

}

void Draw(State& s) {
    auto& engine = Engine::get();
    ImVec2 screen = ImGui::GetIO().DisplaySize;
    float k = std::max(1.0f, std::min(screen.x, screen.y) / 620.0f);

    const ImVec4 bg(.055f, .063f, .086f, .97f), card(.11f, .125f, .165f, 1);
    const ImVec4 accent(.42f, .36f, .93f, 1), red(.84f, .24f, .33f, 1);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16 * k);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9 * k);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14 * k, 12 * k));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10 * k, 8 * k));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8 * k, 8 * k));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, bg);
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1, 1, 1, .09f));
    ImGui::PushStyleColor(ImGuiCol_TitleBg, card);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, card);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, card);
    ImGui::PushStyleColor(ImGuiCol_Header, card);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, accent);

    ImGui::PushFont(nullptr, 15 * k);
    ImGui::SetNextWindowPos(ImVec2(screen.x * .5f, screen.y * .5f), ImGuiCond_FirstUseEver, ImVec2(.5f, .5f));
    ImGui::SetNextWindowSize(ImVec2(290 * k, 0));
    // Drag it by the title bar or any empty space.
    if (ImGui::Begin("nBot", &s.open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
                                          ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) {
        auto mode = engine.mode();
        ImVec4 dot = mode == Mode::Recording ? red : mode == Mode::Playing ? accent : ImVec4(.55f, .58f, .68f, 1);
        const char* state = mode == Mode::Recording ? "RECORDING" : mode == Mode::Playing ? "PLAYING" : "IDLE";
        ImGui::TextColored(dot, "%s", state);
        ImGui::SameLine();
        ImGui::TextDisabled("frame %u  |  %zu inputs", engine.frame(), engine.inputs());

        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputTextWithHint("##name", "Macro name", s.name, sizeof(s.name));

        ImVec2 size((ImGui::GetContentRegionAvail().x - 16 * k) / 3, 38 * k);
        if (Action("Record", red, size)) s.restart = engine.record(s.name);
        ImGui::SameLine();
        if (Action("Play", accent, size)) s.restart = engine.play(s.name);
        ImGui::SameLine();
        if (Action("Stop", card, size)) engine.stop();

        if (!engine.status().empty()) ImGui::TextWrapped("%s", engine.status().c_str());

        if (ImGui::CollapsingHeader("Saved macros")) {
            auto names = engine.list();
            if (names.empty()) ImGui::TextDisabled("Nothing saved yet");
            ImGui::BeginChild("##list", ImVec2(0, 110 * k));
            for (auto const& n : names) {
                if (!ImGui::Selectable(n.c_str(), n == s.name)) continue;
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
            ImGui::TextDisabled("%s", s.report.c_str());
        }
    }
    ImGui::End();
    ImGui::PopFont();
    ImGui::PopStyleColor(7);
    ImGui::PopStyleVar(6);
}

}
