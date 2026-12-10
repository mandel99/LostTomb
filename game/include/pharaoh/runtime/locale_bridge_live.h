#ifndef PHARAOH_LOCALE_BRIDGE_LIVE_H
#define PHARAOH_LOCALE_BRIDGE_LIVE_H
#include <stdint.h>
#include <stddef.h>
typedef struct PharaohLocaleCodepageInfo {
    uint32_t max_char_size;
    uint8_t default_char[2];
    uint8_t lead_byte[12];
    uint8_t padding[2];
} PharaohLocaleCodepageInfo;
_Static_assert(offsetof(PharaohLocaleCodepageInfo,lead_byte)==6,"CPINFO lead bytes");
_Static_assert(sizeof(PharaohLocaleCodepageInfo)==20,"CPINFO size");
typedef struct PharaohLocaleBridgeContext {
    int32_t *type_mode; /* 0x012666DC */
    int32_t *map_mode; /* 0x012666E0 */
    int32_t *compare_mode; /* 0x0126670C */
    const uint32_t *codepage; /* 0x0126649C */
    const uint32_t *locale; /* 0x0126648C */
    void *user_data;
    /* Scratch allocations model the guarded native stack probe, including failure.
       Buffers remain distinct and valid until released in LIFO order. */
    void *(*scratch_acquire)(void *,uint32_t);
    void (*scratch_release)(void *,void *);
    int32_t (*type_w)(void *,uint32_t,const uint16_t *,int32_t,uint16_t *);
    int32_t (*type_a)(void *,uint32_t,uint32_t,const char *,int32_t,uint16_t *);
    int32_t (*map_w)(void *,uint32_t,uint32_t,const uint16_t *,int32_t,void *,int32_t);
    int32_t (*map_a)(void *,uint32_t,uint32_t,const char *,int32_t,void *,int32_t);
    int32_t (*compare_w)(void *,uint32_t,uint32_t,const uint16_t *,int32_t,const uint16_t *,int32_t);
    int32_t (*compare_a)(void *,uint32_t,uint32_t,const char *,int32_t,const char *,int32_t);
    int32_t (*mb_to_wide)(void *,uint32_t,uint32_t,const char *,int32_t,uint16_t *,int32_t);
    int32_t (*wide_to_mb)(void *,uint32_t,uint32_t,const uint16_t *,int32_t,void *,int32_t);
    int32_t (*cp_info)(void *,uint32_t,PharaohLocaleCodepageInfo *);
} PharaohLocaleBridgeContext;
int32_t pharaoh_crt_locale_string_type_live(const PharaohLocaleBridgeContext *c,uint32_t type,const char *s,int32_t n,uint16_t *out,uint32_t cp,uint32_t locale,int32_t strict); /* 00569335 */
int32_t pharaoh_crt_locale_map_string_live(const PharaohLocaleBridgeContext *c,uint32_t locale,uint32_t flags,const char *s,int32_t n,void *out,int32_t cap,uint32_t cp,int32_t strict); /* 0056947E */
int32_t pharaoh_crt_locale_compare_string_live(const PharaohLocaleBridgeContext *c,uint32_t locale,uint32_t flags,const char *a,int32_t na,const char *b,int32_t nb,uint32_t cp); /* 0056AC16 */
#endif
