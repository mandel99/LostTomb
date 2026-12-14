#pragma once
#include "ui/AdvisorInitialize.h"
#include "ui/MessageDialogLive.h"
#include "runtime/CityWarning.h"
#include "scenario/PlayerRecord.h"

#include <stddef.h>

typedef struct AdvisorOpenContext {
    const uint32_t *tutorialOverride; /* 0x00E38EBC */
    const uint32_t *requestedAdvisor; /* 0x00D3B198 */
    const uint8_t *tutorialAdvisors; /* 0x006FDC88 */
    uint8_t *currentWindow; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    uint32_t *activeAdvisor; /* 0x00605A44 */
    uint32_t *savedAdvisor; /* 0x00E38EA4, the saved settings' last advisor */
    uint32_t *animationStep; /* 0x00F53F48 */
    /* The players viewed from their resource list filter. */
    uint8_t *giftNotificationBanks; /* 0x00EA623C */
    const AdvisorInitializeContext *initialize;
    const MessageDialogLiveCloseContext *closeDialog;
    CityWarningContext *warnings;
} AdvisorOpenContext;

/* Clears the resource list filter of `player` when an advisor opens or closes. */
static inline void AdvisorOpenClearListFilter(const AdvisorOpenContext *c,
    uint32_t player)
{
    ((ScenarioPlayerRuntime *)(void *)(c->giftNotificationBanks
        - offsetof(ScenarioPlayerRuntime, resourceListFilter)) + player)->resourceListFilter = 0;
}

/* Complete0040A0E0. Shared window/redraw pointers alias closeDialog's fields.
   Same current player and actual pools as initialize. Requested advisor is
   the full native DWORD; its native valid-index domain is not clamped.
   Diagnostic divide status stops before redraw/animation on the allowed path. */
PercentageScaleStatus AdvisorsShowChecked(
    const AdvisorOpenContext *);
/* Complete0040B520. Availability search mutates savedAdvisor in place. */
PercentageScaleStatus AdvisorsShowLast(
    const AdvisorOpenContext *);
