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
#ifndef EVA_COMMON_TYPES_DEF_H
#define EVA_COMMON_TYPES_DEF_H

#include <base/wide_integer.h>
#include <base/wide_integer_impl.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;
// using i128 = wide::integer<128, signed>;
using i128 = __int128_t;
using i256 = wide::integer<256, signed>;

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

// using u128 = wide::integer<128, unsigned>;
using u128 = __uint128_t;
using u256 = wide::integer<256, unsigned>;

using d32 = float;
using d64 = double;
using d128 = long double;

using String = std::string;
using StringRef = std::string_view;
template <typename T>
using Optional = std::optional<T>;
using SequenceNumber = u64;

#define I8_MIN std::numeric_limits<i8>::min()
#define I16_MIN std::numeric_limits<i16>::min()
#define I32_MIN std::numeric_limits<i32>::min()
#define I64_MIN std::numeric_limits<i64>::min()
// #define I128_MIN  std::numeric_limits<i128>::min()
#define I256_MIN std::numeric_limits<i256>::min()

#define I8_MAX std::numeric_limits<i8>::max()
#define I16_MAX std::numeric_limits<i16>::max()
#define I32_MAX std::numeric_limits<i32>::max()
#define I64_MAX std::numeric_limits<i64>::max()
#define I256_MAX std::numeric_limits<i256>::max()

#define U8_MIN std::numeric_limits<u8>::min()
#define U16_MIN std::numeric_limits<u16>::min()
#define U32_MIN std::numeric_limits<u32>::min()
#define U64_MIN std::numeric_limits<u64>::min()
#define U256_MIN std::numeric_limits<u256>::min()

#define U8_MAX std::numeric_limits<u8>::max()
#define U16_MAX std::numeric_limits<u16>::max()
#define U32_MAX std::numeric_limits<u32>::max()
#define U64_MAX std::numeric_limits<u64>::max()
#define U256_MAX std::numeric_limits<u256>::max()

#define U128_MAX __uint128_t(u128(-1L))
#define I128_MAX (U128_MAX) >> 1
#define I128_MIN -(I128_MAX) - 1

#define INVALID_INDEX U32_MAX
#define INVALID_OFFSET U32_MAX

#endif  // end of EVA_COMMON_TYPESDEF_H
