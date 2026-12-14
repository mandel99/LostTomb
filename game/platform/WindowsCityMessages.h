#pragma once

#include <stdint.h>

#include "platform/WindowsStartupHost.h"
#include "runtime/CityWarning.h"
#include "runtime/FileDirectoryReset.h"
#include "runtime/FileExistsMediaFallback.h"
#include "runtime/FileMediaRoot.h"
#include "runtime/SoundEffectRequest.h"
#include "scenario/MissionScene.h"
#include "ui/CityMessagePolicy.h"
#include "ui/CityMessagePublish.h"
#include "ui/CityMessageQueue.h"
#include "ui/MessageActions.h"

/* Host owner of the city message channel 0x004E0CF0: queue, popup policy,
 * city warnings 0x004E2970 and the message dialog open state. Saved message
 * records and counters alias the mission scene; the rest are runtime-only
 * native globals (annotated below). The mission runtime
 * binds the request dispatch 0x0044C1A0 (policy.requests) before each tick;
 * until then it matches no event. */
typedef struct WindowsCityMessages {
    WindowsStartupHost *host;
    CityMessagePublishContext publish;
    CityMessageQueueContext queue;
    CityMessagePolicyContext policy;
    CityWarningContext warnings;
    MessageDialogOpenState dialog;
    FileExistsMediaFallbackContext files;
    SoundEffectRequestState sound;
    SoundEffectRequestOperations soundOperations;
    SoundEffectPlayRequest soundRequest;
    CityWarning warningSlots[5];  /* 0x00E94E28, stride 0x78 */
    uint32_t warningState[5];            /* 0x00F53F34 */
    uint32_t warningRedraw;              /* 0x00E94E20 */
    uint32_t *editorActive;              /* the host's 0x00605A3C */
    int32_t currentRequest;              /* 0x006057E4 */
    uint32_t category, first, second, month; /* message dialog selection */
    int32_t year, currentMessage;
    uint8_t modalReset, buttonAlert;    /* 0x005C755F */
    /* Native E951D8 serves both the special-message flag and 4E23E0's
       transient eligible-problem count; retain the shared owner. */
    uint32_t popup, showVideo, specialPresent;
    /* Sidebar problem locator state: native E951D0/D4. */
    uint32_t problemLastClock, problemIndex;
    int32_t tooltipId, tooltipTick;
    uint8_t hasPhrases;
    uint16_t phraseCount;
    uint32_t wordsA[200], wordsB[200];
    int32_t dialogMessage;
    uint32_t dialogParameter, dialogHistoryCount, dialogScroll, dialogLineCount, dialogLinkState;
    uint32_t dialogVisible, previousWindow;
} WindowsCityMessages;

typedef struct WindowsCityMessageClock {
    const int32_t *year;      /* 0x0078D7BC */
    const uint32_t *month;    /* 0x0078D7C0 */
    uint8_t *redraw;          /* 0x00E38DCA */
} WindowsCityMessageClock;

/* Returns 0 when the scene or host lacks a required owner. */
int32_t WindowsCityMessagesBind(WindowsCityMessages *messages,
    WindowsStartupHost *host, MissionScene *scene,
    const WindowsCityMessageClock *clock, FileMediaRootContext *media,
    const FileDirectoryResetContext *directory, RichTextState *richText);
