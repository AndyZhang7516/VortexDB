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

#ifndef EVA_COMMON_MEMCPY_SMALL_H
#define EVA_COMMON_MEMCPY_SMALL_H
#include <string.h>

#ifdef __SSE2__
#include <emmintrin.h>

/** memcpy function could work suboptimal if all the following conditions are
 * met:
 * 1. Size of memory region is relatively small (approximately, under 50 bytes).
 * 2. Size of memory region is not known at compile-time.
 *
 * In that case, memcpy works suboptimal by following reasons:
 * 1. Function is not inlined.
 * 2. Much time/instructions are spend to process "tails" of data.
 *
 * There are cases when function could be implemented in more optimal way, with
 * help of some assumptions. One of that assumptions - ability to read and write
 * some number of bytes after end of passed memory regions. Under that
 * assumption, it is possible not to implement difficult code to process tails
 * of data and do copy always by big chunks.
 *
 * This case is typical, for example, when many small pieces of data are
 * gathered to single contiguous piece of memory in a loop.
 * - because each next copy will overwrite excessive data after previous copy.
 *
 * Assumption that size of memory region is small enough allows us to not unroll
 * the loop. This is slower, when size of memory is actually big.
 *
 * Use with caution.
 */

namespace detail {
inline void memcpySmallAllowReadWriteOverflow15Impl(char *__restrict dst,
                                                    const char *__restrict src,
                                                    ssize_t n) {
    while (n > 0) {
        _mm_storeu_si128(
            reinterpret_cast<__m128i *>(dst),
            _mm_loadu_si128(reinterpret_cast<const __m128i *>(src)));

        dst += 16;
        src += 16;
        n -= 16;
    }
}
}  // namespace detail

/** Works under assumption, that it's possible to read up to 15 excessive bytes
 * after end of 'src' region and to write any garbage into up to 15 bytes after
 * end of 'dst' region.
 */
inline void memcpySmallAllowReadWriteOverflow15(void *__restrict dst,
                                                const void *__restrict src,
                                                size_t n) {
    detail::memcpySmallAllowReadWriteOverflow15Impl(
        reinterpret_cast<char *>(dst), reinterpret_cast<const char *>(src), n);
}

/** NOTE There was also a function, that assumes, that you could read any bytes
 * inside same memory page of src. This function was unused, and also it
 * requires special handling for Valgrind and ASan.
 */

#else  /// Implementation for other platforms.

inline void memcpySmallAllowReadWriteOverflow15(void *__restrict dst,
                                                const void *__restrict src,
                                                size_t n) {
    memcpy(dst, src, n);
}

#endif

#endif
