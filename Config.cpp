// Config.cpp
#include "Config.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <chrono>
#include <string>

using namespace geode::prelude;

namespace asc {
namespace {

Config g_cfg;
bool g_loaded = false;
std::chrono::steady_clock::time_point g_lastRefresh{};

Mode parseMode(std::string const& s) {
    if (s == "Order only") return Mode::OrderOnly;
    if (s == "Duplicates only") return Mode::DuplicatesOnly;
    return Mode::OrderAndDuplicates;
}

void refresh() {
    auto* mod = Mod::get();

    g_cfg.enabled = mod->getSettingValue<bool>("enabled");
    // Settings do tipo "int" são lidas como int64_t.
    g_cfg.strength = std::clamp(
        static_cast<int>(mod->getSettingValue<int64_t>("strength")), 0, 100);
    g_cfg.inputBufferMs = std::clamp(
        static_cast<int>(mod->getSettingValue<int64_t>("input-buffer-ms")), 0, 100);
    g_cfg.toleranceMs = std::clamp(
        static_cast<int>(mod->getSettingValue<int64_t>("timing-tolerance-ms")), 20, 400);
    g_cfg.mode = parseMode(mod->getSettingValue<std::string>("mode"));
    g_cfg.rhythmAdaptive = mod->getSettingValue<bool>("rhythm-adaptive");
    g_cfg.debugLog = mod->getSettingValue<bool>("debug-log");

    g_loaded = true;
}

} // namespace

Config const& config() {
    using namespace std::chrono_literals;
    auto const now = std::chrono::steady_clock::now();
    if (!g_loaded || now - g_lastRefresh > 250ms) {
        refresh();
        g_lastRefresh = now;
    }
    return g_cfg;
}

} // namespace asc
