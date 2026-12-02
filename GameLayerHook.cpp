// GameLayerHook.cpp
// Hooks em GJBaseGameLayer:
//   handleButton(bool down, int button, bool isPlayer1)   -> intercepta cada press/release
//   processQueuedButtons(float dt, bool clearInputQueue)  -> 1x por passo: entrega eventos retidos
// Ambas as assinaturas constam na documentação oficial do Geode (docs.geode-sdk.org/classes/GJBaseGameLayer).
#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include "../Config.hpp"
#include "../CorrectionEngine.hpp"

using namespace geode::prelude;

namespace {

constexpr int kJump = static_cast<int>(PlayerButton::Jump);

// true enquanto NÓS chamamos handleButton (evita reprocessar o que injetamos).
bool g_injecting = false;

// A correção só vale dentro do PlayLayer (não no editor/playtest).
bool isPlayLayerInstance(GJBaseGameLayer* layer) {
    auto* pl = PlayLayer::get();
    return pl != nullptr && static_cast<GJBaseGameLayer*>(pl) == layer;
}

PlayerObject* playerForSlot(GJBaseGameLayer* layer, int slot) {
    return slot == 0 ? layer->m_player1 : layer->m_player2;
}

// Entrega um evento retido ao jogo, passando pelo hook (que o repassa ao original).
void inject(GJBaseGameLayer* layer, int slot, bool down) {
    g_injecting = true;
    layer->handleButton(down, kJump, slot == 0);
    g_injecting = false;
}

} // namespace

class $modify(ASCGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer* self = this;
        auto const& cfg = asc::config();

        // Condições para NÃO mexer em nada (comportamento 100% vanilla).
        bool eligible = !g_injecting
            && cfg.enabled
            && cfg.strength > 0
            && button == kJump
            && isPlayLayerInstance(self);

        PlayerObject* player = nullptr;
        if (eligible) {
            player = isPlayer1 ? m_player1 : m_player2;
            eligible = player != nullptr && player->m_isDart; // m_isDart = Wave
        }

        if (!eligible) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        int const slot = isPlayer1 ? 0 : 1;
        bool const held = player->buttonDown(PlayerButton::Jump);

        auto const verdict = asc::Engine::get().onInput(slot, down, held, cfg);

        if (cfg.debugLog) {
            log::debug(
                "[ASC] slot={} {} held={} -> {}",
                slot, down ? "press" : "release", held,
                verdict == asc::Verdict::PassThrough ? "pass" : "swallow"
            );
        }

        if (verdict == asc::Verdict::PassThrough) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
    }

    void processQueuedButtons(float dt, bool clearInputQueue) {
        GJBaseGameLayer* self = this;

        if (isPlayLayerInstance(self)) {
            auto const& cfg = asc::config();
            auto& engine = asc::Engine::get();

            engine.advance(dt, cfg);

            for (int slot = 0; slot < 2; ++slot) {
                PlayerObject* player = playerForSlot(self, slot);
                bool const stillApplies = cfg.enabled && cfg.strength > 0
                    && player != nullptr && player->m_isDart;

                if (!stillApplies) {
                    // Saiu da Wave / desligou o mod no meio do nível: entrega tudo
                    // que estava retido, em ordem, para não deixar o botão "preso".
                    for (bool d : engine.drain(slot)) {
                        inject(self, slot, d);
                    }
                    continue;
                }

                bool down = false;
                if (engine.popDue(slot, down)) {
                    if (cfg.debugLog) {
                        log::debug("[ASC] deliver slot={} {}", slot, down ? "press" : "release");
                    }
                    inject(self, slot, down); // no máximo 1 por passo
                }
            }
        }

        GJBaseGameLayer::processQueuedButtons(dt, clearInputQueue);
    }
};
