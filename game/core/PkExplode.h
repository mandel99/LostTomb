#pragma once

#include <stddef.h>
#include <stdint.h>

typedef uint32_t (*PkExplodeRead)(uint8_t *buffer,
    const uint32_t *requestedSize, void *userData);
typedef void (*PkExplodeWrite)(const uint8_t *buffer,
    const uint32_t *size, void *userData);

/* The native work area of 0x0055CBD0 (0x3134 bytes); every offset is the
   one the native explode functions address. */
typedef struct PkExplodeContext {
    uint32_t reserved;                     /* +0x0000, not used by explode */
    uint32_t literalMode;                 /* +0x0004, first header byte */
    uint32_t outputPosition;              /* +0x0008 */
    uint32_t distanceBitCount;           /* +0x000C, second header byte */
    uint32_t distanceMask;                /* +0x0010 */
    uint32_t bitBuffer;                   /* +0x0014 */
    uint32_t bitsRemaining;               /* +0x0018 */
    uint32_t inputIndex;                  /* +0x001C */
    uint32_t inputSize;                   /* +0x0020 */
    void *readUserData;                  /* +0x0024 */
    PkExplodeRead read;             /* +0x0028 */
    PkExplodeWrite write;           /* +0x002C */
    uint8_t outputBuffer[0x2204];         /* +0x0030 */
    uint8_t inputBuffer[0x800];           /* +0x2234 */
    uint8_t distanceCode[0x100];          /* +0x2A34 */
    uint8_t literalCode[0x100];           /* +0x2B34 */
    uint8_t lengthCode[0x100];            /* +0x2C34 */
    uint8_t lengthCode4[0x100];          /* +0x2D34 */
    uint8_t lengthCode6[0x80];           /* +0x2E34 */
    uint8_t literalCodeDirect[0x100];    /* +0x2EB4 */
    uint8_t lengthBitCount[0x100];       /* +0x2FB4 */
    uint8_t distanceExtraBitCount[0x40]; /* +0x30B4 */
    uint8_t literalBitCount[0x10];       /* +0x30F4 */
    uint8_t literalExtraBitCount[0x10]; /* +0x3104 */
    uint16_t literalBase[0x10];           /* +0x3114 */
} PkExplodeContext;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(offsetof(PkExplodeContext, bitBuffer) == 0x14,
    "PK explode bit buffer");
_Static_assert(offsetof(PkExplodeContext, write) == 0x2c,
    "PK explode write callback");
_Static_assert(offsetof(PkExplodeContext, distanceCode) == 0x2a34,
    "PK explode distance codes");
_Static_assert(offsetof(PkExplodeContext, literalBase) == 0x3114,
    "PK explode literal bases");
_Static_assert(sizeof(PkExplodeContext) == 0x3134,
    "PK explode work area");
#endif

typedef struct PkExplodeTables {
    const uint8_t *distanceExtraBitCount; /* 0x00604018 */
    const uint8_t *distanceCodeStart;      /* 0x00604058 */
    const uint8_t *literalExtraBitCount;  /* 0x00604098 */
    const uint16_t *literalBase;            /* 0x006040A8 */
    const uint8_t *literalBitCount;        /* 0x006040C8 */
    const uint8_t *literalCodeStart;       /* 0x006040D8 */
    const uint8_t *lengthBitCount;         /* 0x006040E8 */
    const uint16_t *lengthCode;
} PkExplodeTables;

typedef void (*PkExplodeError)(void *userData,
    const char *message);

uint32_t PkExplodeDecodeNextToken(
    PkExplodeContext *context);
uint32_t PkExplodeData(PkExplodeContext *context);
void PkExplodeBuildLengthTables(PkExplodeContext *context,
    const uint16_t codeTable[256]); /* 0x0055D150 */
uint32_t PkExplodeGetCopyOffset(
    PkExplodeContext *context, uint32_t length);
int32_t PkExplodeConsumeBits(
    PkExplodeContext *context, uint32_t bitCount);
uint8_t PkExplode(PkExplodeRead read,
    PkExplodeWrite write, PkExplodeContext *context,
    void *userData, const PkExplodeTables *tables);
uint32_t PkDecompress(uint32_t *checksum, const void *input,
    uint32_t inputSize, void *output, uint32_t outputCapacity,
    const PkExplodeTables *tables, const uint32_t crcTable[256],
    PkExplodeError reportError, void *errorUserData);
