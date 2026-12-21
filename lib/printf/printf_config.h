#ifndef PRINTF_CONFIG_H_
#define PRINTF_CONFIG_H_

/* %f / %F -- off: integers only (~1.6 KB). On: ~5.7 KB. */
#ifndef PRINTF_SUPPORT_DECIMAL_SPECIFIERS
#define PRINTF_SUPPORT_DECIMAL_SPECIFIERS        0
#endif

/* %e / %g -- rarely needed on a display */
#ifndef PRINTF_SUPPORT_EXPONENTIAL_SPECIFIERS
#define PRINTF_SUPPORT_EXPONENTIAL_SPECIFIERS    0
#endif

/* Do %f math in float, not double: matches the single-precision FPU */
#ifndef PRINTF_USE_DOUBLE_INTERNALLY
#define PRINTF_USE_DOUBLE_INTERNALLY             0
#endif

/* %lld / %llu -- pulls in 64-bit division helpers from libgcc */
#ifndef PRINTF_SUPPORT_LONG_LONG
#define PRINTF_SUPPORT_LONG_LONG                 0
#endif

/* %n -- writes through a pointer argument; leave off */
#ifndef PRINTF_SUPPORT_WRITEBACK_SPECIFIER
#define PRINTF_SUPPORT_WRITEBACK_SPECIFIER       0
#endif

/* %I8, %I16, %I32, %I64 (Microsoft-style sizes) */
#ifndef PRINTF_SUPPORT_MSVC_STYLE_INTEGER_SPECIFIERS
#define PRINTF_SUPPORT_MSVC_STYLE_INTEGER_SPECIFIERS 0
#endif

#endif /* PRINTF_CONFIG_H_ */