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
#ifndef EVA_COMMON_CODING_H
#define EVA_COMMON_CODING_H

#include <stdio.h>
#include <stdlib.h>

#include <algorithm>
#include <bitset>
#include <cstddef>
#include <cstring>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "Common/TypesDef.h"
#include "base/defines.h"

class Coding {
   public:
    struct Simple8bMode {
        u8 count;
        u8 bits;
    };

    static constexpr u64 kSimple8bMaxValue = (u64{1} << 60U) - 1U;
    static constexpr Simple8bMode kSimple8bModes[16] = {
        {240, 0}, {120, 0}, {60, 1}, {30, 2}, {20, 3}, {15, 4},
        {12, 5},  {10, 6},  {8, 7},  {7, 8},  {6, 10}, {5, 12},
        {4, 15},  {3, 20},  {2, 30}, {1, 60},
    };

    static inline void EncodeFixed32(char *dst, u32 value) {
        u8 *const buffer = reinterpret_cast<u8 *>(dst);
        // Recent clang and gcc optimize this to a single mov / str instruction.
        buffer[0] = static_cast<u8>(value);
        buffer[1] = static_cast<u8>(value >> 8);
        buffer[2] = static_cast<u8>(value >> 16);
        buffer[3] = static_cast<u8>(value >> 24);
    }

    static inline void EncodeFixed64(char *dst, u64 value) {
        u8 *const buffer = reinterpret_cast<u8 *>(dst);

        // Recent clang and gcc optimize this to a single mov / str instruction.
        buffer[0] = static_cast<u8>(value);
        buffer[1] = static_cast<u8>(value >> 8);
        buffer[2] = static_cast<u8>(value >> 16);
        buffer[3] = static_cast<u8>(value >> 24);
        buffer[4] = static_cast<u8>(value >> 32);
        buffer[5] = static_cast<u8>(value >> 40);
        buffer[6] = static_cast<u8>(value >> 48);
        buffer[7] = static_cast<u8>(value >> 56);
    }

    static inline u32 DecodeFixed32(const char *ptr) {
        const u8 *const buffer = reinterpret_cast<const u8 *>(ptr);

        // Recent clang and gcc optimize this to a single mov / ldr instruction.
        return (static_cast<u32>(buffer[0])) |
               (static_cast<u32>(buffer[1]) << 8) |
               (static_cast<u32>(buffer[2]) << 16) |
               (static_cast<u32>(buffer[3]) << 24);
    }

    static inline u64 DecodeFixed64(const char *ptr) {
        const u8 *const buffer = reinterpret_cast<const u8 *>(ptr);

        // Recent clang and gcc optimize this to a single mov / ldr instruction.
        return (static_cast<u64>(buffer[0])) |
               (static_cast<u64>(buffer[1]) << 8) |
               (static_cast<u64>(buffer[2]) << 16) |
               (static_cast<u64>(buffer[3]) << 24) |
               (static_cast<u64>(buffer[4]) << 32) |
               (static_cast<u64>(buffer[5]) << 40) |
               (static_cast<u64>(buffer[6]) << 48) |
               (static_cast<u64>(buffer[7]) << 56);
    }

    template <class T>
    static u16 CSum(T &t) {
        static constexpr bool flag =
            (sizeof(T) > sizeof(u16) && sizeof(T) % sizeof(u16) == 0);
        static_assert(flag);

        constexpr u32 len = sizeof(T);

        u16 *dst = reinterpret_cast<u16 *>(&t);
        return CSum(dst, len);
    }

    static inline u16 CSum(u16 *dst, u32 len) {
        unsigned long sum = 0;

        while (len > 1) {
            sum += (*dst++);
            len -= 2;
        }

        if (len > 0) {
            sum += *(unsigned char *)dst;
        }

        // TODO: this depends on byte order
        while (sum >> 16) sum = (sum & 0xffff) + (sum >> 16);
        return (u16)~sum;
    }

