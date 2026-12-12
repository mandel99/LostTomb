#define _CRT_SECURE_NO_WARNINGS
#include "pharaoh/runtime/format_unbounded.h"

#include <stdarg.h>
#include <stdio.h>

int pharaoh_format_unbounded(char *destination, const char *format, ...)
{
    int result;
    va_list arguments;

    va_start(arguments, format);
    /* The native CRT formatter prints three exponent digits and writes
       infinities and NaNs as 1.#INF, -1.#IND and 1.#QNAN; the host CRT
       formats the same text with its legacy printf options. */
    result = __stdio_common_vsprintf(_CRT_INTERNAL_LOCAL_PRINTF_OPTIONS |
        _CRT_INTERNAL_PRINTF_LEGACY_VSPRINTF_NULL_TERMINATION |
        _CRT_INTERNAL_PRINTF_LEGACY_MSVCRT_COMPATIBILITY |
        _CRT_INTERNAL_PRINTF_LEGACY_THREE_DIGIT_EXPONENTS,
        destination, (size_t)-1, format, NULL, arguments);
    if (result < 0) result = -1;
    va_end(arguments);
    return result;
}
