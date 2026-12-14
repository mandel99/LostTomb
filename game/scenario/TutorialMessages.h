#pragma once
#include "scenario/TutorialComplete.h"

typedef struct TutorialMissionMessagesContext {
    const TutorialCompletionContext *completion;
    const uint16_t *allowedLegions; /*0x00784D2A,three WORDs*/
} TutorialMissionMessagesContext;

/* Complete00417B40 with its live message-packet input made explicit.
   Completion flags/rules/mission/menu/messages are the actual shared owners.
   Native menu bytes44/60/72/84 alias notice/legion availability fields.
   Runtime attachment requires the actual retained packet; it is not defaulted. */
void TutorialUpdateMissionMessages(
    const TutorialMissionMessagesContext *);
