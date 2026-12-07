#ifndef PHARAOH_UI_CHEAT_LOOKUP_H
#define PHARAOH_UI_CHEAT_LOOKUP_H

#include <stdint.h>

typedef struct PharaohCheatRecord {
    const uint8_t *encoded_name;
    void (*callback)(void);
    uint8_t allowed_when_disabled;
    uint8_t reserved_09[3];
} PharaohCheatRecord;

int32_t pharaoh_cheat_find(const char *text, uint8_t input_enabled,
    uint8_t cheats_disabled, const PharaohCheatRecord *records,
    uint32_t record_count);
uint8_t pharaoh_cheat_execute(int32_t cheat_index, int32_t *execution_count,
    const PharaohCheatRecord *records, uint32_t record_count);

#endif
