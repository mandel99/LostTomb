#ifndef PHARAOH_SCENARIO_MISSION_RESULT_RECORD_H
#define PHARAOH_SCENARIO_MISSION_RESULT_RECORD_H

#include <stdint.h>

/* Native 0x4C-byte mission result record (0x007009DC + mission * 0x4C). */
typedef struct PharaohMissionResultRecord {
    int32_t score_value;          /* +0x00 */
    int32_t mission;              /* +0x04 */
    char player_name[0x20];       /* +0x08 */
    int32_t culture;              /* +0x28 player +0x42CC */
    int32_t prosperity;           /* +0x2C player +0x42D0 */
    int32_t kingdom;              /* +0x30 player +0x42D8 */
    int32_t population;           /* +0x34 player +0x24 */
    int32_t treasury;             /* +0x38 player +0x0C */
    int32_t months;               /* +0x3C */
    int32_t monuments;            /* +0x40 player +0x47A8 */
    int32_t rank;                 /* +0x44 */
    int32_t completed;            /* +0x48 */
} PharaohMissionResultRecord;

typedef struct PharaohMissionResultContext {
    PharaohMissionResultRecord *records;   /* 0x007009DC */
    const uint8_t *players;                /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;        /* 0x00EAAC28 */
    const char *player_name;               /* 0x00E38E74 */
    void *campaign;                        /* 0x006FDD08 */
    void *user_data;
    const char *(*record_path)(void *);    /* 0x00516A20 */
    /* Profile save on the campaign (thiscall); its result is unused. */
    uint8_t (*save_profile)(void *campaign, const char *path); /* 0x0041B8A0 */
} PharaohMissionResultContext;

/* Complete typed C translation of Pharaoh.exe 0x0041C600: record the current
   player's mission result and save the campaign profile. */
void pharaoh_mission_result_record(const PharaohMissionResultContext *c, int32_t mission,
    int32_t rank, int32_t score_value, int32_t months);

#endif
