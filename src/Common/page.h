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

#ifndef EVA_COMMON_PAGE_H
#define EVA_COMMON_PAGE_H
#include <unistd.h>  // for sysconf

#include "Common/TypesDef.h"

namespace eva {

enum class AccessMode { kRead, kWrite };

static inline u32 PageSize() {
    static const u32 kPageSize = [] { return sysconf(_SC_PAGE_SIZE); }();
    return kPageSize;
}

static inline u32 MakeOffsetPageAligned(u32 offset) noexcept {
    const u32 kPageSize = PageSize();
    return offset / kPageSize * kPageSize;
}

}  // namespace eva

#endif