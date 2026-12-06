#ifndef PHARAOH_RUNTIME_CRT_FORMAT_EXTENSION_H
#define PHARAOH_RUNTIME_CRT_FORMAT_EXTENSION_H
#include <stddef.h>
#include <stdint.h>
#include "pharaoh/runtime/crt_numeric_bits.h"
typedef struct PharaohCrtDecimalRecord {
    int32_t sign, decimal_position;
    uint32_t native_08;
    const char *digits;
} PharaohCrtDecimalRecord;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohCrtDecimalRecord,digits)==0xc,"decimal digits offset");
#endif
typedef struct PharaohCrtDecimalFormatContext {
    PharaohCrtDecimalRecord *const *record; /* 0x01266420 */
    const uint8_t *reuse; /* 0x01266424 */
    const int32_t *reuse_precision; /* 0x01266428 */
    const char *decimal_separator; /* 0x00604E68 */
    PharaohCrtDecimalRecord *(*convert)(double); /* 0x00568D88 */
    void (*render_digits)(char *,int32_t,PharaohCrtDecimalRecord *); /* 0x00568D11 */
} PharaohCrtDecimalFormatContext;
char *pharaoh_crt_format_scientific(const PharaohCrtDecimalFormatContext *,const double *,char *,int32_t,int32_t); /* 0x00564263 */
char *pharaoh_crt_format_fixed(const PharaohCrtDecimalFormatContext *,const double *,char *,int32_t); /* 0x00564367 */
/* Input must have nonzero magnitude, as in the original caller. Zero never normalizes. */
void pharaoh_crt_decimal_digits_to_extended96(const int8_t *,uint32_t,uint32_t [3]); /* 0x00569EE6 */
#endif
