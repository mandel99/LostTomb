#ifndef PHARAOH_LOCALE_CASE_LIVE_H
#define PHARAOH_LOCALE_CASE_LIVE_H
#include <stdint.h>
typedef struct PharaohCrtLocaleCaseContext {
    const uint32_t *locale; /* 0x0126648C */
    const int32_t *width; /* 0x00604E64 */
    const uint16_t *const *character_table; /* 0x00604C58; includes EOF at index -1 */
    int32_t (*classify_bytes)(uint32_t, const uint8_t *, int32_t, uint16_t *, uint32_t, uint32_t, uint32_t); /* 0x00569335 */
    int32_t (*map_bytes)(uint32_t, uint32_t, const uint8_t *, int32_t, uint8_t *, int32_t, uint32_t, uint32_t); /* 0x0056947E */
} PharaohCrtLocaleCaseContext;
uint32_t pharaoh_crt_classify_character(const PharaohCrtLocaleCaseContext *, int32_t, uint32_t); /* 0x00565F66 */
uint32_t pharaoh_crt_character_lower(const PharaohCrtLocaleCaseContext *, int32_t); /* 0x00566682 */
uint32_t pharaoh_crt_character_upper(const PharaohCrtLocaleCaseContext *, int32_t); /* 0x005676EC */
int32_t pharaoh_crt_compare_case_insensitive(const PharaohCrtLocaleCaseContext *, const uint8_t *left, const uint8_t *right); /* 0x00562370 */
int32_t pharaoh_crt_compare_case_insensitive_n(const PharaohCrtLocaleCaseContext *, const uint8_t *left, const uint8_t *right, uint32_t count); /* 0x0056B240 */
#endif
