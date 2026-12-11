#ifndef PHARAOH_SCENARIO_CAMPAIGN_RECORDS_H
#define PHARAOH_SCENARIO_CAMPAIGN_RECORDS_H

#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/scenario/mission_records.h"

#include <stddef.h>
#include <stdint.h>

typedef struct PharaohMissionMonumentRecord {
    uint8_t active;
    uint8_t reserved_01;
    uint8_t result_id;
    uint8_t reserved_03;
    uint16_t type;
    uint8_t reserved_06[0x22];
    uint8_t tie_breaker;
    uint8_t reserved_29[0x19];
    uint8_t eligible;
    uint8_t reserved_43[0x37];
    int16_t value;
    uint8_t reserved_7c[0x14];
} PharaohMissionMonumentRecord;

typedef struct PharaohMissionBuildingRecord {
    uint8_t active;
    uint8_t reserved_01[5];
    uint16_t x;
    uint16_t y;
    uint8_t reserved_0a[6];
    uint16_t type;
    int16_t parent_offset;
    uint8_t reserved_14[84];
    uint16_t packed_low;
    uint8_t reserved_6a[2];
    uint16_t packed_first;
    uint8_t reserved_6e[2];
    uint16_t packed_high;
    uint8_t reserved_72[150];
} PharaohMissionBuildingRecord;

typedef struct PharaohMissionWinner {
    uint8_t result_id;
    uint8_t reserved_01[3];
    int32_t value;
    uint8_t tie_breaker;
    uint8_t reserved_09[3];
} PharaohMissionWinner;

typedef struct PharaohMissionSpecialPositions {
    uint16_t type_e5_x;
    uint16_t type_e5_y;
    uint16_t type_ea_x;
    uint16_t type_ea_y;
    uint16_t type_eb_x;
    uint16_t type_eb_y;
    uint16_t type_de_packed;
    uint16_t type_de_first;
    uint16_t type_e1_x;
    uint16_t type_e1_y;
    uint16_t type_e4_x;
    uint16_t type_e4_y;
} PharaohMissionSpecialPositions;

typedef struct PharaohMissionRecordState {
    const PharaohSettingsFile *settings;                 /* 0x00E38E58 */
    /* The current player's savings, player*0x49D8 + 0x00EA5CC0. */
    uint32_t current_personal_savings;
    uint32_t *stored_personal_savings;                   /* 0x006FDCB8 */
    const PharaohMissionMonumentRecord *monuments;       /* 0x00BCB9C8 */
    int32_t monument_count;                              /* 50 */
    const PharaohMissionBuildingRecord *buildings;       /* 0x007999D8 */
    int32_t building_count;                              /* 4000 */
    PharaohMissionWinner *winners;                       /* 0x006FDCBC */
    PharaohMissionSpecialPositions *special_positions;   /* 0x0070278C */
    /* The text selected by select_text. */
    const char *const *current_text;                     /* 0x00E20768 */
    void *campaign;                                      /* 0x006FDD08 */
} PharaohMissionRecordState;

typedef struct PharaohMissionRecordOperations {
    void *user_data;
    void (*select_text)(void *user_data, int32_t group,
        int32_t entry);                                  /* 0x004CC110 */
    const char *(*record_path)(void *user_data);         /* 0x00516A20 */
    /* Profile save on the campaign (thiscall); its result is unused. */
    uint8_t (*save_profile)(void *campaign, const char *path); /* 0x0041B8A0 */
} PharaohMissionRecordOperations;

_Static_assert(sizeof(PharaohMissionMonumentRecord) == 0x90,
    "native monument summary stride");
_Static_assert(offsetof(PharaohMissionMonumentRecord, type) == 4 &&
    offsetof(PharaohMissionMonumentRecord, tie_breaker) == 0x28 &&
    offsetof(PharaohMissionMonumentRecord, eligible) == 0x42 &&
    offsetof(PharaohMissionMonumentRecord, value) == 0x7a,
    "native monument summary offsets");
_Static_assert(sizeof(PharaohMissionBuildingRecord) == 0x108 &&
    offsetof(PharaohMissionBuildingRecord, type) == 0x10 &&
    offsetof(PharaohMissionBuildingRecord, packed_low) == 0x68 &&
    offsetof(PharaohMissionBuildingRecord, packed_first) == 0x6c &&
    offsetof(PharaohMissionBuildingRecord, packed_high) == 0x70,
    "native building summary layout");
_Static_assert(sizeof(PharaohMissionWinner) == 12,
    "native mission winner layout");

/* Complete typed translation of native 0x004188F0. */
void pharaoh_mission_records_store(PharaohMissionRecordState *state,
    const PharaohMissionRecordOperations *operations);

typedef struct PharaohMissionRecordApplyState {
    PharaohSettingsFile *settings;                       /* 0x00E38E58 */
    const PharaohMissionCarryRecords *finished;          /* 0x006FDCB8 */
    PharaohMissionCarryRecords *started;                 /* 0x006FDCE0 */
    const PharaohMissionSpecialPositions *special_positions; /* 0x0070278C */
    uint8_t *tutorial_legions_message_posted;            /* 0x006FDCB4 */
    /* The text selected by select_text. */
    const char *const *current_text;                     /* 0x00E20768 */
    const int32_t *current_player;                       /* 0x00EAAC28 */
    /* Receivers of the monument completion calls. */
    void *library;                                       /* 0x006FD5D8 */
    void *lighthouse;                                    /* 0x006DE548 */
    void *small_royal_tomb;                              /* 0x006F9320 */
    void *medium_royal_tomb;                             /* 0x006F5648 */
    void *large_royal_tomb;                              /* 0x006DE9E0 */
} PharaohMissionRecordApplyState;

typedef struct PharaohMissionRecordApplyOperations {
    void *user_data;
    void (*select_text)(void *user_data, int32_t group,
        int32_t entry);                                  /* 0x004CC110 */
    int32_t (*create_building)(void *user_data, int32_t player,
        int32_t type, int32_t x, int32_t y, int32_t reserved_a,
        int32_t reserved_b);                             /* 0x0046A400 */
    void (*place_building)(void *user_data, int32_t player, int32_t type,
        int32_t building_id, int32_t x, int32_t y, int32_t complete_a,
        int32_t complete_b, int32_t complete_c);         /* 0x00470990 */
    void (*complete_mausoleum)(void *user_data,
        int32_t building_id);                            /* 0x004DF2C0 */
    /* thiscall on the library. */
    void (*complete_library)(void *library,
        int32_t building_id);                            /* 0x0040D7F0 */
    /* thiscall on the lighthouse. */
    void (*complete_lighthouse)(void *lighthouse,
        int32_t building_id);                            /* 0x004E65A0 */
    /* thiscall on the royal tomb. */
    void (*complete_royal_tomb)(void *tomb,
        int32_t building_id);                            /* 0x00547AD0 */
    void (*finalize_records)(void *user_data);           /* 0x004DEA50 */
    /* Receives create_building, place_building and complete_mausoleum: the
       city that owns those contexts (the scene keeps user_data). */
    void *city_user_data;
} PharaohMissionRecordApplyOperations;

_Static_assert(sizeof(PharaohMissionLegionRecord) == 12 &&
    sizeof(PharaohMissionCarryRecords) == 40,
    "native mission carry record layout");

/* Complete typed translation of native 0x00418BF0. */
void pharaoh_mission_records_apply(PharaohMissionRecordApplyState *state,
    const PharaohMissionRecordApplyOperations *operations);

#endif
