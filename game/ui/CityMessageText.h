#pragma once

#include <stdint.h>

#include "ui/MessageActions.h"
#include "ui/CityMessageRecord.h"

enum {
    CityMessageRecordCapacity = 1000
};

typedef uint32_t (*CityMessageGetTime)(void *userData);

typedef struct CityMessageProblemState {
    uint32_t lastUpdateTime;
    int32_t problemCount;
    int32_t problemAreaB;
} CityMessageProblemState;

/* Native004E1770. Serialized counters and process-owned UI/queue state
 * remain separate pointers; no duplicated snapshot of a saved counter. */
typedef struct CityMessageScenarioReset {
    CityMessageRecord *messages; /* 0x00E95228, 1000 records of 48 bytes */
    uint8_t *populationShown; /* 0x00E951C4, 10 bytes */
    int32_t *counts, *delays, *queue; /* 0x00E95174 0x00E95124 0x00E95080, 20 DWORDs each */
    int32_t *queueDelay, *nextSequence, *messagesUsed; /* 0x00EA0DA8 0x00E951F0 0x00E951EC */
    int32_t *currentId, *shownIndex, *scrollPosition, *listScroll; /* 0x00E951E8 0x00E951E4 0x00E9511C 0x00E95120 */
    int32_t *postedOnce, *fireLastTime, *collapseLastTime; /* 0x00E950E0 0x00E950F0 0x00E950EC */
    int32_t *reserved1, *reserved2, *countProblem, *queueReserved; /* 0x00E950E4 0x00E950E8 0x00E950D4 0x00E950D0 */
    CityMessageProblemState *problem; /* 0x00E951D0 */
    uint32_t (*getTime)(void *userData); /* 0x0056F22C, timeGetTime through the IAT */
    void *clockUserData;
} CityMessageScenarioReset;

void CityMessageInitializeScenario(
    const CityMessageScenarioReset *state);

int32_t CityMessageTextId(int32_t messageId);
void CityMessageSetCategory(uint32_t message,
    uint32_t *category);
int32_t CityMessageNewId(
    const CityMessageRecord messages[CityMessageRecordCapacity]);
void GameFileUpgradeMessageTextIds(
    CityMessageRecord messages[CityMessageRecordCapacity]);
void CityMessageInitializeProblemAreas(
    CityMessageProblemState *state,
    CityMessageGetTime getTime, void *userData);