    static inline constexpr u32 IntegerRoundUp(u64 value,
                                               std::size_t dividend) {
        return ((value + dividend - 1) / dividend) * dividend;
    }

    //  For zero argument, result is zero.
    //  For arguments with most significand bit set, result is n.
    //  For other arguments, returns value, rounded up to power of two.
    static inline constexpr u64 RoundUpToPowerOfTwoOrZero(u64 n) {
        // if MSB is set, return n, to avoid return zero
        if (unlikely(n >= 0x8000000000000000ULL)) return n;

        --n;
        n |= n >> 1;
        n |= n >> 2;
        n |= n >> 4;
        n |= n >> 8;
        n |= n >> 16;
        n |= n >> 32;
        ++n;
        return n;
    }

    template <typename T>
    static inline size_t GetLeadingZeroBitsUnsafe(T x) {
        // assert_r(x != 0, 0);

        if constexpr (sizeof(T) <= sizeof(unsigned int)) {
            return __builtin_clz(x);
        } else if constexpr (sizeof(T) <= sizeof(unsigned long int))  /// NOLINT
        {
            return __builtin_clzl(x);
        } else {
            return __builtin_clzll(x);
        }
    }

    /** Returns log2 of number, rounded down.
     * Compiles to single 'bsr' instruction on x86.
     * For zero argument, result is unspecified.
     */
    template <typename T>
    static inline u64 BitScanReverse(T x) {
        return (std::max<std::size_t>(sizeof(T), sizeof(unsigned int))) * 8 -
               1 - GetLeadingZeroBitsUnsafe(x);
    }

    static inline i32 VarintLength(u64 v) {
        i32 len = 1;
        while (v >= 128) {
            v >>= 7;
            len++;
        }
        return len;
    }

    inline static bool GetVarI32(char *&p, const char *limit, i32 *value) {
        u32 vv = 0;
        bool rslt = GetVarU32(p, limit, &vv);
        if (!rslt) return false;
        *value = ZigZagDecode32(vv);
        return true;
    }

    inline static bool GetVarI64(char *&p, const char *limit, i64 *value) {
        u64 vv = 0;
        bool rslt = GetVarU64(p, limit, &vv);
        if (!rslt) return false;
        *value = ZigZagDecode64(vv);
        return true;
    }

    inline static bool GetVarU32(char *&p, const char *limit, u32 *value) {
        const char *ptr = DecodeVarint32Ptr(p, limit, value);
        if (ptr == nullptr) return false;
        p = const_cast<char *>(ptr);
        return true;
    }

    inline static bool GetVarU64(char *&p, const char *limit, u64 *value) {
        const char *ptr = DecodeVarint64Ptr(p, limit, value);
        if (ptr == nullptr) return false;
        p = const_cast<char *>(ptr);
        return true;
    }

    inline static const char *GetVarI32Ptr(const char *p, const char *limit,
                                           i32 *value) {
        u32 vv = 0;
        const char *ptr = DecodeVarint32Ptr(p, limit, &vv);
        if (ptr != nullptr) *value = ZigZagDecode32(vv);
        return ptr;
    }

    inline static const char *GetVarI64Ptr(const char *p, const char *limit,
                                           i64 *value) {
        u64 vv = 0;
        const char *ptr = DecodeVarint64Ptr(p, limit, &vv);
        if (ptr != nullptr) *value = ZigZagDecode64(vv);
        return ptr;
    }

    inline static const char *GetVarU32Ptr(const char *p, const char *limit,
                                           u32 *value) {
        return DecodeVarint32Ptr(p, limit, value);
    }

    inline static const char *GetVarU64(const char *p, const char *limit,
                                        u64 *value) {
        return DecodeVarint64Ptr(p, limit, value);
    }

    static inline char *EncodeVarintI32(char *dst, i32 v) {
        u32 vv = ZigZagEncode32(v);
        return EncodeVarint32(dst, vv);
    }

    static inline char *EncodeVarintI64(char *dst, i64 v) {
        u64 vv = ZigZagEncode64(v);
        return EncodeVarint64(dst, vv);
    }

