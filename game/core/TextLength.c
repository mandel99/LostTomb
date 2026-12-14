#include "core/TextLength.h"

enum {
    TextLengthScanLimit = 10000
};

/* 004cc000 counts through the first NUL or 10,000 non-NUL bytes. */
int32_t TextLength(const char *text)
{
    int32_t length = 0;
    int32_t remaining = TextLengthScanLimit;

    do {
        if (*text == '\0') {
            return length;
        }

        ++text;
        ++length;
        --remaining;
    } while (remaining > 0);

    return length;
}
