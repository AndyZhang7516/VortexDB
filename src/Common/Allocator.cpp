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
#include "Common/Allocator.h"

/** Keep definition of this constant in cpp file; otherwise its value
 * is inlined into allocator code making it impossible to override it
 * in third-party code.
 *
 * Note: extern may seem redundant, but is actually needed due to bug in GCC.
 * See also: https://gcc.gnu.org/legacy-ml/gcc-help/2017-12/msg00021.html
 */
#ifdef NDEBUG
__attribute__((__weak__)) extern const size_t MMAP_THRESHOLD =
    64 * (1ULL << 20);
#else
/**
 * In debug build, use small mmap threshold to reproduce more memory
 * stomping bugs. Along with ASLR it will hopefully detect more issues than
 * ASan. The program may fail due to the limit on number of memory mappings.
 *
 * Not too small to avoid too quick exhaust of memory mappings.
 */
__attribute__((__weak__)) extern const size_t MMAP_THRESHOLD = 16384;
#endif

namespace Memory {
template class Allocator<false, false>;
template class Allocator<true, false>;
template class Allocator<false, true>;
template class Allocator<true, true>;
};  // end of namespace Memory
