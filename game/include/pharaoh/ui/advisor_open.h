#ifndef PHARAOH_UI_ADVISOR_OPEN_H
#define PHARAOH_UI_ADVISOR_OPEN_H
#include "pharaoh/ui/advisor_initialize.h"
#include "pharaoh/ui/message_dialog_live.h"
#include "pharaoh/runtime/city_warning.h"

typedef struct PharaohAdvisorOpenContext {
    const uint32_t *tutorial_override; /* 0x00E38EBC */
    const uint32_t *requested_advisor; /* 0x00D3B198 */
    const uint8_t *tutorial_advisors; /* 0x006FDC88 */
    uint8_t *current_window; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    uint32_t *active_advisor; /* 0x00605A44 */
    uint32_t *saved_advisor; /* 0x00E38EA4, the saved settings' last advisor */
    uint32_t *animation_step; /* 0x00F53F48 */
    /* Player stride 0x49D8. */
    uint8_t *gift_notification_banks; /* 0x00EA623C */
    const PharaohAdvisorInitializeContext *initialize;
    const PharaohMessageDialogLiveCloseContext *close_dialog;
    PharaohCityWarningContext *warnings;
} PharaohAdvisorOpenContext;

/* Complete0040A0E0. Shared window/redraw pointers alias close_dialog's fields.
   Same current player and actual pools as initialize. Requested advisor is
   the full native DWORD; its native valid-index domain is not clamped.
   Diagnostic divide status stops before redraw/animation on the allowed path. */
PharaohPercentageScaleStatus pharaoh_advisors_show_checked(
    const PharaohAdvisorOpenContext *);
/* Complete0040B520. Availability search mutates saved_advisor in place. */
PharaohPercentageScaleStatus pharaoh_advisors_show_last(
    const PharaohAdvisorOpenContext *);
#endif
