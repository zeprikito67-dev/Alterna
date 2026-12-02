// CorrectionEngine.cpp
#include "CorrectionEngine.hpp"

#include <algorithm>

namespace asc {
namespace {

// Acima disso o intervalo entre presses não é considerado "spam".
constexpr double kSpamPeriodMaxMs = 500.0;
// Fração do período médio que a janela de retenção pode ocupar (modo adaptativo).
constexpr double kRhythmFraction = 0.45;
// Peso da média móvel exponencial do período.
constexpr double kEmaAlpha = 0.3;

} // namespace

Engine& Engine::get() {
    static Engine instance;
    return instance;
}

double Engine::effectiveBufferMs(Slot const& s, Config const& cfg) const {
    // Strength escala o buffer configurado.
    double window = static_cast<double>(cfg.inputBufferMs) * (static_cast<double>(cfg.strength) / 100.0);

    // Preserva o ritmo: em spam rápido, nunca segura um press por mais que uma
    // fração do seu próprio período de cliques.
    if (cfg.rhythmAdaptive && s.hasPeriod && s.emaPeriodMs < kSpamPeriodMaxMs) {
        window = std::min(window, s.emaPeriodMs * kRhythmFraction);
    }
    return window;
}

void Engine::expirePending(Slot& s, Config const& cfg) {
    if (s.pendingPress && (m_nowMs - s.pendingSinceMs) > effectiveBufferMs(s, cfg)) {
        // O release esperado não veio: era um toque extra de verdade (ex.: dedo
        // apoiado). Descartar equivale ao que o jogo já faria e evita input extra.
        s.pendingPress = false;
        ++m_stats.expiredPresses;
    }
}

void Engine::notePress(Slot& s) {
    if (s.hasLastPress) {
        double const period = m_nowMs - s.lastPressMs;
        if (period > 0.0 && period < kSpamPeriodMaxMs) {
            s.emaPeriodMs = s.hasPeriod
                ? (1.0 - kEmaAlpha) * s.emaPeriodMs + kEmaAlpha * period
                : period;
            s.hasPeriod = true;
        } else if (period >= kSpamPeriodMaxMs) {
            s.hasPeriod = false; // pausou o spam: recomeça a medição
        }
    }
    s.lastPressMs = m_nowMs;
    s.hasLastPress = true;
}

Verdict Engine::onInput(int slot, bool down, bool heldNow, Config const& cfg) {
    Slot& s = m_slots[slot == 0 ? 0 : 1];
    expirePending(s, cfg);

    // Estado lógico = como o botão ficará depois de entregar tudo que já foi decidido.
    bool const logical = s.queue.empty() ? heldNow : s.queue.back();

    if (down) {
        if (!logical) {
            // Press normal (vem depois de um release).
            if (s.queue.empty()) {
                notePress(s);
                return Verdict::PassThrough; // caminho normal: zero atraso
            }
            s.queue.push_back(true); // há eventos esperando: mantém a ordem
            return Verdict::Swallow;
        }

        // Press com o botão já (logicamente) pressionado: duplicado ou sobreposição.
        if (!s.queue.empty()) {
            ++m_stats.duplicatePressesDropped;
            return Verdict::Swallow; // o último estado já é "pressionado"
        }
        if (!cfg.fixOrder()) {
            return Verdict::PassThrough; // sem reordenar; o jogo ignora sozinho
        }
        if (s.pendingPress) {
            ++m_stats.duplicatePressesDropped;
            return Verdict::Swallow; // já existe um press retido
        }
        bool const looksLikeAlternation =
            s.hasLastPress && (m_nowMs - s.lastPressMs) <= static_cast<double>(cfg.toleranceMs);
        if (!looksLikeAlternation) {
            return Verdict::PassThrough; // hold normal: não mexe
        }
        s.pendingPress = true;
        s.pendingSinceMs = m_nowMs;
        return Verdict::Swallow;
    }

    // ---- release ----
    if (logical) {
        if (s.queue.empty()) {
            if (s.pendingPress) {
                // Corrige a ordem: o release do dedo anterior passa agora e o press
                // retido é entregue no PRÓXIMO passo (press + release no mesmo passo
                // se cancelariam).
                s.pendingPress = false;
                s.queue.push_back(true);
                ++m_stats.reordered;
            }
            return Verdict::PassThrough;
        }
        s.queue.push_back(false); // mantém a ordem atrás do que já espera
        return Verdict::Swallow;
    }

    // Release com o botão já (logicamente) solto: duplicado.
    if (cfg.dropDuplicates()) {
        ++m_stats.duplicateReleasesDropped;
        return Verdict::Swallow;
    }
    return Verdict::PassThrough;
}

void Engine::advance(double dtSeconds, Config const& cfg) {
    if (dtSeconds > 0.0) {
        m_nowMs += dtSeconds * 1000.0;
    }
    for (auto& s : m_slots) {
        expirePending(s, cfg);
    }
}

bool Engine::popDue(int slot, bool& outDown) {
    Slot& s = m_slots[slot == 0 ? 0 : 1];
    if (s.queue.empty()) return false;

    outDown = s.queue.front();
    s.queue.pop_front();
    if (outDown) notePress(s);
    return true;
}

std::vector<bool> Engine::drain(int slot) {
    Slot& s = m_slots[slot == 0 ? 0 : 1];
    std::vector<bool> out(s.queue.begin(), s.queue.end());
    s.queue.clear();
    s.pendingPress = false;
    return out;
}

void Engine::reset() {
    m_slots = {};
}

} // namespace asc
