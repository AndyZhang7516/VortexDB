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

#ifndef EVA_COMMON_ALLOCATOR_H
#define EVA_COMMON_ALLOCATOR_H
#include <stdlib.h>
#include <string.h>

#include <exception>
#include <algorithm>
#include <stdexcept>

#include "Common/Allocator_fwd.h"
#include "Common/CurrentMemoryTracker.h"
#include "Common/page.h"
#include "base/mremap.h"

extern const size_t MMAP_THRESHOLD;
static constexpr size_t MALLOC_MIN_ALIGNMENT = 8;

/** Responsible for allocating / freeing memory. Used, for example, in Arena.
 * Also used in hash tables.
 * The interface is different from std::allocator
 * - the presence of the method realloc, which for large chunks of memory uses
 * mremap;
 * - passing the size into the `free` method;
 * - by the presence of the `alignment` argument;
 * - the possibility of zeroing memory (used in hash tables);
 * - random hint address for mmap
 * - mmap_threshold for using mmap less or more
 */

namespace Memory {

template <bool clear_memory_, bool mmap_populate>
class Allocator {
   public:
    // Allocate memory range
    void *alloc(std::size_t size, std::size_t alignment = 0) {
        checkSize(size);
        CurrentMemoryTracker::alloc(size);
        return allocNoTrack(size, alignment);
    }

    // Free memory range
    void free(void *buf, std::size_t size) {
        try {
            checkSize(size);
            freeNoTrack(buf, size);
            CurrentMemoryTracker::free(size);
        } catch (...) {
            throw;
        }
    }

    void *realloc(void *buf, std::size_t old_size, std::size_t new_size,
                  std::size_t alignment = 0) {
        checkSize(new_size);

        if (old_size == new_size) {
            /// nothiong to do
            /// BTW, it's not possible to change alignment while doing realloc
        } else if (old_size < MMAP_THRESHOLD && new_size < MMAP_THRESHOLD &&
                   alignment <= MALLOC_MIN_ALIGNMENT) {
            /// Resize malloc'd memory region with no special alignment
            /// requirement
            CurrentMemoryTracker::realloc(old_size, new_size);

            void *new_buf = ::realloc(buf, new_size);
            if (nullptr == new_buf) {
                throw std::runtime_error(
                    "Allocator: Cannot realloc from {} to {}");
            }

            buf = new_buf;

            if constexpr (clear_memory)
                if (new_size > old_size)
                    memset(reinterpret_cast<char *>(buf) + old_size, 0,
                           new_size - old_size);
        } else if (old_size >= MMAP_THRESHOLD && new_size >= MMAP_THRESHOLD) {
            CurrentMemoryTracker::realloc(old_size, new_size);
            buf = eva_mremap(buf, old_size, new_size, MREMAP_MAYMOVE,
                             PROT_READ | PROT_WRITE, mmap_flags, -1 /*fd*/,
                             0 /*offset*/);

            if (MAP_FAILED == buf) {
                throw std::runtime_error("Allocator: Cannot mmap {}.");
            }

            /// No need for zero-fill, because mmap guarantees it.
        } else if (new_size < MMAP_THRESHOLD) {
            CurrentMemoryTracker::realloc(old_size, new_size);
            void *new_buf = allocNoTrack(new_size, alignment);
            memcpy(new_buf, buf, std::min(old_size, new_size));

            freeNoTrack(buf, old_size);
            buf = new_buf;
        } else {
            /// Big allocs that requires a copy. MemoryTracker is called inside
            /// 'alloc', 'free' methods.

            void *new_buf = alloc(new_size, alignment);
            memcpy(new_buf, buf, std::min(old_size, new_size));
            free(buf, old_size);
            buf = new_buf;
        }

        return buf;
    }

   protected:
    static constexpr size_t getStackThreshold() { return 0; }

    static constexpr bool clear_memory = clear_memory_;
    static constexpr int mmap_flags =
        MAP_PRIVATE | MAP_ANONYMOUS | (mmap_populate ? MAP_POPULATE : 0);

