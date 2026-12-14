#pragma once

#include <stdint.h>

#include "runtime/CrtIostream.h"

typedef struct CrtStreamBuffer {
    uint32_t vtable;
    uint32_t bufferOwned;
    uint32_t characterMode;
    int32_t state;
    uint8_t *bufferBegin;
    uint8_t *writeBegin;
    uint8_t *writeCurrent;
    uint8_t *bufferEnd;
    uint32_t reserved20;
    uint8_t *readBegin;
    uint8_t *readCurrent;
    uint8_t *readEnd;
} CrtStreamBuffer;

typedef struct CrtIosState {
    uint32_t vtable;
    uint32_t stateFlags;
    uint32_t exceptionMask;
    uint32_t precision;
    uint32_t width;
    uint32_t reserved14;
    uint32_t reserved18;
    uint32_t callbackHead;
    uint32_t localeState;
    uint32_t tieStream;
    uint32_t formatFlags;
    uint8_t fillCharacter;
    uint8_t reserved2d[3];
    uint32_t streamBuffer;
} CrtIosState;

typedef struct CrtStringBuffer {
    uint8_t reserved00[0x10];
    char *text;
    uint8_t reserved14[0x1c];
    uint32_t deleteOnDestroy;
} CrtStringBuffer;

typedef struct CrtVirtualBaseTable {
    uint32_t reserved00;
    int32_t baseDisplacement;
} CrtVirtualBaseTable;

typedef struct CrtVirtualBaseSubobject {
    const CrtVirtualBaseTable *virtualBaseTable;
    uint32_t reserved04;
} CrtVirtualBaseSubobject;


uint32_t CrtStreamBufferPeek(CrtStreamBuffer *stream);
CrtStreamBuffer *CrtStreamBufferConstruct(
    CrtStreamBuffer *stream);
uint32_t CrtStreamBufferPending(
    const CrtStreamBuffer *stream);
CrtIosState *CrtIosConstruct(CrtIosState *stream);
char *CrtStringBufferReleaseText(
    CrtStringBuffer *stream);
void CrtOstreamRestoreVtable(void *virtualBaseArgument);
void CrtIstreamRestoreVtable(void *virtualBaseArgument);
/* streambuf::xsgetn: unbuffered streams read one underflow character at a
   time, buffered ones copy each underflowed get area. */
int32_t CrtStreambufRead(CrtStreambuf *buffer, char *destination,
    int32_t count);                                                    /* 0x00560FF9 */