    template <typename Signed>
    static u64 ZigZagEncode(Signed value) {
        static_assert(std::is_signed_v<Signed>,
                      "ZigZagEncode requires signed input");
        return (static_cast<u64>(value) << 1U) ^ static_cast<u64>(value >> 63U);
    }

    template <typename Signed>
    static Signed ZigZagDecode(u64 value) {
        static_assert(std::is_signed_v<Signed>,
                      "ZigZagDecode requires signed output");
        return static_cast<Signed>((value >> 1U) ^ (~(value & 1U) + 1U));
    }

    static u64 PackSimple8b(const u64* values, std::size_t remaining,
                            std::size_t* consumed) {
        for (u8 selector = 0; selector < 16; ++selector) {
            const auto mode = kSimple8bModes[selector];
            const std::size_t n = mode.count;
            if (n == 0 || n > remaining) {
                continue;
            }

            bool fits = true;
            if (mode.bits == 0) {
                for (std::size_t i = 0; i < n; ++i) {
                    if (values[i] != 0) {
                        fits = false;
                        break;
                    }
                }
                if (!fits) {
                    continue;
                }
                *consumed += n;
                return static_cast<u64>(selector) << 60U;
            }

            const u64 limit = mode.bits == 60 ? std::numeric_limits<u64>::max()
                                              : (u64{1} << mode.bits);
            for (std::size_t i = 0; i < n; ++i) {
                if (values[i] >= limit) {
                    fits = false;
                    break;
                }
            }
            if (!fits) {
                continue;
            }

            u64 word = static_cast<u64>(selector) << 60U;
            for (std::size_t i = 0; i < n; ++i) {
                word |= values[i] << (i * mode.bits);
            }
            *consumed += n;
            return word;
        }

        throw std::invalid_argument("Coding: value exceeds simple8b range");
    }

    static u64 PackSimple8bPartial(const u64* values, std::size_t remaining,
                                   std::size_t* consumed, bool finish) {
        for (u8 selector = 0; selector < 16; ++selector) {
            const auto mode = kSimple8bModes[selector];
            if (mode.count == 0 || mode.count > remaining) {
                continue;
            }
            return PackSimple8b(values, mode.count, consumed);
        }
        if (!finish) {
            *consumed = 0;
            return 0;
        }
        for (u8 selector = 15; selector < 16; --selector) {
            const auto mode = kSimple8bModes[selector];
            const std::size_t n = mode.count;
            if (n == 0 || n > remaining) {
                continue;
            }
            bool fits = true;
            const u64 limit = mode.bits == 60 ? std::numeric_limits<u64>::max()
                                              : (u64{1} << mode.bits);
            for (std::size_t i = 0; i < n; ++i) {
                if (mode.bits == 0 ? values[i] != 0 : values[i] >= limit) {
                    fits = false;
                    break;
                }
            }
            if (!fits) {
                continue;
            }
            u64 word = static_cast<u64>(selector) << 60U;
            if (mode.bits > 0) {
                for (std::size_t i = 0; i < n; ++i) {
                    word |= values[i] << (i * mode.bits);
                }
            }
            *consumed += n;
            return word;
        }
        throw std::invalid_argument("Coding: value exceeds simple8b range");
    }

    static NO_INLINE u128 Pow10(int n) {
        // assert_r(n <= 37 && n >= 0, 0);
        //  max size is 19
        static constexpr int values_size = 19;
        static constexpr u128 values[] = {
            1,
            10,
            100,
            1000,
            10'000,
            100'000,
            1'000'000UL,
            10'000'000UL,
            100'000'000UL,
            1'000'000'000UL,
            10'000'000'000UL,  // 10^10
            100'000'000'000UL,
            1'000'000'000'000UL,
            10'000'000'000'000UL,
            100'000'000'000'000UL,
            1'000'000'000'000'000UL,
            10'000'000'000'000'000UL,
            100'000'000'000'000'000UL,
            1'000'000'000'000'000'000UL,
            10'000'000'000'000'000'000UL  // 10^19
        };

        if (likely(n <= values_size)) {
            return values[n];
        } else {
            i128 v = values[values_size];
            return (v *= values[n - values_size]);
        }
        return 0;
    }

