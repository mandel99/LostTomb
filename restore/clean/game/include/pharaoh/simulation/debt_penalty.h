#ifndef PHARAOH_SIMULATION_DEBT_PENALTY_H
#define PHARAOH_SIMULATION_DEBT_PENALTY_H

#include <stdint.h>

#include "pharaoh/ui/city_message_publish.h"

typedef struct PharaohDebtPenaltyContext {
    uint8_t *players;                       /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;         /* 0x00EAAC28 */
    const int32_t *difficulty;              /* 0x00E39080 */
    const int32_t *penalties;               /* 0x005DA330, 51 DWORDs; index difficulty * 10 + years */
    int32_t *kingdom_rating;                /* current player +0x42D8, changed by 0x004E96C0 */
    uint32_t *event_popup;                  /* 0x00E950DC */
    const PharaohCityMessagePublishContext *messages; /* 0x004E0CF0 */
} PharaohDebtPenaltyContext;

/* Complete typed C translation of Pharaoh.exe 0x00452160: count months in debt
   (player +0x482C); every 12th month the debt year count (+0x4830, at most
   10) costs kingdom rating and posts message 0x79. A positive treasury resets
   both counters. Callers discard the native EAX. */
void pharaoh_city_debt_month_tick(PharaohDebtPenaltyContext *c);

#endif
