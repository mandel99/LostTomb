#include "ui/CityMessageText.h"

#include <stddef.h>
#include <string.h>

/* Complete C translation of Pharaoh.exe 0x004E1600. */
int32_t CityMessageTextId(int32_t messageId)
{
    return (int32_t)((uint32_t)messageId +
        (uint32_t)(messageId < 51 ? 99 : 199));
}

/* Complete C translation of Pharaoh.exe 0x004E14B0. */
void CityMessageSetCategory(uint32_t message, uint32_t *category)
{
    switch (message) {
    case 0x71: case 0x76: case 0x77:
    case 0x7a: case 0x7b: case 0x7c: case 0x7d:
    case 0x7e: case 0x7f: case 0x80: case 0x81:
        *category = 5;
        break;
    case 0x82: case 0x135: case 0x13a:
        *category = 4;
        break;
    case 0x84:
        *category = 8;
        break;
    case 0x87: case 0x88:
        *category = 1;
        break;
    case 0x12d: case 0x12e: case 0x12f:
        *category = 6;
        break;
    default:
        *category = 0;
        break;
    }
}

/* Complete C translation of Pharaoh.exe 0x004E1750. */
int32_t CityMessageNewId(
    const MenuMessageRecord messages[CityMessageRecordCapacity])
{
    int32_t index;
    for (index = 0; index < CityMessageRecordCapacity; ++index) {
        if (messages[index].message == 0) return index;
    }
    return -1;
}

void GameFileUpgradeMessageTextIds(
    MenuMessageRecord messages[CityMessageRecordCapacity])
{
    int32_t index;
    for (index = 0; index < CityMessageRecordCapacity; ++index) {
        const int16_t message = messages[index].message;
        if (message == 0) return;
        messages[index].message =
            (int16_t)CityMessageTextId((int32_t)message);
    }
}

/* Complete typed translation of Pharaoh.exe 0x004E1830. */
void CityMessageInitializeProblemAreas(
    CityMessageProblemState *state,
    CityMessageGetTime getTime, void *userData)
{
    state->problemAreaB = 0;
    state->problemCount = 0;
    state->lastUpdateTime = getTime(userData) - 10000u;
}

_Static_assert(sizeof(MenuMessageRecord) == 48 &&
    offsetof(MenuMessageRecord, message) == 0x0a &&
    offsetof(MenuMessageRecord, templateId) == 0x10,
    "native city-message reset fields");

/* Complete typed reuse of MissionRecordActions.c, qualified against the
 * native stores at004E1770. The child clock call occurs before the final
 * two transient counters are cleared. Other message bytes remain intact. */
void CityMessageInitializeScenario(
    const CityMessageScenarioReset *s)
{
    for (int32_t i = 0; i < CityMessageRecordCapacity; ++i) {
        s->messages[i].message = 0;
        s->messages[i].templateId = -1;
    }
    memset(s->populationShown, 0, 8);
    *s->messagesUsed = 0;
    memset(s->counts, 0, 20 * sizeof(*s->counts));
    memset(s->delays, 0, 20 * sizeof(*s->delays));
    memset(s->queue, 0, 20 * sizeof(*s->queue));
    s->populationShown[8] = 0;
    s->populationShown[9] = 0;
    *s->queueDelay = 0;
    *s->nextSequence = 0;
    *s->currentId = -1;
    *s->shownIndex = 0;
    *s->scrollPosition = 0;
    *s->listScroll = 0;
    *s->postedOnce = 1;
    *s->fireLastTime = 0;
    *s->collapseLastTime = 0;
    *s->reserved2 = 0;
    *s->reserved1 = 0;
    CityMessageInitializeProblemAreas(s->problem,
        s->getTime, s->clockUserData);
    *s->countProblem = 0;
    *s->queueReserved = 0;
}
