#include "alloc_probe.hpp"

#include <atomic>
#include <cstdlib>
#include <new>

namespace {

std::atomic<bool> g_probe_active{false};
std::atomic<uint64_t> g_probe_count{0};

}  // namespace

#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
#define BOJAGI_SANITIZER_BUILD 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer)
#define BOJAGI_SANITIZER_BUILD 1
#endif
#endif

#if !defined(BOJAGI_SANITIZER_BUILD)

void* operator new(std::size_t sz) {
    if (g_probe_active.load(std::memory_order_relaxed)) {
        g_probe_count.fetch_add(1ULL, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz == 0 ? 1 : sz);
    if (!p) throw std::bad_alloc();
    return p;
}

void* operator new[](std::size_t sz) {
    if (g_probe_active.load(std::memory_order_relaxed)) {
        g_probe_count.fetch_add(1ULL, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz == 0 ? 1 : sz);
    if (!p) throw std::bad_alloc();
    return p;
}

void operator delete(void* p) noexcept {
    std::free(p);
}

void operator delete[](void* p) noexcept {
    std::free(p);
}

void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}

void operator delete[](void* p, std::size_t) noexcept {
    std::free(p);
}

#endif

namespace bojagi {

void alloc_probe_begin() noexcept {
    g_probe_count.store(0ULL, std::memory_order_release);
    g_probe_active.store(true, std::memory_order_release);
}

uint64_t alloc_probe_end() noexcept {
    g_probe_active.store(false, std::memory_order_release);
    return g_probe_count.load(std::memory_order_acquire);
}

bool alloc_probe_supported() noexcept {
#if defined(BOJAGI_SANITIZER_BUILD)
    return false;
#else
    return true;
#endif
}

}  // namespace bojagi
