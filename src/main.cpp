// Glue: shows the nBot UI through imgui-cocos and adds an "nBot" button to the main menu.
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <imgui-cocos.hpp>
#include "nbot_ui.hpp"

using namespace geode::prelude;

static nbot::State g_state;

$on_mod(Loaded) {
    ImGuiCocos::get()
        .setup([] {
            // One-time ImGui setup (fonts, io flags). Optional: load a TTF for crisp text at large sizes, e.g.
            // ImGui::GetIO().Fonts->AddFontFromFileTTF((Mod::get()->getResourcesDir() / "font.ttf").string().c_str(), 32.f);
        })
        .draw([] {
            nbot::Draw(g_state);
            if (!g_state.open) {
                g_state.open = true;
                ImGuiCocos::get().setVisible(false);
            }
        });
    ImGuiCocos::get().setVisible(false);
}

class $modify(NBotMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("nBot"), this, menu_selector(NBotMenuLayer::onNBot));
        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onNBot(CCObject*) { ImGuiCocos::get().setVisible(true); }
};
