#pragma once

#include <stdint.h>

#include "ui/CityMessagePublish.h"
#include "scenario/PlayerRecord.h"

typedef struct DebtPenaltyContext {
    CityRecord *players;                       /* 0x00EA1870 */
    const uint32_t *currentPlayer;         /* 0x00EAAC28 */
    const int32_t *difficulty;              /* 0x00E39080 */
    const int32_t *penalties;               /* 0x005DA330, 51 DWORDs; index difficulty * 10 + years */
    int32_t *kingdomRating;                /* current player +0x42D8, changed by 0x004E96C0 */
    uint32_t *eventPopup;                  /* 0x00E950DC */
    const CityMessagePublishContext *messages; /* 0x004E0CF0 */
} DebtPenaltyContext;

/* Complete typed C translation of Pharaoh.exe 0x00452160: count months in debt
   (player +0x482C); every 12th month the debt year count (+0x4830, at most
   10) costs kingdom rating and posts message 0x79. A positive treasury resets
   both counters. Callers discard the native EAX. */
void CityDebtMonthTick(DebtPenaltyContext *c);
