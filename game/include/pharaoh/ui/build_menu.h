#ifndef PHARAOH_UI_BUILD_MENU_H
#define PHARAOH_UI_BUILD_MENU_H

#include "pharaoh/commerce/resource_supply.h"
#include "pharaoh/monuments/build_requirements.h"
#include "pharaoh/scenario/campaign_start.h"
#include "pharaoh/scenario/tutorial_rules.h"

enum { PHARAOH_BUILD_MENU_GROUPS=38, PHARAOH_BUILD_MENU_ITEMS=30 };

typedef struct PharaohSidebarBuildButton {
    uint8_t enabled;
    uint8_t reserved_01[2];
    uint8_t items_added; /* set by 00417AA0 when the menu gained items */
    int32_t category;
    uint8_t reserved_08[28];
} PharaohSidebarBuildButton;
_Static_assert(sizeof(PharaohSidebarBuildButton)==36, "native sidebar stride");

typedef struct PharaohBuildMenuContext {
    const PharaohEmpireSupplyContext *supply;
    PharaohMonumentBuildRequirements *monuments; /* C aggregate passed to 004F5470 */
    const PharaohSettingsFile *settings;         /* 0x00E38E58 */
    const int16_t *allowed_buildings;            /* 0x00784CE0, metadata +0x408 */
    const int16_t *complexes_allowed;            /* 0x00784DB0, metadata +0x4D8 */
    const int16_t *god_status;                   /* 0x007848E2, metadata +0x0A */
    const int16_t *goal_text_ids;                /* 0x00784DE0, metadata +0x508 */
    const PharaohTutorialRule *tutorial_rules;   /* 0x005794B0, 26 native entries */
    const uint8_t *tutorial_flags;               /* 0x007027B8 */
    const int32_t *campaign_mode;                /* 0x00E38EBC */
    const int32_t *cheat_allow_all;              /* 0x00605A0C */
    const int32_t *editor_active;                /* 0x00605A3C */
    int32_t final_mission_id;                    /* 0x0057961C */
    const int32_t *types;                        /* 0x005CE3BC, 38 groups of 30 rows */
    int32_t *enabled;                            /* 0x0070A8DC */
    int32_t *selected_category;                  /* 0x007056EC */
    PharaohSidebarBuildButton *sidebar_buttons[2]; /* 0x005C7388 0x005C75C8, records of 36 bytes */
} PharaohBuildMenuContext;

/* Native00404350,00404120,004051A0; selected_category retains the last
 * category observed by the two native sidebar tables. */
void pharaoh_build_menu_update(PharaohBuildMenuContext *c);
int32_t pharaoh_build_menu_count_items(PharaohBuildMenuContext *c);
void pharaoh_sidebar_update_build_buttons(PharaohBuildMenuContext *c);

#endif
