#pragma once

// Pure arithmetic: no game state, no allocation. This is the single definition; the
// dynbright.encoding module re-exports it for the rest of the program, and the host
// test includes it directly so the test target needs no module scanning.

#include <algorithm>
#include <bit>
#include <cstdint>

namespace dynbright::encoding {

// The stub the module ships, and the value it returns: 1000.0f.
// The light value the original fullbright stub returned. It is a maximum, not a neutral:
// the patched getter replaces the game's own light rather than adding to it, so this is
// "everything fully lit", not "what the game would have done".
inline constexpr std::uint32_t StockLightWord = 0x52A88F40u;
inline constexpr float StockLight = 1000.0f;

// The scale runs from black to fully lit. 15 is the maximum, 0 is no light at all, and
// every step between is dimmer than the one above it. There is no value that reproduces
// the game's own per-block lighting: that is what disabling the mod gives you.
inline constexpr float MinStrength = 0.0f;
inline constexpr float MaxStrength = 15.0f;
// Night can reach the floor: with 0 available the fade has the whole range to travel.
inline constexpr float MinNightStrength = 0.0f;

inline constexpr std::uint32_t ConvertAndReturn[2] = {0x1E270000u, 0xD65F03C0u};
inline constexpr int TicksPerDay = 24000;
inline constexpr int NightStart = 13000;
inline constexpr int NightEnd = 23000;

// Builds the movz that loads a float bit pattern into w0. A single movz carries 16
// bits shifted by 16, so the low half of the mantissa is dropped.
[[nodiscard]] constexpr std::uint32_t encodeLightWord(float light) noexcept {
    const std::uint32_t bits = std::bit_cast<std::uint32_t>(light) & 0xFFFF0000u;
    return 0x52A00000u | ((bits >> 16) << 5);
}

// Cubic, so the slider lands exactly on the stock word at the top and still has a dim
// enough floor for the fade to be visible.
[[nodiscard]] constexpr float lightForStrength(float strength) noexcept {
    const float t = std::clamp(strength, 0.0f, MaxStrength) / MaxStrength;
    return StockLight * t * t * t;
}

// 0.0 through the day, 1.0 at deep night, linear across both ramps.
[[nodiscard]] constexpr float nightFactor(int dayTicks, int rampTicks) noexcept {
    if (dayTicks < 0) return 0.0f;
    int ticks = dayTicks % TicksPerDay;
    if (ticks < 0) ticks += TicksPerDay;
    if (ticks <= NightStart || ticks >= NightEnd) return 0.0f;
    const int ramp = std::clamp(rampTicks, 0, (NightEnd - NightStart) / 2);
    if (ramp <= 0) return 1.0f;
    if (ticks < NightStart + ramp) {
        return static_cast<float>(ticks - NightStart) / static_cast<float>(ramp);
    }
    if (ticks > NightEnd - ramp) {
        return static_cast<float>(NightEnd - ticks) / static_cast<float>(ramp);
    }
    return 1.0f;
}

// Rounded to the slider's 0.5 step, so a fade rewrites the code page a few dozen times
// instead of once per tick.
[[nodiscard]] constexpr float quantiseStrength(float strength) noexcept {
    return static_cast<float>(static_cast<int>(strength * 2.0f + 0.5f)) * 0.5f;
}

// The brightness to apply. 0 means leave the game alone.
[[nodiscard]] constexpr float effectiveStrength(bool adaptive, bool clockAvailable,
                                                bool daylightApplies, float fallback,
                                                float nightStrength, int rampSeconds,
                                                int dayTicks) noexcept {
    if (!adaptive || !clockAvailable) return fallback;
    if (!daylightApplies) return fallback;
    // Day is the dimension's own value, deep night is the night value, and the ramp runs
    // between them. Day used to return 0 as a "not night" signal, which was harmless while
    // 0 was out of range and became pitch black the moment 0 became a real brightness.
    const float factor = nightFactor(dayTicks, rampSeconds * 20);
    const float day = std::clamp(fallback, MinStrength, MaxStrength);
    const float night = std::clamp(nightStrength, MinNightStrength, MaxStrength);
    return quantiseStrength(day + (night - day) * factor);
}

}  // namespace dynbright::encoding
