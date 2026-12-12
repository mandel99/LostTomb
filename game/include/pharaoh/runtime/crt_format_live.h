#ifndef PHARAOH_CRT_FORMAT_LIVE_H
#define PHARAOH_CRT_FORMAT_LIVE_H
#include "pharaoh/runtime/crt_varargs.h"
#include "pharaoh/runtime/crt_numeric_bits.h"
#include <stddef.h>
#include "pharaoh/runtime/crt_runtime_leaves.h"
typedef struct PharaohCrtFormatLive {
    PharaohCrtFileLeaf *stream; /* native first argument */
    const struct PharaohLowioWriteLive *flush; /* _flsbuf 0x00564AB1 binding */
    void *user;
    const uint16_t *const *character_types; /* 0x00604C58 */ /* native lead flag 0x8000 */
    const uint8_t *const *null_narrow; /* 0x00604C48 */
    const uint16_t *const *null_wide; /* 0x00604C4C */
    /* Resolve native 32-bit pointer-valued arguments. The host owns mappings. */
    uint8_t *(*resolve_pointer)(void *,uint32_t);
    int32_t (*wide_to_multibyte)(void *user_data,uint8_t *,uint16_t); /* 0x005691E5 */
    void (*format_float)(void *,const PharaohCrtDoubleBits *,uint8_t *,int32_t,int32_t,int32_t); /* live 00604C30 */
    void (*crop_float_zeros)(void *,uint8_t *); /* live 00604C34 */
    void (*force_decimal_point)(void *,uint8_t *); /* live 00604C3C */
} PharaohCrtFormatLive;
/* 00564BC6: native CRT _output. Caller supplies valid format/vararg storage,
   including <=512 bytes for integer conversion and float converter output. */
int32_t pharaoh_crt_format_live(const PharaohCrtFormatLive *c,const uint8_t *format,PharaohCrtVarargCursor arguments);
#endif
