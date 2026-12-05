#ifndef PHARAOH_EVENTS_INVASION_WARNING_H
#define PHARAOH_EVENTS_INVASION_WARNING_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"
#include "pharaoh/ui/city_message_publish.h"

typedef struct PharaohInvasionWarningContext {
    const PharaohEventQueryContext *query;       /* the event manager view */
    const PharaohEmpireCityRecord *cities;       /* 0x0077DE00, read by 0x004449D0 */
    const PharaohEventCalendarView *calendar;
    const int16_t *warning_argument;             /* 0x00775900 */
    uint32_t *event_popup;                       /* 0x00E950DC */
    const PharaohCityMessagePublishContext *messages; /* 0x004E0CF0 */
} PharaohInvasionWarningContext;

/* Complete typed C translation of Pharaoh.exe 0x004463C0: message 0x85 for an
   invasion event (type 2) of kind 1 (enemy), 2/3 (by favour) or 4. Kind 3
   builds its payload but posts nothing. The native payload locals that the
   builder does not write start as zero here. */
void pharaoh_invasion_warning_post(const PharaohInvasionWarningContext *c, int32_t event_id,
    uint32_t argument);

#endif
