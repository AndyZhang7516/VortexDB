////////////////////////////////////////////////////////////////////////////
// 2022/07/12 Created By Andy Zhang
////////////////////////////////////////////////////////////////////////////
#pragma once
#ifndef BASE_PREPROCESSOR_H
#define BASE_PREPROCESSOR_H

/**
 * EVA_ANONYMOUS_VARIABLE(str) introduces an identifier starting with
 * str and ending with a number that varies with the line.
 */
#ifndef EVA_ANONYMOUS_VARIABLE
#define EVA_CONCATENATE_IMPL(s1, s2) s1##s2
#define EVA_CONCATENATE(s1, s2) EVA_CONCATENATE_IMPL(s1, s2)
#ifdef __COUNTER__
// Modular builds build each module with its own preprocessor state, meaning
// `__COUNTER__` no longer provides a unique number across a TU.  Instead of
// calling back to just `__LINE__`, use a mix of `__COUNTER__` and `__LINE__`
// to try provide as much uniqueness as possible.
#define EVA_ANONYMOUS_VARIABLE(str) EVA_CONCATENATE(str, __COUNTER__)
#else
#define EVA_ANONYMOUS_VARIABLE(str) EVA_CONCATENATE(str, __LINE__)
#endif  // end of #ifdef __COUNTER__
#endif  // end of EVA_ANONYMOUS_VARIABLE

#endif  // end of BASE_PREPROCESSOR_H
