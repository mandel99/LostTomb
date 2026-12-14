#pragma once

#include <stdint.h>

#include "events/EventQueries.h"
#include "scenario/PlayerRecord.h"

/* Gift event states set or read by the gift process 0x0044E890: in 6 it
   pays the gift into the treasury or storage and links onCompleted, in 7
   it links onRefusal, in 8 (set after the last unanswered notice) it
   links onTooLate; each then sets 9, after which it does nothing. The
   notice stages 1 to 5 stay numeric. */
typedef enum GiftState {
    /* A notice with the alternative phrase counts one state lower. */
    GiftStateOffered = 2,
    GiftStateReminded = 4,
    GiftStateLastNoticeAlternative = 5,
    GiftStateAccepted = 6,
    GiftStateRefused = 7,
    GiftStateTooLate = 8,
    GiftStateFinished = 9
} GiftState;

typedef struct GiftEventOperations {
    void *userData;
    int32_t (*announcementText)(void *, ScenarioEvent *event);          /* 0x0044F660 */
    void (*buildPayload)(void *, ScenarioEvent *event, EventMessagePayload *p); /* 0x0044E6F0 */
    int32_t (*storeCapacity)(void *, uint32_t player, int32_t resource);       /* 0x0045AAC0 */
    int32_t (*storeAnywhere)(void *, int32_t resource, int32_t amount, int32_t flags); /* 0x0045AFE0 */
    void (*post)(void *, int32_t message, int32_t id, EventMessagePayload *p); /* 0x004E0CF0 (m, id, 0, p, 0) */
    uint8_t (*linkDistinct)(void *, ScenarioEvent *event, int32_t linked); /* 0x004496D0 AL */
    int32_t (*reasonPhrase)(void *, ScenarioEvent *event, int32_t reason); /* 0x0044FD30 */
    void (*scheduleFollowup)(void *, ScenarioEvent *event, int32_t linked, int16_t phrase); /* 0x0044C490 */
} GiftEventOperations;

typedef struct GiftEventState {
    CityRecord *players;               /* 0x00EA1870 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    uint32_t *eventPopup;          /* 0x00E950DC */
    const int32_t *year;            /* 0x0078D7BC */
    const int32_t *month;           /* 0x0078D7C0 */
    const int16_t *startYear;      /* 0x007848D8 */
} GiftEventState;

/* Complete typed C translation of Pharaoh.exe 0x0044E890 (thiscall event):
   a gift of `amount` goods (or money, item 0x24) is announced on its date
   with room-dependent texts and states 1/2, re-announced after the months
   run out (3/4, then 5/8), and delivered (state 6), refused (7) or lost (8)
   with the linked follow-up; state 9 is finished. */
void GiftEventProcess(const GiftEventState *s,
    const GiftEventOperations *o, ScenarioEvent *event);
