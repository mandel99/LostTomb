#pragma once
#include <stdint.h>
typedef struct CrtLocaleCaseContext {
    const uint32_t *locale; /* 0x0126648C */
    const int32_t *width; /* 0x00604E64 */
    const uint16_t *const *characterTable; /* 0x00604C58; includes EOF at index -1 */
    int32_t (*classifyBytes)(uint32_t, const uint8_t *, int32_t, uint16_t *, uint32_t, uint32_t, uint32_t); /* 0x00569335 */
    int32_t (*mapBytes)(uint32_t, uint32_t, const uint8_t *, int32_t, uint8_t *, int32_t, uint32_t, uint32_t); /* 0x0056947E */
} CrtLocaleCaseContext;
uint32_t CrtClassifyCharacter(const CrtLocaleCaseContext *, int32_t, uint32_t); /* 0x00565F66 */
uint32_t CrtCharacterLower(const CrtLocaleCaseContext *, int32_t); /* 0x00566682 */
uint32_t CrtCharacterUpper(const CrtLocaleCaseContext *, int32_t); /* 0x005676EC */
int32_t CrtCompareCaseInsensitive(const CrtLocaleCaseContext *, const uint8_t *left, const uint8_t *right); /* 0x00562370 */
int32_t CrtCompareCaseInsensitiveN(const CrtLocaleCaseContext *, const uint8_t *left, const uint8_t *right, uint32_t count); /* 0x0056B240 */
