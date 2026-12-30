#ifndef LOADER_KEYWORD_H
#define LOADER_KEYWORD_H

#ifdef __cplusplus
extern "C" {
#endif


#ifdef __cplusplus
#   define restrict __restrict
#endif


#define LOADER_KEYWORD_CONCAT_(a, b) a##b
#define LOADER_KEYWORD_CONCAT(a, b)  LOADER_KEYWORD_CONCAT_(a, b)

#if defined(__cplusplus) && __cplusplus >= 201103L
/* static_assert is a keyword */
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
/* static_assert is a keyword */
#elif !defined(__cplusplus) && defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#   define static_assert(cond, msg) _Static_assert(cond, msg)
#else
#   define static_assert(cond, msg) \
        typedef char LOADER_KEYWORD_CONCAT(static_assertion_, __LINE__)[(cond) ? 1 : -1] __attribute__((unused))
#endif


#ifdef __cplusplus
}
#endif

#endif
