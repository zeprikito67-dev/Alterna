// CorrectionEngine.hpp
// Lógica pura de correção (sem dependência de hooks): decide, para cada evento
// de press/release do botão de pulo, se ele passa, é descartado ou fica retido.
//
// Garantias (invariantes):
//  * Nunca cria um press "do nada": todo press entregue ao jogo veio de um toque real.
//  * Nunca cria um release: todo release entregue veio de um release real.
//  * Inputs normais (sem sobreposição) passam com ZERO atraso e sem alteração.
//  * Quando algo é retido, a ordem entre eventos é sempre preservada.
#pragma once

#include "Config.hpp"

#include <array>
#include <cstdint>
#include <deque>
#include <vector>

namespace asc {

enum class Verdict {
    PassThrough, // chame o handleButton original agora
    Swallow,     // não chame o original (descartado ou retido na fila)
};

// Contadores só para depuração.
struct Stats {
    uint32_t reordered = 0;
    uint32_t duplicatePressesDropped = 0;
    uint32_t duplicateReleasesDropped = 0;
    uint32_t expiredPresses = 0;
};

class Engine {
public:
    static Engine& get();

    // Evento de input vindo do jogo.
    //  slot     0 = jogador 1, 1 = jogador 2
    //  down     true = press, false = release
    //  heldNow  estado REAL do botão no PlayerObject (PlayerObject::buttonDown)
    Verdict onInput(int slot, bool down, bool heldNow, Config const& cfg);

    // Avança o relógio de simulação (dt do passo de física, em segundos) e expira
    // presses retidos cuja espera acabou. Chamar 1x por passo.
    void advance(double dtSeconds, Config const& cfg);

    // Remove (no máximo) UM evento agendado para este slot. Retorna false se não há.
    // Só um por chamada garante que press e release nunca caiam no mesmo passo
    // (senão eles se cancelariam e o clique seria perdido).
    bool popDue(int slot, bool& outDown);

    // Esvazia a fila do slot (usado quando a correção deixa de se aplicar,
    // ex.: jogador saiu da Wave). Retorna os eventos na ordem original.
    std::vector<bool> drain(int slot);

    // Limpa todo o estado (reset de nível, sair do nível).
    void reset();

    Stats const& stats() const { return m_stats; }

private:
    struct Slot {
        // Press sobreposto retido, esperando o release do dedo anterior.
        bool pendingPress = false;
        double pendingSinceMs = 0.0;

        // Eventos já "decididos" mas ainda não entregues ao jogo (true = press).
        std::deque<bool> queue;

        // Medição de ritmo (apenas leitura; nunca usada para criar inputs).
        bool hasLastPress = false;
        double lastPressMs = 0.0;
        bool hasPeriod = false;
        double emaPeriodMs = 0.0;
    };

    double effectiveBufferMs(Slot const& s, Config const& cfg) const;
    void expirePending(Slot& s, Config const& cfg);
    void notePress(Slot& s);

    std::array<Slot, 2> m_slots{};
    double m_nowMs = 0.0;
    Stats m_stats{};
};

} // namespace asc
