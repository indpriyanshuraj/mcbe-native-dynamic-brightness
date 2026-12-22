module;

#include "signatures_gen.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <link.h>
#include <span>
#include <string_view>
#include <vector>

export module dynbright.signatures;

export namespace dynbright::signatures {

// How the active build was decided, and how much it is worth trusting.
enum class Confidence {
    None,        // nothing resolved at all
    Partial,     // some signatures resolved, not all
    Ambiguous,   // more than one build fully resolved; the newest was taken
    Inferred,    // exactly one build fully resolved
    Exact,       // a discriminator identified the build before resolving anything
};

struct Resolution {
    std::string_view id;
    std::uintptr_t address{};
    bool resolved{};
    bool ambiguous{};   // the pattern matched more than one place
    bool verified{};    // the bytes at the address still match the pattern
};

std::string_view activeVersion() noexcept;

// A build whose pattern set was tried and did not fully resolve. Naming these is the whole
// point: when the chosen build is older than the game, this says which set failed and how
// far it got.
struct RejectedSet {
    std::string version;
    std::size_t resolved{};
    std::size_t required{};
};

std::span<const RejectedSet> rejectedSets() noexcept;
Confidence confidence() noexcept;
std::string_view confidenceName() noexcept;
// "discriminator" when the build was identified, "signature-set" when it was inferred.
std::string_view sourceName() noexcept;

std::size_t resolvedCount() noexcept;
bool anyAmbiguous() noexcept;

// An offset from the active set, by "Namespace::name". 0 means not compiled in.
std::size_t offset(std::string_view name) noexcept;

std::uintptr_t lightGetter() noexcept;
std::uintptr_t clock() noexcept;
std::uintptr_t dimensionId() noexcept;
std::uintptr_t normalTick() noexcept;

std::span<const Resolution> report() noexcept;

}  // namespace dynbright::signatures

namespace {

using dynbright::generated::SignatureEntry;
using dynbright::generated::SignatureId;

constexpr std::size_t kCount = static_cast<std::size_t>(SignatureId::Count);
constexpr std::string_view kLibrary = "libminecraftpe.so";
// Two matches are enough to know a pattern is not unique; counting further is waste.
constexpr int kAmbiguousAt = 2;

struct Pattern {
    std::vector<std::uint8_t> bytes;
    std::vector<std::uint8_t> mask;
};

Pattern compile(std::string_view text) {
    Pattern pattern;
    std::size_t index = 0;
    while (index < text.size()) {
        while (index < text.size() && text[index] == ' ') ++index;
        if (index >= text.size()) break;
        const auto end = text.find(' ', index);
        const auto token =
            text.substr(index, end == std::string_view::npos ? text.size() - index : end - index);
        if (token == "?") {
            pattern.bytes.push_back(0);
            pattern.mask.push_back(0);
        } else {
            unsigned value = 0;
            for (const char digit : token) {
                value = (value << 4) | static_cast<unsigned>(digit >= 'A' && digit <= 'F'
                                                                 ? digit - 'A' + 10
                                                                 : digit - '0');
            }
            pattern.bytes.push_back(static_cast<std::uint8_t>(value));
            pattern.mask.push_back(0xFF);
        }
        index = end == std::string_view::npos ? text.size() : end;
    }
    return pattern;
}

bool matchesAt(const Pattern& pattern, const std::uint8_t* at) {
    for (std::size_t i = 0; i < pattern.bytes.size(); ++i) {
        if (pattern.mask[i] != 0 && at[i] != pattern.bytes[i]) return false;
    }
    return true;
}

const std::uint8_t* findIn(const std::uint8_t* begin, const std::uint8_t* end,
                           const Pattern& pattern, int& hits) {
    const auto length = pattern.bytes.size();
    if (length == 0 || static_cast<std::size_t>(end - begin) < length) return nullptr;

    std::size_t lead = 0;
    while (lead < length && pattern.mask[lead] == 0) ++lead;
    if (lead == length) return nullptr;

    const std::uint8_t* last = end - length;
    const std::uint8_t* from = begin;
    const std::uint8_t* first = nullptr;
    while (from <= last) {
        const auto* hayBegin = from + lead;
        const auto* hayEnd = last + lead + 1;
        const auto* hit = static_cast<const std::uint8_t*>(
            std::memchr(hayBegin, pattern.bytes[lead], static_cast<std::size_t>(hayEnd - hayBegin)));
        if (hit == nullptr) break;
        const std::uint8_t* candidate = hit - lead;
        if (matchesAt(pattern, candidate)) {
            if (first == nullptr) first = candidate;
            if (++hits >= kAmbiguousAt) return first;
        }
        from = candidate + 1;
    }
    return first;
}

struct Scan {
    std::uintptr_t match{};   // unanchored; the anchor is applied by the caller
    int hits{};
};

// The pattern pool is the deduplicated catalogue: one slot per distinct pattern, so a
// pattern shared by several builds is compiled once and scanned once. The cache is
// keyed by pool index, which is exactly the pattern, and the result is unanchored.
struct Pool {
    std::vector<Scan> scans;
    std::vector<Pattern> patterns;

