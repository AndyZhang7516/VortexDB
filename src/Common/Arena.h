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
#ifndef EVA_COMMON_ARENA_H
#define EVA_COMMON_ARENA_H

#include "Common/Allocator.h"
#include "Common/Coding.h"
#include "Common/memcpySmall.h"
#include "Common/page.h"
#include "base/defines.h"

#if __has_include(<sanitizer/asan_interface.h>) && defined(ADDRESS_SANITIZER)
#include <sanitizer/asan_interface.h>
#endif

#include <string.h>

#include <algorithm>
#include <boost/noncopyable.hpp>
#include <utility>
#include <memory>
#include <vector>

namespace Memory {
class Arena : private boost::noncopyable {
   private:
    /// Padding allows to use 'memcpySmallAllowReadWriteOverflow15' instead of
    /// 'memcpy'.
    static constexpr size_t pad_right = 15;

    /// Contiguous MemoryChunk of memory and pointer to free space inside it.
    /// Member of single-linked list.
    struct alignas(16) MemoryChunk : private Allocator<false> {
       public:
        using Parent = Allocator<false>;

       public:
        char *mBegin{nullptr};
        char *mPos{nullptr};
        char *mEnd{nullptr};
        MemoryChunk *mPrev{nullptr};

       public:
        MemoryChunk(std::size_t size, MemoryChunk *prev) {
            mBegin = reinterpret_cast<char *>(Parent::alloc(size));
            mPos = mBegin;
            mEnd = mBegin + size - pad_right;
            mPrev = prev;

            ASAN_POISON_MEMORY_REGION(mBegin, size);
        }

        ~MemoryChunk() {
            ASAN_UNPOISON_MEMORY_REGION(mBegin, size());

            Parent::free(mBegin, size());
            delete mPrev;
        }

        std::size_t size() const { return mEnd + pad_right - mBegin; }
        std::size_t remaining() const { return mEnd - mPos; }
    };  // end of strunct MemoryChunk

   private:
    std::size_t mGrowthFactor{0};
    std::size_t mLinearGrowthThreshold{0};

    /// Last contiguous MemoryChunk of memory.
    MemoryChunk *mHead{nullptr};
    std::size_t mSizeInBytes{0};
    std::size_t mPageSize{0};

   public:
    explicit Arena(std::size_t initial_size = 4096,
                   std::size_t growth_factor = 2,
                   std::size_t linear_growth_threshold = 128 * 1024 * 1024)
        : mGrowthFactor(growth_factor),
          mLinearGrowthThreshold(linear_growth_threshold),
          mHead(new MemoryChunk(initial_size, nullptr)),
          mSizeInBytes(mHead->size()),
          mPageSize(static_cast<size_t>(eva::PageSize())) {}

    ~Arena() { delete mHead; }

    Arena(Arena &&rhs)
        : mGrowthFactor(std::exchange(rhs.mGrowthFactor, 0)),
          mLinearGrowthThreshold(std::exchange(rhs.mLinearGrowthThreshold, 0)),
          mHead(std::exchange(rhs.mHead, nullptr)),
          mSizeInBytes(std::exchange(rhs.mSizeInBytes, 0)),
          mPageSize(std::exchange(rhs.mPageSize, 0)) {}

    Arena &operator=(Arena &&rhs) {
        if (this == &rhs) {
            return *this;
        }

        delete mHead;
        mGrowthFactor = std::exchange(rhs.mGrowthFactor, 0);
        mLinearGrowthThreshold = std::exchange(rhs.mLinearGrowthThreshold, 0);
        mHead = std::exchange(rhs.mHead, nullptr);
        mSizeInBytes = std::exchange(rhs.mSizeInBytes, 0);
        mPageSize = std::exchange(rhs.mPageSize, 0);
        return *this;
    }

   public:
    char *alloc(std::size_t size) {
        if (unlikely(mHead->mPos + size > mHead->mEnd)) addMemoryChunk(size);

        char *res = mHead->mPos;
        mHead->mPos += size;

        ASAN_UNPOISON_MEMORY_REGION(res, size + pad_right);
        return res;
    }

    char *alignedAlloc(size_t size, size_t alignment) {
        do {
            void *head_pos = mHead->mPos;
            std::size_t space = mHead->mEnd - mHead->mPos;

            auto *res = static_cast<char *>(
                std::align(alignment, size, head_pos, space));
            if (res) {
                mHead->mPos = static_cast<char *>(head_pos);
                mHead->mPos += size;
                ASAN_UNPOISON_MEMORY_REGION(res, size + pad_right);
                return res;
            }
            addMemoryChunk(size + alignment);

        } while (true);
    }

    void *rollback(std::size_t size) {
        mHead->mPos -= size;
        ASAN_POISON_MEMORY_REGION(mHead->mPos, size + pad_right);
        return mHead->mPos;
    }

