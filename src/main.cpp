#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CheckpointObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <imgui-cocos.hpp>
#include "core.hpp"
#include "nbot_ui.hpp"

using namespace geode::prelude;

static nbot::State g_state;
static bool g_injecting = false;

// Restart the level after Record/Play so the macro starts at frame 0 (or the first checkpoint).
static void restartLevel() {
    auto play = PlayLayer::get();
    if (!play) return;
    if (auto scene = CCDirector::get()->getRunningScene())
        if (auto pause = scene->getChildByType<PauseLayer>(0)) pause->onResume(nullptr);
    play->resetLevelFromStart();
}

$on_mod(Loaded) {
    nbot::Engine::get().setDirectory(std::filesystem::path(Mod::get()->getSaveDir().native()) / "macros");
    ImGuiCocos::get().setup([] {
        // Load large and scale down, so text stays smooth.
        auto font = (Mod::get()->getResourcesDir() / "Poppins-Medium.ttf").string();
        std::error_code ec;
        if (std::filesystem::exists(std::filesystem::path(
                (Mod::get()->getResourcesDir() / "Poppins-Medium.ttf").native()), ec))
            ImGui::GetIO().Fonts->AddFontFromFileTTF(font.c_str(), 48.f);
    }).draw([] {
        nbot::Draw(g_state);
        if (g_state.restart) {
            g_state.restart = false;
            if (PlayLayer::get()) {
                ImGuiCocos::get().setVisible(false);
                queueInMainThread([] { restartLevel(); });
            }
        }
        if (!g_state.open) {
            g_state.open = true;
            ImGuiCocos::get().setVisible(false);
        }
    });
    ImGuiCocos::get().setVisible(false);
}

// Saves player physics with each practice checkpoint, so respawns replay the same way.
struct PlayerSnapshot {
    double yVelocity = 0, xVelocity = 0;
    bool valid = false;
    void save(PlayerObject* p) {
        if (!p) return;
        yVelocity = p->m_yVelocity;
        xVelocity = p->m_platformerXVelocity;
        valid = true;
    }
    void load(PlayerObject* p) const {
        if (!p || !valid) return;
        p->m_yVelocity = yVelocity;
        p->m_platformerXVelocity = xVelocity;
    }
};

class $modify(NBotCheckpoint, CheckpointObject) {
    struct Fields {
        PlayerSnapshot one, two;
    };
};

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (PlayLayer::get() && !g_injecting) {
            // Ignore the player's own input during playback.
            if (nbot::Engine::get().mode() == nbot::Mode::Playing) return;
            nbot::Engine::get().onInput(m_gameState.m_currentProgress, button, isPlayer1, down);
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    // Inject where the game applies real input, so recording and playback use the same frame.
    void processQueuedButtons(float dt, bool clearInputQueue) {
        if (PlayLayer::get()) {
            nbm::Event e{};
            while (nbot::Engine::get().next(m_gameState.m_currentProgress, e)) {
                g_injecting = true;
                this->handleButton(e.down, e.button, e.player == 1);
                g_injecting = false;
            }
        }
        GJBaseGameLayer::processQueuedButtons(dt, clearInputQueue);
    }
};

class $modify(PlayLayer) {
    void storeCheckpoint(CheckpointObject* checkpoint) {
        if (checkpoint) {
            auto fields = static_cast<NBotCheckpoint*>(checkpoint)->m_fields.self();
            fields->one.save(m_player1);
            fields->two.save(m_player2);
        }
        PlayLayer::storeCheckpoint(checkpoint);
    }
    void loadFromCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::loadFromCheckpoint(checkpoint);
        if (checkpoint) {
            auto fields = static_cast<NBotCheckpoint*>(checkpoint)->m_fields.self();
            fields->one.load(m_player1);
            fields->two.load(m_player2);
        }
    }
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

class $modify(NBotPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        // Own menu at a fixed spot (right column), independent of other mods' layouts.
        auto size = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setID("nbot-menu"_spr);
        auto button = CCMenuItemSpriteExtra::create(
            CircleButtonSprite::create(CCLabelBMFont::create("nBot", "bigFont.fnt"),
                CircleBaseColor::Green, CircleBaseSize::Small),
            this, menu_selector(NBotPauseLayer::onNBot));
        button->setPosition({size.width - 36.f, size.height * .47f});
        menu->addChild(button);
        this->addChild(menu, 100);
    }
    void onNBot(CCObject*) { ImGuiCocos::get().setVisible(true); }
};
