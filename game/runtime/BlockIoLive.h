#pragma once
#include "runtime/CrtRuntimeLeaves.h"
#include "runtime/CrtHeapAlloc.h"
typedef struct BlockIoLive {
    int32_t (*readBytes)(uint32_t,void *,uint32_t); /* 005660ED */
    int32_t (*fillRead)(CrtFileLeaf *); /* 00566014 */
    int32_t (*writeBytes)(uint32_t,const void *,uint32_t); /* 005664D5 */
    int32_t (*putByte)(int32_t,CrtFileLeaf *); /* 00564AB1 */
    const CrtFileWriteContext *writer; /* write used by the buffer flush */
} BlockIoLive;
uint32_t CrtReadBlocks(const BlockIoLive *,void *,uint32_t,uint32_t,CrtFileLeaf *); /* 00561CA1 */
uint32_t CrtWriteBlocks(const BlockIoLive *,const void *,uint32_t,uint32_t,CrtFileLeaf *); /* 00561F5F */
typedef struct EnvironmentBlockLive {
    int32_t *mode; /* 0x0126669C */
    uint16_t *(*getWide)(void); /* GetEnvironmentStringsW, IAT 0x0056F108 */
    char *(*getAnsi)(void); /* GetEnvironmentStrings, IAT 0x0056F0F4 */
    int32_t (*releaseWide)(uint16_t *); /* FreeEnvironmentStringsW, IAT 0x0056F0FC */
    int32_t (*releaseAnsi)(char *); /* FreeEnvironmentStringsA, IAT 0x0056F0EC */
    int32_t (*wideToMultibyte)(uint32_t,uint32_t,const uint16_t *,int32_t,char *,int32_t,const char *,int32_t *); /* WideCharToMultiByte, IAT 0x0056F0F0 */
    CrtHeapAllocContext *heap;
} EnvironmentBlockLive;
char *CrtEnvironmentBlock(const EnvironmentBlockLive *); /* 00567C9A */
