#pragma once

// __has_feature supported only by clang.
//
// But libcxx/libcxxabi overrides it to 0,
// thus the checks for __has_feature will be wrong.
//
// NOTE:
// - __has_feature cannot be simply undefined,
//   since this will be broken if some C++ header will be included after
//   including <base/defines.h>
// - it should not have fallback to 0,
//   since this may create false-positive detection (common problem)
#if defined(__clang__) && defined(__has_feature)
#define ch_has_feature __has_feature
#endif

#if !defined(likely)
#define likely(x) (__builtin_expect(!!(x), 1))
#endif
#if !defined(unlikely)
#define unlikely(x) (__builtin_expect(!!(x), 0))
#endif

// Count trailing zeros - wraps __builtin_ctzll
#if !defined(eva_ctzll)
#define eva_ctzll(x) (__builtin_ctzll(x))
#endif

// Count leading zeros - wraps __builtin_clzll
#if !defined(eva_clzll)
#define eva_clzll(x) (__builtin_clzll(x))
#endif

// Population count (number of set bits) - wraps __builtin_popcountll
#if !defined(eva_popcountll)
#define eva_popcountll(x) (__builtin_popcountll(x))
#endif

#if (defined(__cplusplus) && __cplusplus >= 201703L)
#ifndef FALLTHROUGH_INTENDED
#define FALLTHROUGH_INTENDED [[fallthrough]]
#endif
#else
#ifndef FALLTHROUGH_INTENDED
#define FALLTHROUGH_INTENDED \
    do {                     \
    } while (0)
#endif
#endif

#if !__has_include(<sanitizer/asan_interface.h>) || !defined(ADDRESS_SANITIZER)
#define ASAN_UNPOISON_MEMORY_REGION(a, b)
#define ASAN_POISON_MEMORY_REGION(a, b)
#endif

// more aliases:
// https://mailman.videolan.org/pipermail/x264-devel/2014-May/010660.html
// #define ALWAYS_INLINE __attribute__((__always_inline__))
#define ALWAYS_INLINE
#define NO_INLINE __attribute__((__noinline__))
#define MAY_ALIAS __attribute__((__may_alias__))

#if !defined(CACHELINE_SIZE)
#define CACHELINE_SIZE 64
#endif

#if !defined(CACHELINE_ALIGN)
#define CACHELINE_ALIGN(n) alignas(n)
#endif

#if !defined(CACHELINE_ALIGN_DEFAULT)
#define CACHELINE_ALIGN_DEFAULT CACHELINE_ALIGN(CACHELINE_SIZE)
#endif

// Struct: CachelineAligned
// Due to prefetch, we typically do 2x cacheline for the alignment
template <typename T>
struct CACHELINE_ALIGN(2 * CACHELINE_SIZE) CachelineAligned {
    T data_;
};

#if __has_include(<fcntl.h>)
#include <fcntl.h>
#if defined(F_OFD_SET)
#define ENA_HAS_FILE_LOC 1
#endif
#endif
