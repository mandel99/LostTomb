#ifndef PHARAOH_MISSION_OUTCOME_LIVE_H
#define PHARAOH_MISSION_OUTCOME_LIVE_H
#include "pharaoh/scenario/tutorial_complete.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/ui/city_message_publish.h"
typedef struct PharaohMissionOutcomeLive {
    uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const uint16_t *disabled; /* 0x00784B60 */
    uint8_t *population_failure; /* 0x00EA17FC */
    int8_t *outcome; /* 0x00E38DD9 */
    const uint8_t *rating_enabled; /* 0x00784C3C, four adjacent bytes */
    const int32_t *rating_threshold; /* 0x00784C24, four adjacent dwords */
    const int32_t *population_enabled; /* 0x00784C58 */
    const int32_t *population_threshold; /* 0x00784C5C */
    const int32_t *building_count; /* 0x00784C34 */
    const int32_t *building_kind; /* 0x00784C38 */
    const int32_t *survival_mode; /* 0x00784C48 */
    const int32_t *deadline_mode; /* 0x00784C50 */
    const int32_t *deadline_year; /* 0x0078D7B8 */
    const int32_t *year; /* 0x0078D7BC */
    const int8_t *mission_id; /* 0x00E38EA8 */
    const int32_t *advisor_override; /* 0x00E38EBC */
    const int32_t *tutorial_mission; /* 0x005795E4 */
    const uint8_t *tutorial_required; /* 0x007027C2 */
    const uint8_t *tutorial_completed; /* 0x007027C3 */
    const int32_t *suppress_outcome; /* 0x00605A3C */
    uint8_t *force_win; /* 0x00E38DD8 */
    uint8_t *game_speed_flag; /* 0x00E3908C */
    uint8_t *window_id; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    int32_t *construction_tool; /* 0x006059E8 */
    int32_t *popup; /* 0x00E950DC */
    uint8_t *video_flag_a; /* 0x00E38E07 */
    uint8_t *video_flag_b; /* 0x00E38DF8 */
    uint8_t *video_flag_c; /* 0x00E38E04 */
    int32_t *video_mode; /* 0x00F54118 */
    int32_t *victory_alternate; /* 0x00E3907C */
    const int32_t *screen_width; /* 0x00E38DB0 */
    const int32_t *screen_height; /* 0x00E38DAC */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohTutorialCompletionContext *tutorial;
    const PharaohCityMessagePublishContext *messages;
    void *user;
    uint8_t (*resources_complete)(void *); /* 0x004EA930, bound owner */
    void (*check_slot)(void *,int32_t); /* 0x004F52F0, bound owner */
    void (*lose_prepare)(void *); /* 0x004EA920 */
    void (*timed_transition)(void *,int32_t,int32_t,int32_t); /* 0x0041AA20 */
    void (*clear_video)(void *); /* 0x004CF1C0 */
    void (*start_video)(void *,const char *,int32_t,int32_t,int32_t,int32_t); /* 0x00538DC0 */
} PharaohMissionOutcomeLive;
void pharaoh_mission_evaluate_outcome_live(const PharaohMissionOutcomeLive *); /* 0x004EA2C0 */
#endif
