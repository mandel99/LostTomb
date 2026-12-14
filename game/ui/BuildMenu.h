#pragma once

#include "commerce/ResourceSupply.h"
#include "monuments/BuildRequirements.h"
#include "scenario/CampaignStart.h"
#include "scenario/TutorialRules.h"

enum { BuildMenuGroups=38, BuildMenuItems=30 };

typedef struct SidebarBuildButton {
    uint8_t enabled;
    uint8_t reserved01[2];
    uint8_t itemsAdded; /* set by 00417AA0 when the menu gained items */
    int32_t category;
    uint8_t reserved08[28];
} SidebarBuildButton;
_Static_assert(sizeof(SidebarBuildButton)==36, "native sidebar stride");

typedef struct BuildMenuContext {
    const EmpireSupplyContext *supply;
    MonumentBuildRequirements *monuments; /* C aggregate passed to 004F5470 */
    const SettingsFile *settings;         /* 0x00E38E58 */
    const int16_t *allowedBuildings;            /* 0x00784CE0, metadata +0x408 */
    const int16_t *complexesAllowed;            /* 0x00784DB0, metadata +0x4D8 */
    const int16_t *godStatus;                   /* 0x007848E2, metadata +0x0A */
    const int16_t *goalTextIds;                /* 0x00784DE0, metadata +0x508 */
    const TutorialRule *tutorialRules;   /* 0x005794B0, 26 native entries */
    const uint8_t *tutorialFlags;               /* 0x007027B8 */
    const int32_t *isCustomScenario;           /* 0x00E38EBC */
    const int32_t *cheatAllowAll;              /* 0x00605A0C */
    const int32_t *editorActive;                /* 0x00605A3C */
    int32_t finalMissionId;                    /* 0x0057961C */
    const int32_t *types;                        /* 0x005CE3BC, 38 groups of 30 rows */
    int32_t *enabled;                            /* 0x0070A8DC */
    int32_t *selectedCategory;                  /* 0x007056EC */
    SidebarBuildButton *sidebarButtons[2]; /* 0x005C7388 0x005C75C8, records of 36 bytes */
} BuildMenuContext;

/* Native00404350,00404120,004051A0; selectedCategory retains the last
 * category observed by the two native sidebar tables. */
void BuildMenuUpdate(BuildMenuContext *c);
int32_t BuildMenuCountItems(BuildMenuContext *c);
void SidebarUpdateBuildButtons(BuildMenuContext *c);
