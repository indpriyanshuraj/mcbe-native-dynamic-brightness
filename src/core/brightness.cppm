module;

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>

#include "dynbright/encoding.hpp"
#include "dynbright/settings.hpp"

export module dynbright.brightness;

import dynbright.patch;
import dynbright.signatures;

export namespace dynbright::brightness {

// Owns the patch. One writer: update() is called from the tick thread only, and
// every other entry point just publishes intent. The mutex is held across the
// write so a restore can never be overtaken by an in-flight apply.
class Controller {
public:
    // Binds to the resolved light getter and captures the original bytes.
    bool attach();

    // Intent, callable from any thread.
    void setActive(bool active);

    // Disabling has to stop the tick and restore the original bytes without a window in
    // between, or a tick arriving between the two puts the patch straight back.
    void setActiveAndRestore(bool active);
    void configure(const dynbright::config::Settings& settings);
    void restoreNow();

    // Applied from the tick. dimensionId -1 means unknown, clockAvailable false
    // means adaptive cannot be honoured.
    void update(int dayTicks, int dimensionId, bool clockAvailable);

    [[nodiscard]] float currentStrength() const;

private:
    void applyLocked(float strength);
    void restoreLocked();

    mutable std::mutex m_mutex;
    dynbright::config::Settings m_settings{};
    void* m_target = nullptr;
    std::uint8_t m_original[12]{};
    std::uint32_t m_currentWord = 0;
    bool m_patched = false;
    bool m_active = false;
    float m_current = 0.0f;
};

}  // namespace dynbright::brightness

namespace {

constexpr std::size_t kPatchSize = 12;
constexpr std::size_t kWordSize = sizeof(std::uint32_t);

// -1 is "the game did not tell us", which is not a dimension we failed to recognise.
// Keeping the two apart matters: a modded dimension is a real place with real lighting,
// while an unreadable one means the signature is missing on this build and nothing here
// can be trusted to be specific.
constexpr int kUnknownDimension = -1;

float brightnessFor(const dynbright::config::Settings& settings, int dimensionId) {
    if (dimensionId == kUnknownDimension) return settings.brightUnknown;
    switch (dimensionId) {
        case 0: return settings.brightOverworld;
        case 1: return settings.brightNether;
        case 2: return settings.brightEnd;
        default: return settings.brightCustom;
    }
}

bool daylightApplies(const dynbright::config::Settings& settings, int dimensionId) {
    if (dimensionId == kUnknownDimension) return settings.dimUnknown;
    switch (dimensionId) {
        case 0: return settings.dimOverworld;
        case 1: return settings.dimNether;
        case 2: return settings.dimEnd;
        default: return settings.dimCustom;
    }
}

}  // namespace

namespace dynbright::brightness {

bool Controller::attach() {
    const auto address = dynbright::signatures::lightGetter();
    if (address == 0) return false;
    std::lock_guard lock(m_mutex);
    m_target = reinterpret_cast<void*>(address);
    std::memcpy(m_original, m_target, kPatchSize);

    // The saved bytes are the game's own function, so the only thing worth checking is
    // whether they are already our stub - which happens if a previous load patched and
    // something unloaded without restoring. In that case they are not "original" and
    // saving them would make every later restore write the stub back.
    std::uint32_t tail[2] = {0, 0};
    std::memcpy(tail, m_original + sizeof(std::uint32_t), sizeof(tail));
    if (tail[0] == dynbright::encoding::ConvertAndReturn[0] &&
        tail[1] == dynbright::encoding::ConvertAndReturn[1]) {
        m_target = nullptr;
        return false;
    }
    return true;
}

void Controller::setActive(bool active) {
    std::lock_guard lock(m_mutex);
    m_active = active;
}

void Controller::setActiveAndRestore(bool active) {
    std::lock_guard lock(m_mutex);
    m_active = active;
    if (!active) restoreLocked();
}

void Controller::configure(const dynbright::config::Settings& settings) {
    std::lock_guard lock(m_mutex);
    m_settings = settings;
}

void Controller::restoreNow() {
    std::lock_guard lock(m_mutex);
    restoreLocked();
}

void Controller::update(int dayTicks, int dimensionId, bool clockAvailable) {
    std::lock_guard lock(m_mutex);
    if (!m_active || m_target == nullptr) return;

    // Fast path: with adaptive off the value changes only when the settings or the
    // dimension do, so most ticks can answer from what was last applied instead of
    // recomputing the ramp and the encoding. This runs twenty times a second.
    if (!m_settings.adaptive) {
        const float fixed = brightnessFor(m_settings, dimensionId);
        if (m_patched && fixed == m_current) return;
    }

    const bool daylight = daylightApplies(m_settings, dimensionId);
    const float strength = dynbright::encoding::effectiveStrength(
        m_settings.adaptive, clockAvailable, daylight,
        brightnessFor(m_settings, dimensionId), m_settings.nightStrength,
        m_settings.fadeSeconds, dayTicks);
    applyLocked(strength);
}

float Controller::currentStrength() const {
    std::lock_guard lock(m_mutex);
    return m_current;
}

void Controller::applyLocked(float strength) {
    using namespace dynbright::encoding;
    // Every value in range is applied, 0 included: 0 is pitch black and 15 is vanilla, so
    // there is no "too dim to be worth patching" any more. Restoring is what disabling is
    // for.
    const float clamped = std::clamp(strength, MinStrength, MaxStrength);
    m_current = clamped;

    const std::uint32_t word = encodeLightWord(lightForStrength(clamped));
    if (m_patched && word == m_currentWord) return;

    if (!m_patched) {
        const std::uint32_t stub[3] = {word, ConvertAndReturn[0], ConvertAndReturn[1]};
        if (dynbright::patch::write(m_target, stub, kPatchSize)) {
            m_patched = true;
            m_currentWord = word;
        }
        return;
    }
    if (dynbright::patch::write(m_target, &word, kWordSize)) m_currentWord = word;
}

void Controller::restoreLocked() {
    if (!m_patched || m_target == nullptr) return;
    if (dynbright::patch::write(m_target, m_original, kPatchSize)) {
        m_patched = false;
        m_currentWord = 0;
        m_current = 0.0f;
    }
}

}  // namespace dynbright::brightness