    template <typename T, typename std::enable_if<std::is_integral<T>::value,
                                                  int>::type = 0>
    static NO_INLINE constexpr int PopCount(T x) noexcept {
        return std::bitset<sizeof(T) * 8>(x).count();
    }

    static inline char *EncodeVarint32(char *dst, u32 v) {
        // Operate on characters as unsigneds
        u8 *ptr = reinterpret_cast<u8 *>(dst);
        static const i32 B = 128;
        if (v < (1 << 7)) {
            *(ptr++) = v;
        } else if (v < (1 << 14)) {
            *(ptr++) = v | B;
            *(ptr++) = v >> 7;
        } else if (v < (1 << 21)) {
            *(ptr++) = v | B;
            *(ptr++) = (v >> 7) | B;
            *(ptr++) = v >> 14;
        } else if (v < (1 << 28)) {
            *(ptr++) = v | B;
            *(ptr++) = (v >> 7) | B;
            *(ptr++) = (v >> 14) | B;
            *(ptr++) = v >> 21;
        } else {
            *(ptr++) = v | B;
            *(ptr++) = (v >> 7) | B;
            *(ptr++) = (v >> 14) | B;
            *(ptr++) = (v >> 21) | B;
            *(ptr++) = v >> 28;
        }
        return reinterpret_cast<char *>(ptr);
    }

    static inline char *EncodeVarint64(char *dst, u64 v) {
        static const i32 B = 128;
        u8 *ptr = reinterpret_cast<u8 *>(dst);
        while (v >= B) {
            *(ptr++) = v | B;
            v >>= 7;
        }
        *(ptr++) = static_cast<u8>(v);
        return reinterpret_cast<char *>(ptr);
    }

    static inline u64 HexStringToU64(const char *dst) {
        return strtoull(dst, NULL, 16);
    }

    static inline String U64ToHexString(const u64 vv) {
        std::stringstream ss;
        ss << "0x" << std::hex << vv;
        String str = ss.str();
        return str;
    }

    static inline u64 ZigZagEncode64(i64 n) {
        // Note:  the right-shift must be arithmetic
        return (n << 1) ^ (n >> 63);
    }

    static inline i64 ZigZagDecode64(u64 n) {
        return (n >> 1) ^ -static_cast<i64>(n & 1);
    }

    static inline u32 ZigZagEncode32(i32 n) {
        // Note:  the right-shift must be arithmetic
        return (n << 1) ^ (n >> 31);
    }

    static inline i32 ZigZagDecode32(u32 n) {
        return (n >> 1) ^ -static_cast<i32>(n & 1);
    }

   private:
    inline static const char *DecodeVarint32Ptr(const char *p,
                                                const char *limit, u32 *value) {
        u32 result = 0;
        for (u32 shift = 0; shift <= 28 && p < limit; shift += 7) {
            u32 byte = *(reinterpret_cast<const u8 *>(p));
            p++;
            if (byte & 128) {
                // More bytes are present
                result |= ((byte & 127) << shift);
            } else {
                result |= (byte << shift);
                *value = result;
                return reinterpret_cast<const char *>(p);
            }
        }
        return nullptr;
    }

    inline static const char *DecodeVarint64Ptr(const char *p,
                                                const char *limit, u64 *value) {
        u64 result = 0;
        for (u32 shift = 0; shift <= 63 && p < limit; shift += 7) {
            u64 byte = *(reinterpret_cast<const u8 *>(p));
            p++;
            if (byte & 128) {
                // More bytes are present
                result |= ((byte & 127) << shift);
            } else {
                result |= (byte << shift);
                *value = result;
                return reinterpret_cast<const char *>(p);
            }
        }
        return nullptr;
    }
};
#endif  // end of EVA_COMMON_CODING_H
