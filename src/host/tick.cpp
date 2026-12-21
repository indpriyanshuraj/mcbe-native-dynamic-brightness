// The only game hook in the project. Everything downstream consumes the callback, so a
// failed install costs adaptive mode and per-dimension selection, nothing else.
//
// Implementation unit of dynbright.tick: the module declaration comes after the global
// module fragment, which is where every include has to live.

module;

#include <pl/Logger.hpp>
#include <pl/memory/Hook.hpp>

#include <cstddef>
#include <cstdint>

#include "dynbright/encoding.hpp"

module dynbright.tick;

import dynbright.signatures;

namespace {

using TickFn = void (*)(void* actor);
using TimeFn = int (*)(void* level);
using DimensionIdFn = int (*)(void* blockSource);

TickFn g_original = nullptr;
TimeFn g_getTime = nullptr;
DimensionIdFn g_getDimensionId = nullptr;
dynbright::host::TickCallback g_callback = nullptr;

// Read through the active version's offsets, so a game update is a data change.
std::size_t g_actorDimension = 0;
std::size_t g_actorLevel = 0;
std::size_t g_dimensionBlockSource = 0;

// An offset that does not land on an aligned word is not a pointer field on this build,
// and dereferencing it would fault. Refusing is cheaper than a crash report.
void* readPointer(void* base, std::size_t offset) {
    if (base == nullptr || offset == 0) return nullptr;
    const auto address = reinterpret_cast<std::uintptr_t>(base) + offset;
    if (address % alignof(void*) != 0) return nullptr;
    return *reinterpret_cast<void**>(address);
}

// Dimensions this mod knows, plus room for modded ones. Anything outside that is not an
// answer, it is garbage from a wrong offset or a missing signature.
constexpr int kUnknownDimension = -1;
constexpr int kMaxPlausibleDimension = 64;

void detour(void* actor) {
    if (g_original != nullptr) g_original(actor);
    if (g_callback == nullptr) return;

    int dimensionId = kUnknownDimension;
    if (auto* dimension = readPointer(actor, g_actorDimension)) {
        if (auto* source = readPointer(dimension, g_dimensionBlockSource)) {
            if (g_getDimensionId != nullptr) {
                const int raw = g_getDimensionId(source);
                if (raw >= 0 && raw <= kMaxPlausibleDimension) dimensionId = raw;
            }
        }
    }

    int dayTicks = -1;
    bool clockAvailable = false;
    if (auto* level = readPointer(actor, g_actorLevel)) {
        if (g_getTime != nullptr) {
            const int raw = g_getTime(level);
            // A day tick outside one day is not a time of day; treat the clock as unread.
            if (raw >= 0 && raw < 24000) {
                dayTicks = raw;
                clockAvailable = true;
            }
        }
    }
    g_callback(dimensionId, dayTicks, clockAvailable);
}

}  // namespace

namespace dynbright::host {

bool startTicking(pl::log::Logger& logger, TickCallback callback) {
    if (g_callback != nullptr) return true;
    g_callback = callback;

    const auto target = dynbright::signatures::normalTick();
    if (target == 0) {
        logger.error("tick signature not resolved, adaptive and per-dimension stay off");
        g_callback = nullptr;
        return false;
    }
    g_actorDimension = dynbright::signatures::offset("Actor::mDimension");
    g_actorLevel = dynbright::signatures::offset("Actor::mLevel");
    g_dimensionBlockSource = dynbright::signatures::offset("Dimension::mBlockSource");
    if (g_actorDimension == 0 || g_actorLevel == 0 || g_dimensionBlockSource == 0) {
        logger.error("offsets missing for this build, adaptive and per-dimension stay off");
        g_callback = nullptr;
        return false;
    }
    g_getTime = reinterpret_cast<TimeFn>(dynbright::signatures::clock());
    g_getDimensionId = reinterpret_cast<DimensionIdFn>(dynbright::signatures::dimensionId());

    if (pl::memory::hook(reinterpret_cast<void*>(target), reinterpret_cast<void*>(detour),
                         reinterpret_cast<void**>(&g_original)) != 0) {
        logger.error("tick hook failed, adaptive and per-dimension stay off");
        g_callback = nullptr;
        return false;
    }
    if (g_getTime == nullptr) {
        logger.warn("time signature missing, adaptive brightness unavailable");
    }
    if (g_getDimensionId == nullptr) {
        logger.warn("dimension signature missing, every dimension uses the Custom value");
    }
    return true;
}

void stopTicking() {
    const auto target = dynbright::signatures::normalTick();
    if (target != 0 && g_original != nullptr) {
        pl::memory::unhook(reinterpret_cast<void*>(target), reinterpret_cast<void*>(detour));
    }
    g_original = nullptr;
    g_callback = nullptr;
}

}  // namespace dynbright::host
