#ifndef PHARAOH_EVENTS_GIFT_EVENT_H
#define PHARAOH_EVENTS_GIFT_EVENT_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"

/* Gift event states set or read by the gift process 0x0044E890: in 6 it
   pays the gift into the treasury or storage and links on_completed, in 7
   it links on_refusal, in 8 (set after the last unanswered notice) it
   links on_too_late; each then sets 9, after which it does nothing. The
   notice stages 1 to 5 stay numeric. */
typedef enum PharaohGiftState {
    GiftStateAccepted = 6,
    GiftStateRefused = 7,
    GiftStateTooLate = 8,
    GiftStateFinished = 9
} PharaohGiftState;

typedef struct PharaohGiftEventOperations {
    void *user_data;
    int32_t (*announcement_text)(void *, PharaohScenarioEvent *event);          /* 0x0044F660 */
    void (*build_payload)(void *, PharaohScenarioEvent *event, PharaohEventMessagePayload *p); /* 0x0044E6F0 */
    int32_t (*store_capacity)(void *, uint32_t player, int32_t resource);       /* 0x0045AAC0 */
    int32_t (*store_anywhere)(void *, int32_t resource, int32_t amount, int32_t flags); /* 0x0045AFE0 */
    void (*post)(void *, int32_t message, int32_t id, PharaohEventMessagePayload *p); /* 0x004E0CF0 (m, id, 0, p, 0) */
    uint8_t (*link_distinct)(void *, PharaohScenarioEvent *event, int32_t linked); /* 0x004496D0 AL */
    int32_t (*reason_phrase)(void *, PharaohScenarioEvent *event, int32_t reason); /* 0x0044FD30 */
    void (*schedule_followup)(void *, PharaohScenarioEvent *event, int32_t linked, int16_t phrase); /* 0x0044C490 */
} PharaohGiftEventOperations;

typedef struct PharaohGiftEventState {
    uint8_t *players;               /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    uint32_t *event_popup;          /* 0x00E950DC */
    const int32_t *year;            /* 0x0078D7BC */
    const int32_t *month;           /* 0x0078D7C0 */
    const int16_t *start_year;      /* 0x007848D8 */
} PharaohGiftEventState;

/* Complete typed C translation of Pharaoh.exe 0x0044E890 (thiscall event):
   a gift of `amount` goods (or money, item 0x24) is announced on its date
   with room-dependent texts and states 1/2, re-announced after the months
   run out (3/4, then 5/8), and delivered (state 6), refused (7) or lost (8)
   with the linked follow-up; state 9 is finished. */
void pharaoh_gift_event_process(const PharaohGiftEventState *s,
    const PharaohGiftEventOperations *o, PharaohScenarioEvent *event);

#endif
