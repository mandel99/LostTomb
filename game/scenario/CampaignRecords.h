#pragma once

#include "runtime/SettingsIni.h"
#include "scenario/MissionRecords.h"

#include <stddef.h>
#include <stdint.h>

typedef struct MissionMonumentRecord {
    uint8_t active;
    uint8_t reserved01;
    uint8_t resultId;
    uint8_t reserved03;
    uint16_t type;
    uint8_t reserved06[0x22];
    uint8_t tieBreaker;
    uint8_t reserved29[0x19];
    uint8_t eligible;
    uint8_t reserved43[0x37];
    int16_t value;
    uint8_t reserved7c[0x14];
} MissionMonumentRecord;

typedef struct MissionBuildingRecord {
    uint8_t active;
    uint8_t reserved01[5];
    uint16_t x;
    uint16_t y;
    uint8_t reserved0a[6];
    uint16_t type;
    int16_t parentOffset;
    uint8_t reserved14[84];
    uint16_t packedLow;
    uint8_t reserved6a[2];
    uint16_t packedFirst;
    uint8_t reserved6e[2];
    uint16_t packedHigh;
    uint8_t reserved72[150];
} MissionBuildingRecord;

typedef struct MissionWinner {
    uint8_t resultId;
    uint8_t reserved01[3];
    int32_t value;
    uint8_t tieBreaker;
    uint8_t reserved09[3];
} MissionWinner;

typedef struct MissionSpecialPositions {
    uint16_t typeE5X;
    uint16_t typeE5Y;
    uint16_t typeEaX;
    uint16_t typeEaY;
    uint16_t typeEbX;
    uint16_t typeEbY;
    uint16_t typeDePacked;
    uint16_t typeDeFirst;
    uint16_t typeE1X;
    uint16_t typeE1Y;
    uint16_t typeE4X;
    uint16_t typeE4Y;
} MissionSpecialPositions;

typedef struct MissionRecordState {
    const SettingsFile *settings;                 /* 0x00E38E58 */
    /* The current player's savings, player*0x49D8 + 0x00EA5CC0. */
    uint32_t currentPersonalSavings;
    uint32_t *storedPersonalSavings;                   /* 0x006FDCB8 */
    const MissionMonumentRecord *monuments;       /* 0x00BCB9C8 */
    int32_t monumentCount;                              /* 50 */
    const MissionBuildingRecord *buildings;       /* 0x007999D8 */
    int32_t buildingCount;                              /* 4000 */
    MissionWinner *winners;                       /* 0x006FDCBC */
    MissionSpecialPositions *specialPositions;   /* 0x0070278C */
    /* The text selected by selectText. */
    const char *const *currentText;                     /* 0x00E20768 */
    void *campaign;                                      /* 0x006FDD08 */
} MissionRecordState;

typedef struct MissionRecordOperations {
    void *userData;
    void (*selectText)(void *userData, int32_t group,
        int32_t entry);                                  /* 0x004CC110 */
    const char *(*recordPath)(void *userData);         /* 0x00516A20 */
    /* Profile save on the campaign (thiscall); its result is unused. */
    uint8_t (*saveProfile)(void *campaign, const char *path); /* 0x0041B8A0 */
} MissionRecordOperations;

_Static_assert(sizeof(MissionMonumentRecord) == 0x90,
    "native monument summary stride");
_Static_assert(offsetof(MissionMonumentRecord, type) == 4 &&
    offsetof(MissionMonumentRecord, tieBreaker) == 0x28 &&
    offsetof(MissionMonumentRecord, eligible) == 0x42 &&
    offsetof(MissionMonumentRecord, value) == 0x7a,
    "native monument summary offsets");
_Static_assert(sizeof(MissionBuildingRecord) == 0x108 &&
    offsetof(MissionBuildingRecord, type) == 0x10 &&
    offsetof(MissionBuildingRecord, packedLow) == 0x68 &&
    offsetof(MissionBuildingRecord, packedFirst) == 0x6c &&
    offsetof(MissionBuildingRecord, packedHigh) == 0x70,
    "native building summary layout");
_Static_assert(sizeof(MissionWinner) == 12,
    "native mission winner layout");

/* Complete typed translation of native 0x004188F0. */
void MissionRecordsStore(MissionRecordState *state,
    const MissionRecordOperations *operations);

typedef struct MissionRecordApplyState {
    SettingsFile *settings;                       /* 0x00E38E58 */
    const MissionCarryRecords *finished;          /* 0x006FDCB8 */
    MissionCarryRecords *started;                 /* 0x006FDCE0 */
    const MissionSpecialPositions *specialPositions; /* 0x0070278C */
    uint8_t *tutorialLegionsMessagePosted;            /* 0x006FDCB4 */
    /* The text selected by selectText. */
    const char *const *currentText;                     /* 0x00E20768 */
    const int32_t *currentPlayer;                       /* 0x00EAAC28 */
    /* Receivers of the monument completion calls. */
    void *library;                                       /* 0x006FD5D8 */
    void *lighthouse;                                    /* 0x006DE548 */
    void *smallRoyalTomb;                              /* 0x006F9320 */
    void *mediumRoyalTomb;                             /* 0x006F5648 */
    void *largeRoyalTomb;                              /* 0x006DE9E0 */
} MissionRecordApplyState;

typedef struct MissionRecordApplyOperations {
    void *userData;
    void (*selectText)(void *userData, int32_t group,
        int32_t entry);                                  /* 0x004CC110 */
    int32_t (*createBuilding)(void *userData, int32_t player,
        int32_t type, int32_t x, int32_t y, int32_t reservedA,
        int32_t reservedB);                             /* 0x0046A400 */
    void (*placeBuilding)(void *userData, int32_t player, int32_t type,
        int32_t buildingId, int32_t x, int32_t y, int32_t completeA,
        int32_t completeB, int32_t completeC);         /* 0x00470990 */
    void (*completeMausoleum)(void *userData,
        int32_t buildingId);                            /* 0x004DF2C0 */
    /* thiscall on the library. */
    void (*completeLibrary)(void *library,
        int32_t buildingId);                            /* 0x0040D7F0 */
    /* thiscall on the lighthouse. */
    void (*completeLighthouse)(void *lighthouse,
        int32_t buildingId);                            /* 0x004E65A0 */
    /* thiscall on the royal tomb. */
    void (*completeRoyalTomb)(void *tomb,
        int32_t buildingId);                            /* 0x00547AD0 */
    void (*finalizeRecords)(void *userData);           /* 0x004DEA50 */
    /* Receives createBuilding, placeBuilding and completeMausoleum: the
       city that owns those contexts (the scene keeps userData). */
    void *cityUserData;
} MissionRecordApplyOperations;

_Static_assert(sizeof(MissionLegionRecord) == 12 &&
    sizeof(MissionCarryRecords) == 40,
    "native mission carry record layout");

/* Complete typed translation of native 0x00418BF0. */
void MissionRecordsApply(MissionRecordApplyState *state,
    const MissionRecordApplyOperations *operations);
