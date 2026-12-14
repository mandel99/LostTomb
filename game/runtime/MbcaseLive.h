#pragma once
#include "runtime/CrtMultibyte.h"
#include "runtime/CrtStartupLeaves.h"
typedef struct NativeCpInfo { uint32_t maxCharSize; uint8_t defaultChar[2], lead[12], padding[2]; } NativeCpInfo;
typedef struct NativeMbRange { uint32_t codepage, symbols[3]; uint8_t ranges[4][8]; } NativeMbRange;
_Static_assert(sizeof(NativeCpInfo)==20,"CPINFO layout");
_Static_assert(sizeof(NativeMbRange)==48,"native range layout");
typedef struct MbcaseLive {
    CrtMultibyteState *state;
    const CrtCodepageState *normalizer;
    uint8_t *caseMap; /* 0x01266740, 256 bytes */
    const NativeMbRange *ranges; /* 0x006053A0, 5 native rows */
    const uint8_t *rangeFlags; /* 0x00605398, 4 bytes */
    void *user;
    int32_t (*cpInfo)(void *,uint32_t,NativeCpInfo *); /* GetCPInfo, IAT 0x0056F144 */
    /* Native locale wrappers must populate output, even though caller ignores return. */
    void (*classify)(void *,uint32_t,const uint8_t *,int32_t,uint16_t *,uint32_t,uint32_t,int32_t); /* 0x00569335 */
    void (*map)(void *,uint32_t,uint32_t,const uint8_t *,int32_t,uint8_t *,int32_t,uint32_t,int32_t); /* 0x0056947E */
} MbcaseLive;
void CrtMbcaseRefreshLive(const MbcaseLive *); /* 0x00569A70 */
int32_t CrtSetmbcpLive(const MbcaseLive *,int32_t); /* 0x00569831 */
