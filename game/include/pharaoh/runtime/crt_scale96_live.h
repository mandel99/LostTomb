#ifndef PHARAOH_RUNTIME_CRT_SCALE96_LIVE_H
#define PHARAOH_RUNTIME_CRT_SCALE96_LIVE_H
#include <stdint.h>

typedef struct PharaohCrtScale96Value {
    uint8_t bytes[12];
} PharaohCrtScale96Value;
typedef struct PharaohCrtScale96Context {
    const PharaohCrtScale96Value *positive; /* 0x00605498, groups of seven */
    const PharaohCrtScale96Value *negative; /* 0x006055F8, groups of seven */
    void *user_data;
    void (*multiply)(void *,PharaohCrtScale96Value *,const PharaohCrtScale96Value *); /* 0x0056A904 */
} PharaohCrtScale96Context;
void pharaoh_crt_scale_raw96(const PharaohCrtScale96Context *c,
    PharaohCrtScale96Value *value,int32_t power,int32_t preserve_tail); /* 0x0056AB24 */
#endif
