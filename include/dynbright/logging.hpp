#pragma once

// Decisions the log writer makes, kept out of the writer so they can be tested.
// A file that rotates cannot be unit-tested by writing two megabytes; the rule can.

#include <cstddef>
#include <string_view>

namespace dynbright::logging {

// One file, then a new one. Two megabytes is roughly a day of level-3 logging.
inline constexpr std::size_t RotateBytes = 2 * 1024 * 1024;

// How many rotated files stay behind. Enough to compare a run against the one before it.
inline constexpr int KeepFiles = 5;

// 0 off, 1 error, 2 warn, 3 info, 4 debug.
inline constexpr int LevelOff = 0;
inline constexpr int LevelError = 1;
inline constexpr int LevelWarn = 2;
inline constexpr int LevelInfo = 3;
inline constexpr int LevelDebug = 4;

[[nodiscard]] inline bool allowed(int configured, int message) noexcept {
    return configured >= message;
}

[[nodiscard]] inline std::string_view levelName(int level) noexcept {
    switch (level) {
        case LevelError: return "E";
        case LevelWarn: return "W";
        case LevelInfo: return "I";
        case LevelDebug: return "D";
        default: break;
    }
    return "?";
}

// Rotate before the write, not after: a single line must not straddle two files, and a
// file that is already over the limit must not grow further.
[[nodiscard]] inline bool shouldRotate(std::size_t currentBytes, std::size_t incomingBytes,
                                       std::size_t limit = RotateBytes) noexcept {
    if (currentBytes == 0) return false;
    return currentBytes + incomingBytes > limit;
}

}  // namespace dynbright::logging
