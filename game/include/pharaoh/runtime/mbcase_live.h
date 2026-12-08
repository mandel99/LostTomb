#ifndef PHARAOH_MBCASE_LIVE_H
#define PHARAOH_MBCASE_LIVE_H
#include "pharaoh/runtime/crt_multibyte.h"
#include "pharaoh/runtime/crt_startup_leaves.h"
typedef struct PharaohNativeCpInfo { uint32_t max_char_size; uint8_t default_char[2], lead[12], padding[2]; } PharaohNativeCpInfo;
typedef struct PharaohNativeMbRange { uint32_t codepage, symbols[3]; uint8_t ranges[4][8]; } PharaohNativeMbRange;
_Static_assert(sizeof(PharaohNativeCpInfo)==20,"CPINFO layout");
_Static_assert(sizeof(PharaohNativeMbRange)==48,"native range layout");
typedef struct PharaohMbcaseLive {
    PharaohCrtMultibyteState *state;
    const PharaohCrtCodepageState *normalizer;
    uint8_t *case_map; /* 0x01266740, 256 bytes */
    const PharaohNativeMbRange *ranges; /* 0x006053A0, 5 native rows */
    const uint8_t *range_flags; /* 0x00605398, 4 bytes */
    void *user;
    int32_t (*cp_info)(void *,uint32_t,PharaohNativeCpInfo *); /* GetCPInfo, IAT 0x0056F144 */
    /* Native locale wrappers must populate output, even though caller ignores return. */
    void (*classify)(void *,uint32_t,const uint8_t *,int32_t,uint16_t *,uint32_t,uint32_t,int32_t); /* 0x00569335 */
    void (*map)(void *,uint32_t,uint32_t,const uint8_t *,int32_t,uint8_t *,int32_t,uint32_t,int32_t); /* 0x0056947E */
} PharaohMbcaseLive;
void pharaoh_crt_mbcase_refresh_live(const PharaohMbcaseLive *); /* 0x00569A70 */
int32_t pharaoh_crt_setmbcp_live(const PharaohMbcaseLive *,int32_t); /* 0x00569831 */
#endif
