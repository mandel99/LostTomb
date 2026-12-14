#pragma once
#include <stdint.h>

typedef struct CrtScale96Value {
    uint8_t bytes[12];
} CrtScale96Value;
typedef struct CrtScale96Context {
    const CrtScale96Value *positive; /* 0x00605498, groups of seven */
    const CrtScale96Value *negative; /* 0x006055F8, groups of seven */
    void *userData;
    void (*multiply)(void *,CrtScale96Value *,const CrtScale96Value *); /* 0x0056A904 */
} CrtScale96Context;
void CrtScaleRaw96(const CrtScale96Context *c,
    CrtScale96Value *value,int32_t power,int32_t preserveTail); /* 0x0056AB24 */
