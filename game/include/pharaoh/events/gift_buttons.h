#ifndef PHARAOH_EVENTS_GIFT_BUTTONS_H
#define PHARAOH_EVENTS_GIFT_BUTTONS_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"

/* The accept, refuse and later buttons of the gift dialog. The shown
   message 0x00E951E4 selects a 0x30-byte message record whose posted event
   payload starts at 0x00E95238; its unused_phrase_b word is cleared before
   the gift event is looked up. */
typedef struct PharaohGiftButtonContext {
    PharaohScenarioEventManager *manager; /* 0x00785D70 */
    const uint8_t *dialog_flags;          /* 0x00D3B186: 4 accept, 1 refuse, 2 later */
    const int32_t *shown_message;         /* 0x00E951E4 */
    uint8_t *message_payloads;            /* 0x00E95238, stride 0x30 */
    uint8_t *players;                     /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;       /* 0x00EAAC28 */
    void *user_data;
    void (*process)(void *user_data, PharaohScenarioEvent *event); /* 0x0044E890 */
    void (*close_dialog)(void *user_data);                         /* 0x004C7F30 */
    void (*determine_resources)(void *user_data);                  /* 0x005596D0 */
} PharaohGiftButtonContext;

/* 0x0044EDD0 (thiscall on the event object): the active gift whose amount
   and item match the payload; its id becomes its slot. */
PharaohScenarioEvent *pharaoh_gift_for_message(
    PharaohScenarioEventManager *manager,
    const PharaohEventMessagePayload *payload);
/* 0x0044EE30, 0x0044EEA0 and 0x0044EEF0. */
void pharaoh_gift_accept(const PharaohGiftButtonContext *c);
void pharaoh_gift_refuse(const PharaohGiftButtonContext *c);
void pharaoh_gift_later(const PharaohGiftButtonContext *c);

#endif
