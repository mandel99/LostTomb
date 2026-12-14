#pragma once
#include "scenario/ScenarioStartMission.h"
#include "ui/SidebarBackground.h"
#include "ui/CityMessagePublish.h"

typedef struct TutorialCompletionContext {
    uint8_t *flags,*menuFlags; /*0x007027B8/6FDC88*/
    const int8_t *missionId; /*0x00E38EA8*/
    const int32_t *advisorOverride; /*0x00E38EBC*/
    const TutorialRule *rules; /*0x005794B0,26x28*/
    const TutorialMenuCountsContext *counts;
    const SidebarBackgroundState *sidebar;
    const SidebarBackgroundOperations *sidebarOperations;
    const CityMessagePublishContext *messages;
} TutorialCompletionContext;

/* Complete00417AE0. Real menu/sidebar providers and actual shared flags,
   rules, message state and window are required. No placeholder operations. */
void TutorialSetFlag(const TutorialCompletionContext *,
    int32_t tutorial);
