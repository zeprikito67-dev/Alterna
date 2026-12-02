// PlayLayerHook.cpp
// Limpa o estado da correção quando o nível reinicia ou fecha, para que nenhum
// input retido de uma tentativa vaze para a próxima.
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "../CorrectionEngine.hpp"

using namespace geode::prelude;

class $modify(ASCPlayLayer, PlayLayer) {
    void resetLevel() {
        asc::Engine::get().reset();
        PlayLayer::resetLevel();
    }

    void onQuit() {
        asc::Engine::get().reset();
        PlayLayer::onQuit();
    }
};
