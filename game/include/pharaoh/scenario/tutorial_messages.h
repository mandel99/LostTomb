#ifndef PHARAOH_SCENARIO_TUTORIAL_MESSAGES_H
#define PHARAOH_SCENARIO_TUTORIAL_MESSAGES_H
#include "pharaoh/scenario/tutorial_complete.h"

typedef struct PharaohTutorialMissionMessagesContext {
    const PharaohTutorialCompletionContext *completion;
    const uint16_t *allowed_legions; /*0x00784D2A,three WORDs*/
} PharaohTutorialMissionMessagesContext;

/* Complete00417B40 with its live message-packet input made explicit.
   Completion flags/rules/mission/menu/messages are the actual shared owners.
   Native menu bytes44/60/72/84 alias notice/legion availability fields.
   Runtime attachment requires the actual retained packet; it is not defaulted. */
void pharaoh_tutorial_update_mission_messages(
    const PharaohTutorialMissionMessagesContext *);
#endif
