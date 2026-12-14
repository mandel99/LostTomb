#pragma once

/* Native 0x00561A36 variadic formatter. The caller owns a destination buffer
   large enough for the formatted result and its terminating NUL byte. */
int FormatUnbounded(char *destination, const char *format, ...);