   private:
    void *allocNoTrack(std::size_t size, std::size_t alignment) {
        void *buf = nullptr;
        std::size_t mmap_min_alignment = eva::PageSize();

        if (size >= MMAP_THRESHOLD) {
            if (alignment > mmap_min_alignment) {
                throw std::runtime_error(
                    "Too large alignment {}: more than page size when "
                    "allocating {}.");
            }

            buf = mmap(nullptr /*addr*/, size, PROT_READ | PROT_WRITE,
                       mmap_flags, -1 /*fd*/, 0 /*offset*/);
            if (MAP_FAILED == buf) {
                throw std::runtime_error("Allocator: Cannot mmap {}.");
            }
        } else {
            if (alignment <= MALLOC_MIN_ALIGNMENT) {
                if constexpr (clear_memory)
                    buf = ::calloc(size, 1);
                else
                    buf = ::malloc(size);

                if (nullptr == buf) {
                    throw std::runtime_error("Allocator: Cannot malloc {}.");
                }
            } else {
                buf = nullptr;
                int res = posix_memalign(&buf, alignment, size);
                if (0 != res) {
                    throw std::runtime_error(
                        "Cannot allocate memory (posix_memalign) {}.");
                }

                if constexpr (clear_memory) {
                    memset(buf, 0, size);
                }
            }
        }
        return buf;
    }

    void freeNoTrack(void *buf, std::size_t size) {
        if (size >= MMAP_THRESHOLD) {
            if (0 != munmap(buf, size)) {
                throw std::runtime_error("Allocator: Cannot munmap.");
            }
        } else {
            ::free(buf);
        }
    }

    void checkSize(std::size_t size) {
        /// More obvious exception in case of possible overflow (instead of just
        /// "Cannot mmap").
        if (size >= 0x8000000000000000ULL) {
            throw std::bad_alloc();
        }
    }
};

/** Allocator with optimization to place small memory ranges in automatic
 * memory.
 */
template <typename Base, std::size_t _initial_bytes, std::size_t Alignment>
class AllocatorWithStackMemory : private Base {
   private:
    alignas(Alignment) char stack_memory[_initial_bytes];

   public:
    static constexpr std::size_t initial_bytes = _initial_bytes;

    /// Do not use boost::noncopyable to avoid the warning about direct base
    /// being inaccessible due to ambiguity, when derived classes are also
    /// noncopiable (-Winaccessible-base).
    AllocatorWithStackMemory(const AllocatorWithStackMemory &) = delete;
    AllocatorWithStackMemory &operator=(const AllocatorWithStackMemory &) =
        delete;
    AllocatorWithStackMemory() = default;
    ~AllocatorWithStackMemory() = default;

    void *alloc(std::size_t size) {
        if (size <= initial_bytes) {
            if constexpr (Base::clear_memory)
                memset(stack_memory, 0, initial_bytes);
            return stack_memory;
        }

        return Base::alloc(size, Alignment);
    }

    void free(void *buf, std::size_t size) {
        if (size > initial_bytes) Base::free(buf, size);
    }

    void *realloc(void *buf, std::size_t old_size, std::size_t new_size) {
        if (new_size <= initial_bytes) return buf;

        if (old_size > initial_bytes) {
            return Base::realloc(buf, old_size, new_size, Alignment);
        }

        void *new_buf = Base::alloc(new_size, Alignment);
        memcpy(new_buf, buf, old_size);
        return new_buf;
    }

   protected:
    static constexpr std::size_t getStackThreshold() { return initial_bytes; }
};

template <typename Alloc>
class AllocatorHolder : Alloc {
   public:
    AllocatorHolder() = default;
    AllocatorHolder(const Alloc &A) : Alloc(A) {}
    AllocatorHolder(Alloc &&A) : Alloc(static_cast<Alloc &&>(A)) {}
    Alloc &getAllocator() { return *this; }
    const Alloc &getAllocator() const { return *this; }
};

template <typename Alloc>
class AllocatorHolder<Alloc &> {
    Alloc &A;

   public:
    AllocatorHolder(Alloc &A) : A(A) {}
    Alloc &getAllocator() { return A; }
    const Alloc &getAllocator() const { return A; }
};

template <typename TAllocator>
constexpr size_t allocatorInitialBytes = 0;

template <typename Base, size_t initial_bytes, size_t Alignment>
constexpr size_t allocatorInitialBytes<
    AllocatorWithStackMemory<Base, initial_bytes, Alignment>> = initial_bytes;

/// Prevent implicit template instantiation of Allocator

extern template class Allocator<false, false>;
extern template class Allocator<true, false>;
extern template class Allocator<false, true>;
extern template class Allocator<true, true>;

};  // end of namespace Memory

#endif
