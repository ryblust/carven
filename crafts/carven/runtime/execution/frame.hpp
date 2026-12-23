#pragma once

#include <array>
#include <cstddef>
#include <exception>
#include <memory>
#include <new>

namespace carven::runtime::execution::detail {

// Coroutine allocation only supplies the frame size. Keep the existing alignment
// needed by source value carriers, including retained AVX2 vectors.
inline constexpr auto frame_alignment =
    alignof(std::max_align_t) > 32 ? alignof(std::max_align_t) : std::size_t {32};
inline constexpr auto frame_cache_classes = std::size_t {64};
inline constexpr auto frame_cache_limit = std::size_t {256 * 1024};
class FrameCache;

struct FrameCacheState final {
    FrameCache* active = nullptr;
    bool closed = false;
};

inline constinit thread_local FrameCacheState frame_cache_state;

// Live frames own independent heap blocks, never cache-owned slabs. A cold owner
// may outlive its allocating thread or be destroyed on another thread; only free
// blocks belong to the current thread's bounded cache.
class FrameCache final {
    struct FreeFrame final {
        FreeFrame* next;
    };

    std::array<FreeFrame*, frame_cache_classes> first {};
    std::size_t retained_bytes = 0;

public:
    FrameCache() noexcept = default;
    FrameCache(const FrameCache&) = delete;
    auto operator=(const FrameCache&) -> FrameCache& = delete;
    ~FrameCache() noexcept;
    auto take(std::size_t bucket) noexcept -> void*;
    auto release(void* storage, std::size_t bucket) noexcept -> void;
};

inline FrameCache::~FrameCache() noexcept {
    // A static destructor or an allocation observer may run after, or reenter,
    // thread-local destruction. Such calls must use independent heap storage.
    frame_cache_state = {.closed = true};
    for (auto*& head : first) {
        while (head != nullptr) {
            auto* storage = head;
            head = head->next;
            std::destroy_at(storage);
            ::operator delete(storage, std::align_val_t {frame_alignment});
        }
    }
}

inline auto FrameCache::take(std::size_t bucket) noexcept -> void* {
    auto*& head = first[bucket];
    if (head == nullptr) {
        return nullptr;
    }
    auto* storage = head;
    head = head->next;
    retained_bytes -= (bucket + 1) * frame_alignment;
    std::destroy_at(storage);
    return storage;
}

inline auto FrameCache::release(void* storage, std::size_t bucket) noexcept -> void {
    const auto bytes = (bucket + 1) * frame_alignment;
    if (bytes > frame_cache_limit - retained_bytes) {
        ::operator delete(storage, std::align_val_t {frame_alignment});
        return;
    }
    first[bucket] =
        std::construct_at(static_cast<FreeFrame*>(storage), FreeFrame {.next = first[bucket]});
    retained_bytes += bytes;
}

inline auto open_frame_cache() noexcept -> FrameCache* {
    auto& state = frame_cache_state;
    if (state.active != nullptr || state.closed) {
        return state.active;
    }
    static thread_local FrameCache cache;
    state.active = &cache;
    return state.active;
}

inline auto allocate_frame(std::size_t bytes) noexcept -> void* {
    if (bytes <= frame_cache_classes * frame_alignment) {
        const auto bucket = bytes == 0 ? 0 : (bytes - 1) / frame_alignment;
        if (auto* cache = open_frame_cache()) {
            if (auto* storage = cache->take(bucket)) {
                return storage;
            }
        }
        bytes = (bucket + 1) * frame_alignment;
    }
    auto* storage = ::operator new(bytes, std::align_val_t {frame_alignment}, std::nothrow);
    if (storage == nullptr) {
        std::terminate();
    }
    return storage;
}

inline auto release_frame(void* storage, std::size_t bytes) noexcept -> void {
    if (bytes <= frame_cache_classes * frame_alignment) {
        if (auto* cache = open_frame_cache()) {
            const auto bucket = bytes == 0 ? 0 : (bytes - 1) / frame_alignment;
            cache->release(storage, bucket);
            return;
        }
    }
    ::operator delete(storage, std::align_val_t {frame_alignment});
}

} // namespace carven::runtime::execution::detail
