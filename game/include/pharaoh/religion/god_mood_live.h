#ifndef PHARAOH_GOD_MOOD_LIVE_H
#define PHARAOH_GOD_MOOD_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/crt_random.h"
#include <stdint.h>
typedef struct PharaohGodMoodLive {
    uint8_t *players; /* EA1870, 49D8 stride */
    const int32_t *current_player; /* EAAC28 */
    const int32_t *scenario_mode; /* E38EBC */
    const uint8_t *tutorial_flags; /* 7027BC, 2 bytes */
    const int8_t *warning_text; /* E38EA8 */
    const uint8_t *warning_mode; /* E38EA9 */
    const int32_t *tutorial_text; /* 57953C */
    const int16_t *god_status; /* 7848E2, 5 words */
    const int32_t *god_coverage; /* 78D620, 5 DWORDs, low bytes used */
    const int32_t *difficulty; /* E39080, native range 0..4 */
    const int32_t *effects_enabled; /* E39084 */
    const int32_t *day; /* 78D7C4 */
    const PharaohBuildingTypeRecord *buildings; /* 7999D8 */
    PharaohCrtRandom *random; /* 0x00604950 */
    void *user;
    void (*tutorial_complete)(void *,int32_t); /* 417AE0 */
    void (*decrease_effect_timers)(void *); /* 4C51D0 */
    int32_t (*select_angriest)(void *); /* 4E9F50, native EAX */
    void (*apply_effect)(void *,int32_t,int32_t,int32_t); /* 4C47A0, third stack argument -1 preserved */
} PharaohGodMoodLive;
void pharaoh_city_gods_update_mood_live(const PharaohGodMoodLive *,int32_t); /* 004E9890 */
#endif
