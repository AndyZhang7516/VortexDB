#ifndef EVA_BASE_EXPORT_H_
#define EVA_BASE_EXPORT_H_

#if !defined(EVA_EXPORT)

#if defined(EVA_SHARED_LIBRARY)
#if defined(_WIN32)

#if defined(EVA_COMPILE_LIBRARY)
#define EVA_EXPORT __declspec(dllexport)
#else
#define EVA_EXPORT __declspec(dllimport)
#endif  // defined(EVA_COMPILE_LIBRARY)

#else  // defined(_WIN32)
#if defined(EVA_COMPILE_LIBRARY)
#define EVA_EXPORT __attribute__((visibility("default")))
#else
#define EVA_EXPORT
#endif
#endif  // defined(_WIN32)

#else  // defined(EVA_SHARED_LIBRARY)
#define EVA_EXPORT
#endif

#endif  // !defined(EVA_EXPORT)

#endif  // EVA_BASE_EXPORT_H_