    const Scan& at(std::size_t index) {
        if (index >= dynbright::generated::kPatterns.size()) {
            static const Scan empty{};
            return empty;
        }
        while (scans.size() <= index) {
            scans.push_back(Scan{});
            patterns.push_back(Pattern{});
        }
        if (patterns[index].bytes.empty() && scans[index].match == 0 && scans[index].hits == 0) {
            const auto text = dynbright::generated::kPatterns[index];
            patterns[index] = compile(text);
            scan(index);
        }
        return scans[index];
    }

private:
    void scan(std::size_t index);
};

void Pool::scan(std::size_t index) {
    struct Search {
        const Pattern* pattern;
        Scan* scan;
    } state{&patterns[index], &scans[index]};

    dl_iterate_phdr(
        [](dl_phdr_info* info, std::size_t, void* data) {
            auto& search = *static_cast<Search*>(data);
            const std::string_view name = info->dlpi_name != nullptr ? info->dlpi_name : "";
            if (name.find(kLibrary) == std::string_view::npos) return 0;
            for (int segment = 0; segment < info->dlpi_phnum; ++segment) {
                const auto& header = info->dlpi_phdr[segment];
                if (header.p_type != PT_LOAD || (header.p_flags & PF_X) == 0) continue;
                const auto* begin =
                    reinterpret_cast<const std::uint8_t*>(info->dlpi_addr + header.p_vaddr);
                const auto* end = begin + header.p_memsz;
                if (const auto* hit = findIn(begin, end, *search.pattern, search.scan->hits);
                    hit != nullptr) {
                    search.scan->match = reinterpret_cast<std::uintptr_t>(hit);
                    if (search.scan->hits >= kAmbiguousAt) return 1;
                }
            }
            return 0;
        },
        &state);
}

struct Table {
    std::string_view version{};
    std::span<const std::size_t> offsets{};
    std::array<std::uintptr_t, kCount> addresses{};
    std::vector<dynbright::signatures::Resolution> resolutions;
    std::size_t resolved = 0;
    std::size_t required = 0;
    bool ambiguous = false;
    dynbright::signatures::Confidence confidence = dynbright::signatures::Confidence::None;
    bool identified = false;
    std::vector<dynbright::signatures::RejectedSet> rejected;
};

// Resolve one build's required signatures against the pool.
bool resolveSet(Pool& pool, const dynbright::generated::SignatureSet& set, Table& out) {
    out.version = set.version;
    out.offsets = set.offsets;
    out.resolutions.clear();
    out.resolutions.reserve(kCount);
    std::size_t resolved = 0;
    std::size_t required = 0;
    bool ambiguous = false;

    for (const auto& entry : set.entries) {
        // The build has no such signature: it is not required, and it resolves to 0.
        if (entry.pattern == dynbright::generated::kAbsent) {
            out.resolutions.push_back(dynbright::signatures::Resolution{
                dynbright::generated::kNames[static_cast<std::size_t>(entry.id)], 0, false, false,
                false});
            continue;
        }
        ++required;
        const auto& scan = pool.at(entry.pattern);
        auto address = scan.match != 0 ? scan.match + static_cast<std::uintptr_t>(entry.anchor) : 0;

        bool verified = false;
        if (address != 0) {
            verified = matchesAt(pool.patterns[entry.pattern],
                                 reinterpret_cast<const std::uint8_t*>(address));
            if (!verified) address = 0;
        }
        const bool hitAmbiguity = scan.hits >= kAmbiguousAt;
        ambiguous = ambiguous || hitAmbiguity;

        const auto index = static_cast<std::size_t>(entry.id);
        if (index < kCount) out.addresses[index] = address;
        out.resolutions.push_back(dynbright::signatures::Resolution{
            dynbright::generated::kNames[index], address, address != 0, hitAmbiguity, verified});
        if (address != 0) ++resolved;
    }
    out.resolved = resolved;
    out.required = required;
    out.ambiguous = ambiguous;
    return resolved == required && required > 0;
}

Table& table() {
    static Table instance = [] {
        Pool pool;
        Table chosen;
        std::vector<dynbright::signatures::RejectedSet> rejected;

        // Phase one: identification. A build whose discriminators all match uniquely is
        // the build, before a single required signature is looked at.
        const dynbright::generated::SignatureSet* identified = nullptr;
        for (const auto& set : dynbright::generated::kSets) {
            if (set.discriminators.empty()) continue;
            bool all = true;
            for (const auto index : set.discriminators) {
                const auto& scan = pool.at(index);
                if (scan.match == 0 || scan.hits >= kAmbiguousAt) {
                    all = false;
                    break;
                }
            }
            if (all) {
                identified = &set;
                break;
            }
        }

        // Phase two: resolution, only for the identified build when there is one.
        if (identified != nullptr) {
            Table candidate;
            if (resolveSet(pool, *identified, candidate)) {
                candidate.confidence = dynbright::signatures::Confidence::Exact;
                candidate.identified = true;
                return candidate;
            }
        }

        std::size_t fullMatches = 0;
        for (const auto& set : dynbright::generated::kSets) {
            Table candidate;
            if (resolveSet(pool, set, candidate)) {
                ++fullMatches;
                if (chosen.required == 0 || chosen.resolved < chosen.required) chosen = std::move(candidate);
            } else if (candidate.resolved > chosen.resolved) {
                // Kept as a fallback, but the set that failed is worth naming: on a game
                // build newer than the one chosen, the reason is that its patterns no
                // longer match, and that is the whole diagnostic.
                rejected.push_back({std::string(set.version), candidate.resolved,
                                    candidate.required});
                chosen = std::move(candidate);
            }
        }

        chosen.rejected = std::move(rejected);
        if (chosen.required > 0 && chosen.resolved == chosen.required) {
            chosen.confidence = fullMatches > 1 ? dynbright::signatures::Confidence::Ambiguous
                                                : dynbright::signatures::Confidence::Inferred;
        } else if (chosen.resolved > 0) {
            chosen.confidence = dynbright::signatures::Confidence::Partial;
        } else {
            chosen.confidence = dynbright::signatures::Confidence::None;
        }
        return chosen;
    }();
    return instance;
}

std::uintptr_t addressOf(SignatureId id) noexcept {
    const auto index = static_cast<std::size_t>(id);
    if (index >= kCount) return 0;
    return table().addresses[index];
}

}  // namespace

