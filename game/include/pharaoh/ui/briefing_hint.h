#ifndef PHARAOH_UI_BRIEFING_HINT_H
#define PHARAOH_UI_BRIEFING_HINT_H
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/scenario/scenario_init_custom.h"

typedef struct PharaohBriefingHintContext {
    const int32_t *scenario_mode; /* 0x00E38EBC */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int8_t *mission_id; /* 0x00E38EA8 */
    const uint8_t *tutorial_flags; /* 0x007027B8, at least 14 bytes */
    const int32_t *active_buildings; /* 0x0070573C, 237 signed DWORD counts */
    const PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *monument_goal; /* 0x00784C2C */
    PharaohTextSelection *selection;
} PharaohBriefingHintContext;

/* Native004E2530: only AL is defined. A false result preserves selection. */
uint8_t pharaoh_briefing_select_tutorial_hint(const PharaohBriefingHintContext *c);
#endif
