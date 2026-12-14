#pragma once
#include "runtime/CrtLowio.h"
#include "runtime/CrtRuntimeLeaves.h"
#include "runtime/CrtMultibyte.h"
#include "runtime/CrtHeapAlloc.h"
#include "runtime/CrtErrorTranslation.h"
typedef struct LowioWriteLive {
    CrtLowioState *lowio;
    CrtErrorState *errors; /* bind same errno/doserrno cells as lowio */
    const CrtMultibyteBlockTable *modes;
    CrtFileLeaf *stdoutStream,*stderrStream; /* 0x006049C0, 0x006049E0 */
    const CrtLowioRecord *invalidRecord; /* 0x00604E70 */
    void (*allocateBuffer)(CrtFileLeaf *); /* 0x0056917B */
    int32_t (*writeFile)(uint32_t,const void *,uint32_t,uint32_t *); /* WriteFile, null overlapped */
    uint32_t (*lastError)(void);
    int32_t (*setEndOfFile)(uint32_t);
} LowioWriteLive;
typedef struct LowioStartupLive {
    CrtLowioState *lowio;
    CrtHeapAllocContext *heap;
    void (*fatalError)(int32_t); /* 0x005630E0, no return */
    const uint8_t *(*startupReserved2)(uint16_t *size); /* GetStartupInfoA adapter */
    uint32_t (*fileType)(uint32_t handle); /* GetFileType, IAT 0x0056F0E4 */
    uint32_t (*standardHandle)(int32_t which); /* GetStdHandle, IAT 0x0056F0E0 */
    void (*setHandleCount)(uint32_t count); /* SetHandleCount, IAT 0x0056F0DC */
} LowioStartupLive;
int32_t CrtWriteDescriptorLive(const LowioWriteLive *,uint32_t,const uint8_t *,uint32_t); /* 0x005664D5 */
uint32_t CrtFlushPutByteLive(const LowioWriteLive *,uint32_t,CrtFileLeaf *); /* 0x00564AB1 */
int32_t CrtResizeFileLive(const LowioWriteLive *,uint32_t,int32_t); /* 0x0056A711 */
void CrtLowioStartupLive(const LowioStartupLive *); /* 0x00566A03 */
