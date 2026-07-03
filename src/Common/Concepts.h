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
#ifndef EVA_COMMON_CONCEPTS_H
#define EVA_COMMON_CONCEPTS_H

#include <concepts>

#include "Common/TypesDef.h"

template <typename... T>
concept OptionalArgument =
    requires(T &&...) { requires(sizeof...(T) == 0 || sizeof...(T) == 1); };

template <typename T>
concept IsEnum = requires(T &&) { requires(std::is_enum_v<T>); };

template <typename T>
concept IsUnsignedIntegerU32OrU64OrU128 = requires(T &&) {
    requires(std::is_same_v<u32, T> || std::is_same_v<u64, T> ||
             std::is_same_v<u128, T>);
};

template <typename T>
concept IsIntegerI32OrI64OrI128 = requires(T &&) {
    requires(std::is_same_v<i32, T> || std::is_same_v<i64, T> ||
             std::is_same_v<i128, T>);
};

template <typename T>
concept IsInteger = requires(T &&) {
    requires(std::is_integral_v<T> || std::is_same_v<u128, T> ||
             std::is_same_v<i128, T>);
};

// is_integer
template <class T>
concept is_integer =
    std::is_integral_v<T> || std::is_same_v<T, i128> || std::is_same_v<T, u128>;

#endif  // end of EVA_COMMON_CONCEPTS_H