    /** Begin or expand a contiguous range of memory.
     * 'range_start' is the start of range. If nullptr, a new range is
     * allocated.
     * If there is no space in the current MemoryChunk to expand the range,
     * the entire range is copied to a new, bigger memory MemoryChunk, and the
     * value of 'range_start' is updated. If the optional 'start_alignment' is
     * specified, the start of range is kept aligned to this value.
     *
     * NOTE This method is usable only for the last allocation made on this
     * Arena. For earlier allocations, see 'realloc' method.
     */
    char *allocContinue(std::size_t additional_bytes, char const *&range_start,
                        size_t start_alignment = 0) {
        /*
         * Allocating zero bytes doesn't make much sense. Also, a zero-sized
         * range might break the invariant that the range begins at least before
         * the current MemoryChunk end.
         */
        // assert_r(additional_bytes > 0, nullptr);

        if (!range_start) {
            // Start a new memory range.
            char *result = start_alignment
                               ? alignedAlloc(additional_bytes, start_alignment)
                               : alloc(additional_bytes);

            range_start = result;
            return result;
        }

        // Extend an existing memory range with 'additional_bytes'.

        // This method only works for extending the last allocation. For lack of
        // original size, check a weaker condition: that 'begin' is at least in
        // the current MemoryChunk.
        // assert_r(range_start >= mHead->mBegin, 0);
        // assert_r(range_start < mHead->mEnd, 0);

        if (mHead->mPos + additional_bytes <= mHead->mEnd) {
            // The new size fits into the last MemoryChunk, so just alloc the
            // additional size. We can alloc without alignment here, because it
            // only applies to the start of the range, and we don't change it.
            return alloc(additional_bytes);
        }

        // New range doesn't fit into this MemoryChunk, will copy to a new one.
        //
        // Note: among other things, this method is used to provide a hack-ish
        // implementation of realloc over Arenas in ArenaAllocators. It wastes a
        // lot of memory -- quadratically so when we reach the linear allocation
        // threshold. This deficiency is intentionally left as is, and should be
        // solved not by complicating this method, but by rethinking the
        // approach to memory management for aggregate function states, so that
        // we can provide a proper realloc().
        const size_t existing_bytes = mHead->mPos - range_start;
        const size_t new_bytes = existing_bytes + additional_bytes;
        const char *old_range = range_start;

        char *new_range = start_alignment
                              ? alignedAlloc(new_bytes, start_alignment)
                              : alloc(new_bytes);

        memcpy(new_range, old_range, existing_bytes);

        range_start = new_range;
        return new_range + existing_bytes;
    }

    /// NOTE Old memory region is wasted.
    char *realloc(const char *old_data, size_t old_size, size_t new_size) {
        char *res = alloc(new_size);
        if (old_data) {
            memcpy(res, old_data, old_size);
            ASAN_POISON_MEMORY_REGION(old_data, old_size);
        }
        return res;
    }

    char *alignedRealloc(const char *old_data, size_t old_size, size_t new_size,
                         size_t alignment) {
        char *res = alignedAlloc(new_size, alignment);
        if (old_data) {
            memcpy(res, old_data, old_size);
            ASAN_POISON_MEMORY_REGION(old_data, old_size);
        }
        return res;
    }

    /// Insert string without alignment.
    const char *insert(const char *data, size_t size) {
        char *res = alloc(size);
        memcpy(res, data, size);
        return res;
    }

    const char *alignedInsert(const char *data, size_t size, size_t alignment) {
        char *res = alignedAlloc(size, alignment);
        memcpy(res, data, size);
        return res;
    }

    /// Size of MemoryChunks in bytes.
    size_t size() const { return mSizeInBytes; }

    /// Bad method, don't use it -- the MemoryChunks are not your business, the
    /// entire purpose of the arena code is to manage them for you, so if you
    /// find yourself having to use this method, probably you're doing something
    /// wrong.
    size_t remainingSpaceInCurrentMemoryChunk() const {
        return mHead->remaining();
    }

   private:
    /// If MemoryChunks size is less than 'linear_growth_threshold', then use
    /// exponential growth, otherwise - linear growth
    ///  (to not allocate too much excessive memory).
    std::size_t nextSize(std::size_t min_next_size) const {
        std::size_t size_after_grow = 0;

        if (mHead->size() < mLinearGrowthThreshold) {
            size_after_grow =
                std::max(min_next_size, mHead->size() * mGrowthFactor);
        } else {
            size_after_grow =
                Coding::IntegerRoundUp(min_next_size, mLinearGrowthThreshold);
        }

        // assert_r(size_after_grow >= min_next_size, 0);
        return Coding::IntegerRoundUp(size_after_grow, mPageSize);
    }

    void NO_INLINE addMemoryChunk(std::size_t min_size) {
        mHead = new MemoryChunk(nextSize(min_size + pad_right), mHead);
        mSizeInBytes += mHead->size();
    }

    friend class ArenaAllocator;
    template <std::size_t>
    friend class AlignedArenaAllocator;

};  // end of class Arena

using ArenaPtr = std::shared_ptr<Arena>;
using Arenas = std::vector<ArenaPtr>;

};  // end of namespace Memory
#endif  // end of EVA_COMMON_ARENA_H
