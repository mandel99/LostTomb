#ifndef PHARAOH_MILITARY_FORMATION_COUNTS_H
#define PHARAOH_MILITARY_FORMATION_COUNTS_H

#include "pharaoh/walker/record_queries.h"
#include "pharaoh/events/event_queries.h"

typedef union PharaohFormationCountRecord {
    uint32_t words[36];
    struct {
        uint8_t state,reserved_01[2],all_members_flag;
        int16_t type;
        int16_t building_id; /* the fort */
        int16_t members[16];
        uint8_t member_count,reserved_29[25],flag_42,reserved_43[3];
        int16_t recruit_type;
        uint8_t reserved_48[2];
        uint16_t damage_total,model_total;
        uint8_t reserved_4e[12];
        uint16_t ready;
        uint8_t reserved_5c[11],flag_67,reserved_68,skip_69,reserved_6a[14];
        int16_t event_id;
        int16_t strength; /* raised as recruits join */
        uint8_t reserved_7c[6];
        int16_t deployment_status; /* signed selection gate, BCBA4A+id*144 */
        int32_t ship_walker_id;
        uint8_t reserved_88[8];
    } fields;
} PharaohFormationCountRecord;
typedef struct PharaohFormationUnitModel {
    uint16_t value;
    uint8_t opaque_02[54];
} PharaohFormationUnitModel;
typedef struct PharaohFormationCountContext {
    PharaohFormationCountRecord *formations; /* 0x00BCB9C8, 50 records, stride 144 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8, 2000 records, stride 388 */
    const PharaohFormationUnitModel *models; /* 0x007090D0, stride 56 */
    uint32_t *totals[4]; /* 0x00D05630 0x00D05634 0x00D05638 0x00D0563C */
    int32_t *event_ids; /* 0x00BCA45C, capacity 49 */
    uint8_t *event_flags; /* 0x00BCA428, capacity 49 */
    uint8_t *player_counters; /* 0x00EA5ED5 + player*0x49D8 */
    PharaohScenarioEvent *events; /* 0x00785D74, stride 124 */
    const int32_t *event_count; /* 0x00785D70 */
} PharaohFormationCountContext;

/* Complete004B7C80. Borrow genuine shared native pools/counters. Retain
   fixed scans, BYTE/WORD wraps, native byte-count readiness scan and real C
   children. Event/model fields without known semantics remain opaque. */
void pharaoh_formation_calculate_figures(const PharaohFormationCountContext *);

#endif
