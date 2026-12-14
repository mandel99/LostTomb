#pragma once

#include "walker/RecordQueries.h"
#include "events/EventQueries.h"
#include "military/FormationRecord.h"

typedef struct FormationUnitModel {
    uint16_t value;
    uint8_t opaque02[54];
} FormationUnitModel;
typedef struct FormationCountContext {
    FormationRecord *formations; /* 0x00BCB9C8, 50 records, stride 144 */
    WalkerRecord *walkers; /* 0x00BCD5F8, 2000 records, stride 388 */
    const FormationUnitModel *models; /* 0x007090D0, stride 56 */
    uint32_t *totals[4]; /* 0x00D05630 0x00D05634 0x00D05638 0x00D0563C */
    int32_t *eventIds; /* 0x00BCA45C, capacity 49 */
    uint8_t *eventFlags; /* 0x00BCA428, capacity 49 */
    uint8_t *playerCounters; /* 0x00EA5ED5 + player*0x49D8 */
    ScenarioEvent *events; /* 0x00785D74, stride 124 */
    const int32_t *eventCount; /* 0x00785D70 */
} FormationCountContext;

/* Complete004B7C80. Borrow genuine shared native pools/counters. Retain
   fixed scans, BYTE/WORD wraps, native byte-count readiness scan and real C
   children. Event/model fields without known semantics remain opaque. */
void FormationCalculateFigures(const FormationCountContext *);
