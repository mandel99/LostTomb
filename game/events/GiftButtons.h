#pragma once

#include <stdint.h>

#include "events/EventQueries.h"
#include "scenario/PlayerRecord.h"
#include "ui/CityMessageRecord.h"

/* The accept, refuse and later buttons of the gift dialog. The shown
   message 0x00E951E4 selects a message record whose phrases hold the posted
   event payload; its unusedPhraseB word is cleared before
   the gift event is looked up. */
typedef struct GiftButtonContext {
    ScenarioEventManager *manager; /* 0x00785D70 */
    const uint8_t *dialogFlags;          /* 0x00D3B186: 4 accept, 1 refuse, 2 later */
    const int32_t *shownMessage;         /* 0x00E951E4 */
    CityMessageRecord *messages;         /* 0x00E95228 */
    CityRecord *players;                     /* 0x00EA1870 */
    const uint32_t *currentPlayer;       /* 0x00EAAC28 */
    void *userData;
    void (*process)(void *userData, ScenarioEvent *event); /* 0x0044E890 */
    void (*closeDialog)(void *userData);                         /* 0x004C7F30 */
    void (*determineResources)(void *userData);                  /* 0x005596D0 */
} GiftButtonContext;

/* 0x0044EDD0 (thiscall on the event object): the active gift whose amount
   and item match the payload; its id becomes its slot. */
ScenarioEvent *GiftForMessage(
    ScenarioEventManager *manager,
    const EventMessagePayload *payload);
/* 0x0044EE30, 0x0044EEA0 and 0x0044EEF0. */
void GiftAccept(const GiftButtonContext *c);
void GiftRefuse(const GiftButtonContext *c);
void GiftLater(const GiftButtonContext *c);
