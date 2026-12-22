#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <imgui-cocos.hpp>
#include "core.hpp"
#include "nbot_ui.hpp"

using namespace geode::prelude;

static nbot::State g_state;
static bool g_injecting = false;

$on_mod(Loaded) {
    nbot::Engine::get().setDirectory(std::filesystem::path(Mod::get()->getSaveDir().native()) / "macros");
    ImGuiCocos::get().setup([] {}).draw([] {
        nbot::Draw(g_state);
        if (!g_state.open) {
            g_state.open = true;
            ImGuiCocos::get().setVisible(false);
        }
    });
    ImGuiCocos::get().setVisible(false);
}

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (PlayLayer::get() && !g_injecting)
            nbot::Engine::get().onInput(m_gameState.m_currentProgress, button, isPlayer1, down);
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (PlayLayer::get()) {
            nbm::Event e{};
            while (nbot::Engine::get().next(m_gameState.m_currentProgress, e)) {
                g_injecting = true;
                this->handleButton(e.down, e.button, e.player == 1);
                g_injecting = false;
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

class $modify(PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();
        if (m_level) nbot::Engine::get().setLevel(m_level->m_levelID.value());
        nbot::Engine::get().onReset(m_gameState.m_currentProgress);
    }
    void levelComplete() {
        nbot::Engine::get().stop();
        PlayLayer::levelComplete();
    }
    void onQuit() {
        nbot::Engine::get().stop();
        PlayLayer::onQuit();
    }
};

class $modify(NBotMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(CCMenuItemSpriteExtra::create(
                ButtonSprite::create("nBot"), this, menu_selector(NBotMenuLayer::onNBot)));
            menu->updateLayout();
        }
        return true;
    }
    void onNBot(CCObject*) { ImGuiCocos::get().setVisible(true); }
};
