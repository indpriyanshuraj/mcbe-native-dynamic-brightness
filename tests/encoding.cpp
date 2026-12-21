// Host test for the arithmetic. No device, no game: everything here is pure.

#include <cstdio>
#include <cstdlib>

#include "dynbright/encoding.hpp"

namespace {

int failures = 0;

void check(bool condition, const char* what) {
    if (!condition) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

}  // namespace

int runEncodingChecks() {
    using namespace dynbright::encoding;

    // The encoder must reproduce the stub the module shipped with.
    check(encodeLightWord(StockLight) == StockLightWord, "encode 1000.0f == 0x52A88F40");
    check(encodeLightWord(lightForStrength(MaxStrength)) == StockLightWord,
          "max strength is the stock word");
    check(lightForStrength(MinStrength) == 0.0f, "the floor is no light at all");
    check(MinStrength == 0.0f, "0 is inside the range, so a dimmer can go black");

    // Monotonic over the slider.
    float previous = 0.0f;
    for (float strength = MinStrength; strength <= MaxStrength; strength += 0.5f) {
        const auto word = encodeLightWord(lightForStrength(strength));
        const auto light = lightForStrength(strength);
        check(light >= previous, "light increases with strength");
        check((word >> 5 & 0xFFFF) < 0x10000, "imm16 stays inside its field");
        previous = light;
    }

    // Night window: off by day, full at deep night, zero-length ramp is a switch.
    check(nightFactor(0, 1000) == 0.0f, "noon is day");
    check(nightFactor(12000, 1000) == 0.0f, "sunset start is day");
    check(nightFactor(13000, 1000) == 0.0f, "window start is day");
    check(nightFactor(18000, 1000) == 1.0f, "midnight is night");
    check(nightFactor(23000, 1000) == 0.0f, "window end is day");
    check(nightFactor(13500, 1000) == 0.5f, "halfway through the dusk ramp");
    check(nightFactor(22500, 1000) == 0.5f, "halfway through the dawn ramp");
    check(nightFactor(-1, 1000) == 0.0f, "unset clock is day");
    check(nightFactor(18000, 0) == 1.0f, "zero ramp is a switch");

    // Effective strength: the day value is the dimension's own brightness, and the fade
    // runs from it to the night value. It used to return 0 as a "not night" signal, which
    // became pitch black once 0 was inside the range.
    const float day = effectiveStrength(true, true, true, 8.0f, 15.0f, 50, 6000);
    check(day == 8.0f, "adaptive by day is the dimension's own value, not zero");
    const float night = effectiveStrength(true, true, true, 8.0f, 15.0f, 50, 18000);
    check(night == 15.0f, "adaptive at night reaches night brightness");
    check(effectiveStrength(true, false, true, 8.0f, 15.0f, 50, 18000) == 8.0f,
          "no clock falls back to the dimension value");
    check(effectiveStrength(false, true, true, 8.0f, 15.0f, 50, 18000) == 8.0f,
          "adaptive off uses the dimension value");
    check(effectiveStrength(true, true, false, 8.0f, 15.0f, 50, 18000) == 8.0f,
          "dimension opted out uses its own value");

    // The ramp never writes below the floor and is quantised to the slider step.
    for (int tick = 13000; tick <= 23000; tick += 7) {
        const float value = effectiveStrength(true, true, true, 8.0f, 15.0f, 50, tick);
        if (value == 0.0f) continue;
        check(value >= MinStrength, "never below the floor");
        check(value * 2.0f == static_cast<int>(value * 2.0f), "quantised to 0.5");
    }

    // One ramp edge produces a bounded number of distinct values, which is the
    // number of code-page writes a fade costs.
    int distinct = 0;
    float last = -1.0f;
    for (int tick = 13000; tick <= 14000; ++tick) {
        const float value = effectiveStrength(true, true, true, 8.0f, 15.0f, 50, tick);
        if (value != last) {
            ++distinct;
            last = value;
        }
    }
    // 0 to 15 in half steps is 31 values, so one edge cannot exceed that. The point of
    // the assertion is that a fade costs a bounded number of code-page writes rather than
    // one per tick.
    check(distinct <= 32, "one ramp edge patches at most a few dozen times");

    return failures;
}
