#pragma once

#include <stdint.h>

typedef struct CrtLowioRecord {
    uint32_t handle;
    uint8_t flags;
    uint8_t reserved05[3];
} CrtLowioRecord;

typedef struct CrtLowioState {
    CrtLowioRecord **blocks; /* 0x01266960 */
    uint32_t capacity; /* 0x01266A60 */
    uint32_t standardHandleMode; /* 0x0060496C */
    uint32_t *dosError; /* 0x01266434 */
    int32_t *errorNumber; /* 0x01266430 */
} CrtLowioState;

typedef struct CrtFileStream {
    uint8_t reserved00[0x10];
    uint32_t descriptor;
} CrtFileStream;

_Static_assert(sizeof(CrtLowioRecord) == 8,
    "native CRT lowio record size");

/* Native entry 0x005669C6. */
uint32_t CrtGetOsHandle(
    CrtLowioState *state, uint32_t descriptor);
uint32_t CrtSetOsHandle(CrtLowioState *state,
    uint32_t descriptor, uint32_t handleBits);
uint32_t CrtFreeOsHandle(CrtLowioState *state,
    uint32_t descriptor);
int32_t CrtCloseDescriptor(CrtLowioState *state,
    uint32_t descriptor);
/* Native entry 0x005662E3 returns the SetFilePointer DWORD or -1. */
uint32_t CrtSeekDescriptor(CrtLowioState *state,
    uint32_t descriptor, int32_t offset, uint32_t origin);
uint32_t CrtStreamDescriptor(const CrtFileStream *stream);
