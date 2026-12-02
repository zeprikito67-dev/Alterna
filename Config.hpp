// Config.hpp
// Cache das configurações do mod (definidas em mod.json).
// Ler setting a cada input seria desperdício; aqui o valor é relido no máximo a cada ~250 ms.
#pragma once

namespace asc {

// Como a correção deve agir.
enum class Mode {
    OrderAndDuplicates, // reordena sobreposições + descarta duplicados
    OrderOnly,          // só reordena sobreposições (press antes do release anterior)
    DuplicatesOnly,     // só descarta press/release duplicados
};

struct Config {
    bool enabled = true;
    int strength = 75;        // 0..100
    int inputBufferMs = 40;   // 0..100
    int toleranceMs = 120;    // 20..400
    Mode mode = Mode::OrderAndDuplicates;
    bool rhythmAdaptive = true;
    bool debugLog = false;

    bool fixOrder() const { return mode != Mode::DuplicatesOnly; }
    bool dropDuplicates() const { return mode != Mode::OrderOnly; }
};

// Retorna a configuração atual (cacheada). Chamar só na thread principal do jogo.
Config const& config();

} // namespace asc
