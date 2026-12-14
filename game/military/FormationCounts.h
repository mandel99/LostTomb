#pragma once

#include "walker/RecordQueries.h"
#include "events/EventQueries.h"

typedef union FormationCountRecord {
    uint32_t words[36];
    struct {
        uint8_t state,reserved01[2],allMembersFlag;
        int16_t type;
        int16_t buildingId; /* the fort */
        int16_t members[16];
        uint8_t memberCount,reserved29[25],flag42,reserved43[3];
        int16_t recruitType;
        uint8_t reserved48[2];
        uint16_t damageTotal,modelTotal;
        uint8_t reserved4e[12];
        uint16_t ready;
        uint8_t reserved5c[11],flag67,reserved68,skip69,reserved6a[14];
        int16_t eventId;
        int16_t strength; /* raised as recruits join */
        uint8_t reserved7c[6];
        int16_t deploymentStatus; /* signed selection gate, BCBA4A+id*144 */
        int32_t shipWalkerId;
        uint8_t reserved88[8];
    } fields;
} FormationCountRecord;
typedef struct FormationUnitModel {
    uint16_t value;
    uint8_t opaque02[54];
} FormationUnitModel;
typedef struct FormationCountContext {
    FormationCountRecord *formations; /* 0x00BCB9C8, 50 records, stride 144 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8, 2000 records, stride 388 */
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
