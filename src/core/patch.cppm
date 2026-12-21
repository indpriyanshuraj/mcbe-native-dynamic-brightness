module;

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>

export module dynbright.patch;

export namespace dynbright::patch {

// Writes into a live code page and flushes the instruction cache. The caller is
// responsible for serialising calls: this is not reentrant.
bool write(void* target, const void* data, std::size_t size) noexcept;

}  // namespace dynbright::patch

namespace {

std::uintptr_t pageBase(void* target) noexcept {
    const long pageSize = ::sysconf(_SC_PAGESIZE);
    if (pageSize <= 0) return 0;
    const auto address = reinterpret_cast<std::uintptr_t>(target);
    return address & ~static_cast<std::uintptr_t>(pageSize - 1);
}

}  // namespace

namespace dynbright::patch {

bool write(void* target, const void* data, std::size_t size) noexcept {
    if (target == nullptr || data == nullptr || size == 0) return false;
    const auto base = pageBase(target);
    if (base == 0) return false;
    const auto pageSize = static_cast<std::size_t>(::sysconf(_SC_PAGESIZE));
    const auto span = (reinterpret_cast<std::uintptr_t>(target) - base) + size;
    const auto rounded = ((span + pageSize - 1) / pageSize) * pageSize;

    if (::mprotect(reinterpret_cast<void*>(base), rounded, PROT_READ | PROT_WRITE | PROT_EXEC) != 0) {
        return false;
    }
    std::memcpy(target, data, size);
    __builtin___clear_cache(static_cast<char*>(target), static_cast<char*>(target) + size);
    // Left writable if this fails, which is a real hazard rather than a cosmetic one, so
    // the caller is told instead of it passing silently.
    if (::mprotect(reinterpret_cast<void*>(base), rounded, PROT_READ | PROT_EXEC) != 0) {
        return false;
    }
    return true;
}

}  // namespace dynbright::patch
