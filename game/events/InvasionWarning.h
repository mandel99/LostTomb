#pragma once

#include <stdint.h>

#include "events/EventQueries.h"
#include "ui/CityMessagePublish.h"

typedef struct InvasionWarningContext {
    const EventQueryContext *query;       /* the event manager view */
    const EmpireCityRecord *cities;       /* 0x0077DE00, read by 0x004449D0 */
    const EventCalendarView *calendar;
    const int16_t *warningArgument;             /* 0x00775900 */
    uint32_t *eventPopup;                       /* 0x00E950DC */
    const CityMessagePublishContext *messages; /* 0x004E0CF0 */
} InvasionWarningContext;

/* Complete typed C translation of Pharaoh.exe 0x004463C0: message 0x85 for an
   invasion event (type 2) of kind 1 (enemy), 2/3 (by favour) or 4. Kind 3
   builds its payload but posts nothing. The native payload locals that the
   builder does not write start as zero here. */
void InvasionWarningPost(const InvasionWarningContext *c, int32_t eventId,
    uint32_t argument);
