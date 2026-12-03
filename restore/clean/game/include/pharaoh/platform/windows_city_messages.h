#ifndef PHARAOH_PLATFORM_WINDOWS_CITY_MESSAGES_H
#define PHARAOH_PLATFORM_WINDOWS_CITY_MESSAGES_H

#include <stdint.h>

#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/runtime/city_warning.h"
#include "pharaoh/runtime/file_directory_reset.h"
#include "pharaoh/runtime/file_exists_media_fallback.h"
#include "pharaoh/runtime/file_media_root.h"
#include "pharaoh/runtime/sound_effect_request.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/ui/city_message_policy.h"
#include "pharaoh/ui/city_message_publish.h"
#include "pharaoh/ui/city_message_queue.h"
#include "pharaoh/ui/message_actions.h"

/* Host owner of the city message channel 0x004E0CF0: queue, popup policy,
 * city warnings 0x004E2970 and the message dialog open state. Saved message
 * records and counters alias the mission scene; the rest are runtime-only
 * native globals (annotated below). Request dispatch (0x0044C1A0, reached
 * only for kingdom request messages) is not bound yet: policy.requests is
 * NULL until the scenario event/request day steps are connected. */
typedef struct PharaohWindowsCityMessages {
    PharaohWindowsStartupHost *host;
    PharaohCityMessagePublishContext publish;
    PharaohCityMessageQueueContext queue;
    PharaohCityMessagePolicyContext policy;
    PharaohCityWarningContext warnings;
    PharaohMessageDialogOpenState dialog;
    PharaohFileExistsMediaFallbackContext files;
    PharaohSoundEffectRequestState sound;
    PharaohSoundEffectRequestOperations sound_operations;
    PharaohSoundEffectPlayRequest sound_request;
    PharaohCityWarning warning_slots[5];  /* 0x00E94E28, stride 0x78 */
    uint32_t warning_state[5];            /* 0x00F53F34 */
    uint32_t warning_redraw;              /* 0x00E94E20 */
    uint32_t editor_active;               /* 0x00605A3C, 0 in a mission */
    int32_t current_request;              /* 0x006057E4 */
    uint32_t category, first, second, month; /* message dialog selection */
    int32_t year, current_message;
    uint8_t modal_reset, button_alert;    /* 0x005C755F */
    /* Native E951D8 serves both the special-message flag and 4E23E0's
       transient eligible-problem count; retain the shared owner. */
    uint32_t popup, show_video, special_present;
    /* Sidebar problem locator state: native E951D0/D4. */
    uint32_t problem_last_clock, problem_index;
    int32_t tooltip_id, tooltip_tick;
    uint8_t has_phrases;
    uint16_t phrase_count;
    uint32_t words_a[200], words_b[200];
    int32_t dialog_message;
    uint32_t dialog_parameter, dialog_aae0, dialog_b130, dialog_b138, dialog_b12c;
    uint32_t dialog_visible, previous_window;
} PharaohWindowsCityMessages;

typedef struct PharaohWindowsCityMessageClock {
    const int32_t *year;      /* 0x0078D7BC */
    const uint32_t *month;    /* 0x0078D7C0 */
    uint8_t *redraw;          /* 0x00E38DCA */
} PharaohWindowsCityMessageClock;

/* Returns 0 when the scene or host lacks a required owner. */
int32_t pharaoh_windows_city_messages_bind(PharaohWindowsCityMessages *messages,
    PharaohWindowsStartupHost *host, PharaohMissionScene *scene,
    const PharaohWindowsCityMessageClock *clock, PharaohFileMediaRootContext *media,
    const PharaohFileDirectoryResetContext *directory, PharaohRichTextState *rich_text);

#endif
