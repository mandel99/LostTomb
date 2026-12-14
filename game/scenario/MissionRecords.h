#pragma once

#include <stdint.h>

enum {
    MissionLegionKinds = 3,
    MissionLegionNone = 0xff
};

typedef struct MissionLegionRecord {
    uint8_t legionId;
    uint8_t reserved01[3];
    int32_t experience;
    uint8_t soldiers;
    uint8_t reserved09[3];
} MissionLegionRecord;

typedef struct MissionCarryRecords {
    int32_t savings;
    MissionLegionRecord legions[MissionLegionKinds];
} MissionCarryRecords;

/* The native records live at 0x006FDCB8. */
typedef struct MissionRecordsState {
    MissionCarryRecords finished;
    MissionCarryRecords started;
} MissionRecordsState;

void MissionRecordsReset(MissionRecordsState *state);
