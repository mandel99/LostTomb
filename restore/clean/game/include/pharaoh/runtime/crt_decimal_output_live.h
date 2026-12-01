#ifndef PHARAOH_CRT_DECIMAL_OUTPUT_LIVE_H
#define PHARAOH_CRT_DECIMAL_OUTPUT_LIVE_H
#include <stddef.h>
#include <stdint.h>
typedef struct PharaohCrtDecimalOutputLive {
    int16_t decimal_exponent;
    uint8_t sign, count;
    char digits[22]; /* max 21 retained digits, plus guard digit/NUL */
} PharaohCrtDecimalOutputLive;
_Static_assert(offsetof(PharaohCrtDecimalOutputLive,digits)==4 && sizeof(PharaohCrtDecimalOutputLive)==26,"decimal output layout");
typedef struct PharaohCrtDecimalScaleLive {
    void *user_data;
    void (*scale)(void *user_data,uint32_t words[3],int32_t power,int32_t mode); /* 0056AB24 */
} PharaohCrtDecimalScaleLive;
int32_t pharaoh_crt_extended80_format_digits_live(const PharaohCrtDecimalScaleLive *c,
    uint32_t low,uint32_t high,uint32_t sign_exponent,int32_t precision,uint8_t flags,
    PharaohCrtDecimalOutputLive *out); /* 0056A47E */
#endif
