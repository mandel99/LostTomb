#ifndef PHARAOH_MISSION_OUTCOME_LIVE_H
#define PHARAOH_MISSION_OUTCOME_LIVE_H
#include "pharaoh/scenario/tutorial_complete.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/ui/city_message_publish.h"
typedef struct PharaohMissionOutcomeLive {
    uint8_t *players; /* EA1870, stride 49D8 */
    const int32_t *current_player; /* EAAC28 */
    const uint16_t *disabled; /* 784B60 */
    uint8_t *population_failure; /* EA17FC */
    int8_t *outcome; /* E38DD9 */
    const uint8_t *rating_enabled; /* 784C3C, four adjacent bytes */
    const int32_t *rating_threshold; /* 784C24, four adjacent dwords */
    const int32_t *population_enabled,*population_threshold; /* 784C58/5C */
    const int32_t *building_count,*building_kind; /* 784C34/38 */
    const int32_t *survival_mode,*deadline_mode; /* 784C48/50 */
    const int32_t *deadline_year,*year; /* 78D7B8/BC */
    const int8_t *mission_id; /* E38EA8 */
    const int32_t *advisor_override,*tutorial_mission; /* E38EBC,5795E4 */
    const uint8_t *tutorial_required,*tutorial_completed; /* 7027C2/C3 */
    const int32_t *suppress_outcome; /* 605A3C */
    uint8_t *force_win,*game_speed_flag,*window_id,*redraw; /* E38DD8,E3908C,E38DDA,E38DCA */
    int32_t *construction_tool,*popup; /* 6059E8,E950DC */
    uint8_t *video_flag_a,*video_flag_b,*video_flag_c; /* E38E07,E38DF8,E38E04 */
    int32_t *video_mode,*victory_alternate; /* F54118,E3907C */
    const int32_t *screen_width,*screen_height; /* E38DB0/DAC */
    const PharaohBuildingTypeRecord *buildings;
    const PharaohTutorialCompletionContext *tutorial;
    const PharaohCityMessagePublishContext *messages;
    void *user;
    uint8_t (*resources_complete)(void *); /* 004EA930, bound owner */
    void (*check_slot)(void *,int32_t); /* 004F52F0, bound owner */
    void (*lose_prepare)(void *); /* 004EA920 */
    void (*timed_transition)(void *,int32_t,int32_t,int32_t); /* 0041AA20 */
    void (*clear_video)(void *); /* 004CF1C0 */
    void (*start_video)(void *,const char *,int32_t,int32_t,int32_t,int32_t); /* 00538DC0 */
} PharaohMissionOutcomeLive;
void pharaoh_mission_evaluate_outcome_live(const PharaohMissionOutcomeLive *); /* 004EA2C0 */
#endif
