#pragma once
#include "runtime/CrtLowio.h"
#include "runtime/CrtErrorTranslation.h"
typedef struct LowioOpenLive {
    CrtLowioState *lowio;
    CrtErrorState *errors;
    const uint32_t *defaultMode; /* 1266708 */
    const uint32_t *creationMask; /* 1266438 */
    void *user;
    uint32_t (*allocateDescriptor)(void *); /* 0x00566840 */
    uint32_t (*createFile)(void *,const char *,uint32_t,uint32_t,int32_t,uint32_t,uint32_t); /* CreateFileA, security descriptor NULL, nLength=12, template NULL */
    uint32_t (*fileType)(void *,uint32_t); /* GetFileType */
    void (*closeHandle)(void *,uint32_t); /* CloseHandle */
    uint32_t (*lastError)(void *); /* GetLastError */
    int32_t (*readBytes)(void *,uint32_t,void *,uint32_t); /* 0x005660ED */
    int32_t (*truncateAt)(void *,uint32_t,uint32_t); /* 0x0056A711 */
} LowioOpenLive;
uint32_t CrtOpenSharedLive(const LowioOpenLive *,const char *,uint32_t,uint32_t,uint32_t); /* 00568EC2 */
