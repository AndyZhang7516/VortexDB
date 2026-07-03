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
#ifndef EVA_COMMON_ARENA_WITH_FREE_LISTS_H
#define EVA_COMMON_ARENA_WITH_FREE_LISTS_H

#include <mutex>

#include "Common/Arena.h"
#include "Common/Coding.h"

namespace Memory {

/** Unlike Arena, allows you to release (for later re-use)
 *  previously allocated (not necessarily just recently) chunks of memory.
 * For this, the requested size is rounded up to the power of two
 *  (or up to 8, if less, or using memory allocation outside Arena if the size
 * is greater than 65536). When freeing memory, for each size (14 options in
 * all: 8, 16 ... 65536), a single-linked list of free blocks is kept track.
 * When allocating, we take the head of the list of free blocks,
 *  or, if the list is empty - allocate a new block using Arena.
 */
class ArenaWithFreeLists : private Allocator<false>,
                           private boost::noncopyable {
   private:
    /// If the block is free, then the pointer to the next free block is stored
    /// at its beginning, or nullptr, if there are no more free blocks. If the
    /// block is used, then some data is stored in it.
    union Block {
        Block *mNext;
        char mData[0];
    };

    /// The maximum size of a piece of memory that is allocated with Arena.
    /// Otherwise, we use Allocator directly.
    static constexpr std::size_t max_fixed_block_size = 65536;

    /// Get the index in the freelist array for the specified size.
    static std::size_t findFreeListIndex(const std::size_t size) {
        u64 vv = Coding::BitScanReverse((size - 1));
        return size <= 8 ? 2 : vv;
    }

    /// Arena is used to allocate blocks that are not too large.
    Arena mPool;

    /// Lists of free blocks. Each element points to the head of the
    /// corresponding list, or is nullptr. The first two elements are not used,
    /// but are intended to simplify arithmetic.
    Block *mFreeLists[16]{};

   public:
    explicit ArenaWithFreeLists(
        const std::size_t initial_size = 4096,
        const std::size_t growth_factor = 2,
        const std::size_t linear_growth_threshold = 128 * 1024 * 1024)
        : mPool{initial_size, growth_factor, linear_growth_threshold} {}

    char *alloc(const std::size_t size) {
        if (size > max_fixed_block_size)
            return static_cast<char *>(Allocator<false>::alloc(size));

        /// find list of required size
        const auto list_idx = findFreeListIndex(size);

        /// If there is a free block.
        if (auto &free_block_ptr = mFreeLists[list_idx]) {
            auto *const res = free_block_ptr->mData;
            free_block_ptr = free_block_ptr->mNext;
            return res;
        }

        /// no block of corresponding size, allocate a new one
        return mPool.alloc(1ULL << (list_idx + 1));
    }

    void free(char *ptr, const std::size_t size) {
        if (size > max_fixed_block_size)
            return Allocator<false>::free(ptr, size);

        /// find list of required size
        const auto list_idx = findFreeListIndex(size);

        /// Insert the released block into the head of the list.
        auto &free_block_ptr = mFreeLists[list_idx];
        auto *const old_head = free_block_ptr;
        free_block_ptr = reinterpret_cast<Block *>(ptr);
        free_block_ptr->mNext = old_head;
    }

    /// Size of the allocated mPool in bytes
    std::size_t size() const { return mPool.size(); }
};

class SynchronizedArenaWithFreeLists : private ArenaWithFreeLists {
   private:
    mutable std::mutex mLock;

   public:
    explicit SynchronizedArenaWithFreeLists(
        const std::size_t initial_size = 4096,
        const std::size_t growth_factor = 2,
        const std::size_t linear_growth_threshold = 128 * 1024 * 1024)
        : ArenaWithFreeLists{initial_size, growth_factor,
                             linear_growth_threshold} {}

    char *alloc(const std::size_t size) {
        std::lock_guard g(mLock);
        return ArenaWithFreeLists::alloc(size);
    }

    void free(char *ptr, const std::size_t size) {
        std::lock_guard g(mLock);
        return ArenaWithFreeLists::free(ptr, size);
    }

    /// Size of the allocated mPool in bytes
    std::size_t size() const {
        std::lock_guard g(mLock);
        return ArenaWithFreeLists::size();
    }
};

};  // end of namespace Memory
#endif
