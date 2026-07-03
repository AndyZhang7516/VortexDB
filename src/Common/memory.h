/**
 * MIT License
 *
 * Copyright (c) 2025 EVA Project
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#pragma once
#ifndef EVA_COMMON_MEMORY_H
#define EVA_COMMON_MEMORY_H

#ifndef USE_JEMALLOC
#define USE_JEMALLOC 0
#endif

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wold-style-cast"

#include <base/defines.h>
#include <stdlib.h>

#include <new>

#include "Common/Concepts.h"
#include "Common/CurrentMemoryTracker.h"
#include "Common/TypesDef.h"

#if USE_JEMALLOC
#include <jemalloc/jemalloc.h>
#endif

#if !USE_JEMALLOC
#include <cstdlib>
#endif

namespace Memory {

inline ALWAYS_INLINE size_t alignToSizeT(std::align_val_t align) noexcept {
    return static_cast<size_t>(align);
}

template <std::same_as<std::align_val_t>... TAlign>
    requires OptionalArgument<TAlign...>
[[nodiscard]] inline ALWAYS_INLINE void *newImpl(std::size_t size,
                                                 TAlign... align) {
    void *ptr = nullptr;
    if constexpr (sizeof...(TAlign) == 1)
        ptr = aligned_alloc(alignToSizeT(align...), size);
    else
        ptr = malloc(size);

    if (likely(ptr != nullptr)) return ptr;

    throw std::bad_alloc{};
}

[[nodiscard]] inline ALWAYS_INLINE void *newNoExcept(
    std::size_t size) noexcept {
    return malloc(size);
}

[[nodiscard]] inline ALWAYS_INLINE void *newNoExcept(
    std::size_t size, std::align_val_t align) noexcept {
    return aligned_alloc(static_cast<size_t>(align), size);
}

inline ALWAYS_INLINE void deleteImpl(void *ptr) noexcept { return free(ptr); }

#if USE_JEMALLOC
template <std::same_as<std::align_val_t>... TAlign>
    requires OptionalArgument<TAlign...>
inline ALWAYS_INLINE void deleteSized(void *ptr, std::size_t size,
                                      TAlign... align) noexcept {
    if (unlikely(ptr == nullptr)) return;

    if constexpr (sizeof...(TAlign) == 1)
        sdallocx(ptr, size, MALLOCX_ALIGN(alignToSizeT(align...)));
    else
        sdallocx(ptr, size, 0);
}
#else
template <std::same_as<std::align_val_t>... TAlign>
    requires OptionalArgument<TAlign...>
inline ALWAYS_INLINE void deleteSized(void *ptr, std::size_t size,
                                      TAlign... align) noexcept {
    free(ptr);
}
#endif

#include <malloc.h>
template <std::same_as<std::align_val_t>... TAlign>
    requires OptionalArgument<TAlign...>
[[nodiscard]] inline ALWAYS_INLINE std::size_t getActualAllocationSize(
    std::size_t size, TAlign... align [[maybe_unused]]) {
    size_t actual_size = size;

#if USE_JEMALLOC
    // The nallocx() function allocates no memory, but it performs the same size
    // computation as the mallocx() function
    // @note mallocx() != malloc(). It's expected they don't differ much in
    // allocation logic.
    if (likely(size != 0)) {
        if constexpr (sizeof...(TAlign) == 1)
            return actual_size =
                       nallocx(size, MALLOCX_ALIGN(alignToSizeT(align...)));
        else
            actual_size = nallocx(size, 0);
    }
#endif
    return size;
}

template <std::same_as<std::align_val_t>... TAlign>
    requires OptionalArgument<TAlign...>
inline ALWAYS_INLINE void trackMemory(std::size_t size, TAlign... align) {
    std::size_t actual_size = getActualAllocationSize(size, align...);
    CurrentMemoryTracker::allocNoThrow(actual_size);
}

template <std::same_as<std::align_val_t>... TAlign>
    requires OptionalArgument<TAlign...>
inline ALWAYS_INLINE void untrackMemory(void *ptr [[maybe_unused]],
                                        std::size_t size [[maybe_unused]],
                                        TAlign... align
                                        [[maybe_unused]]) noexcept {
    try {
#if USE_JEMALLOC
        if (likely(ptr != nullptr)) {
            if constexpr (sizeof...(TAlign) == 1)
                CurrentMemoryTracker::free(
                    sallocx(ptr, MALLOCX_ALIGN(alignToSizeT(align...))));
            else
                CurrentMemoryTracker::free(sallocx(ptr, 0));
        }
#else
        if (size)
            CurrentMemoryTracker::free(size);
        else
            CurrentMemoryTracker::free(malloc_usable_size(ptr));
#endif
    } catch (...) {
    }
}

};  // namespace Memory
#endif  // end of EVA_COMMON_MEMORY_H
#pragma GCC diagnostic pop
