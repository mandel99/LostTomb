#ifndef PHARAOH_GOD_MOOD_LIVE_H
#define PHARAOH_GOD_MOOD_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/crt_random.h"
#include <stdint.h>
typedef struct PharaohGodMoodLive {
    /* Player records 0x49D8 bytes apart. */
    uint8_t *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *scenario_mode; /* 0x00E38EBC */
    /* 2 bytes. */
    const uint8_t *tutorial_flags; /* 0x007027BC */
    const int8_t *warning_text; /* 0x00E38EA8 */
    const uint8_t *warning_mode; /* 0x00E38EA9 */
    const int32_t *tutorial_text; /* 0x0057953C */
    /* 5 words. */
    const int16_t *god_status; /* 0x007848E2 */
    /* 5 DWORDs, low bytes used. */
    const int32_t *god_coverage; /* 0x0078D620 */
    /* Native range 0..4. */
    const int32_t *difficulty; /* 0x00E39080 */
    const int32_t *effects_enabled; /* 0x00E39084 */
    const int32_t *day; /* 0x0078D7C4 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohCrtRandom *random; /* 0x00604950 */
    void *user;
    void (*tutorial_complete)(void *,int32_t); /* 0x00417AE0 */
    void (*decrease_effect_timers)(void *); /* 0x004C51D0 */
    /* Native EAX. */
    int32_t (*select_angriest)(void *); /* 0x004E9F50 */
    /* Third stack argument -1 preserved. */
    void (*apply_effect)(void *,int32_t,int32_t,int32_t); /* 0x004C47A0 */
} PharaohGodMoodLive;
void pharaoh_city_gods_update_mood_live(const PharaohGodMoodLive *,int32_t); /* 004E9890 */
#endif