namespace dynbright::signatures {

std::string_view activeVersion() noexcept { return table().version; }
Confidence confidence() noexcept { return table().confidence; }

std::string_view confidenceName() noexcept {
    switch (table().confidence) {
        case Confidence::Exact: return "exact";
        case Confidence::Inferred: return "inferred";
        // A set can cover several builds, so this is a range rather than an uncertainty.
        // "ambiguous" read as an error, which it never was.
        case Confidence::Ambiguous: return "range";
        case Confidence::Partial: return "partial";
        case Confidence::None: break;
    }
    return "none";
}

std::string_view sourceName() noexcept {
    return table().identified ? "discriminator" : "signature-set";
}

std::size_t resolvedCount() noexcept { return table().resolved; }
bool anyAmbiguous() noexcept { return table().ambiguous; }

std::size_t offset(std::string_view name) noexcept {
    const auto& names = dynbright::generated::kOffsetNames;
    const auto offsets = table().offsets;
    for (std::size_t index = 0; index < names.size() && index < offsets.size(); ++index) {
        if (names[index] == name) return offsets[index];
    }
    return 0;
}

std::uintptr_t lightGetter() noexcept { return addressOf(SignatureId::Fullbright); }
std::uintptr_t clock() noexcept { return addressOf(SignatureId::Time); }
std::uintptr_t dimensionId() noexcept { return addressOf(SignatureId::BlockSourceGetDimensionId); }
std::uintptr_t normalTick() noexcept { return addressOf(SignatureId::NormalTick); }
std::span<const Resolution> report() noexcept { return table().resolutions; }
std::span<const RejectedSet> rejectedSets() noexcept { return table().rejected; }

}  // namespace dynbright::signatures
