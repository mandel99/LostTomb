#pragma once

#include "runtime/SettingsIni.h"
#include "scenario/CampaignRecords.h"
#include "scenario/CampaignStart.h"

#include <stdint.h>
#include "building/BuildingRecord.h"

typedef struct CampaignContinueState {
    const CampaignIndex *index; /* 0x006FDD08 */
    SettingsFile *settings; /* 0x00E38E58 */
    uint8_t *currentWindowId; /* 0x00E38DDA */
    uint8_t *transitionMode; /* 0x00E38DD6 */
    uint8_t *redrawRequested; /* 0x00E38DCA */
    uint32_t *selectedChoice; /* 0x007027A4 */
    /* 0x007056C4, 0x007056C8, 0x007056B8 and 0x007056C0. */
    int32_t *focusIds[4];
    int32_t *previousCityOverlay; /* 0x00E94E10 */
    /* Current player's cells at 0x00EA5F8C and 0x00EA6018 + player*0x49D8. */
    uint32_t *cityStateWord;
    int32_t *difficulty;
    int32_t maximumDifficulty; /* 0x00E39080 */
    int32_t *specialMusicPlaying; /* 0x00F55B94 */
} CampaignContinueState;

typedef struct CampaignContinueOperations {
    void *userData;
    void (*createPlayer)(void *userData);          /* 0x00516C80 */
    void (*storeMissionRecords)(void *userData);  /* 0x004188F0 */
    void (*beginBriefing)(void *userData);         /* 0x004181E0 */
    void (*fadeMusic)(void *userData, int32_t value); /* 0x0053B690 */
    void (*selectionFailure)(void *userData, uint32_t origin);
} CampaignContinueOperations;

/* Complete typed translation of native 0x00418220 for its reachable state
   domain. selectionFailure must not return when the campaign invariant is
   violated, matching the terminal guard in the old verified C owner. */
void CampaignContinue(CampaignContinueState *state,
    const CampaignContinueOperations *operations);

/* Native 0x00418350: restore the preceding campaign choice, when present. */
void CampaignBriefingBack(CampaignContinueState *state);

typedef struct MissionReplayAvailabilityState {
    int32_t scenarioMode;              /* 0x00E38EBC */
    uint8_t gameIsReplay;             /* 0x007027B4 */
    const char *scenarioFilename;      /* 0x00E37078 */
    const char *mapsPrefix;            /* 0x0057626C */
    const char *pathSeparator;         /* 0x005761D0 */
    const char *replaySaveName;       /* 0x0057BFC4 */
    const char *readMode;              /* 0x005763BC */
} MissionReplayAvailabilityState;

typedef struct MissionReplayAvailabilityOperations {
    void *userData;
    int32_t (*customMapReplayAvailable)(void *userData,
        const char *mapPath);                               /* 0x005409D0 */
    const char *(*playerDirectory)(void *userData);        /* 0x005169C0 */
    void *(*openFile)(void *userData, const char *path,
        const char *mode);                                   /* 0x00561A0A */
    int32_t (*closeFile)(void *userData, void *file);      /* 0x00561994 */
} MissionReplayAvailabilityOperations;

/* Complete typed translation of native 0x004183D0. A custom map asks whether
   its map exists; a replayed campaign mission needs its replay autosave in
   the player directory. Native inputs guarantee that the assembled path fits
   its 100-byte stack buffer. */
uint8_t MissionReplayAvailable(
    const MissionReplayAvailabilityState *state,
    const MissionReplayAvailabilityOperations *operations);

typedef struct MissionReplayState {
    int32_t scenarioMode;            /* 0x00E38EBC */
    uint8_t *gameIsReplay;          /* 0x007027B4 */
    const char *scenarioFilename;    /* 0x00E37078 */
    uint32_t *pendingLoad;           /* 0x006059E8 */
    uint8_t *briefingFlag;           /* 0x006FDCB4 */
    uint32_t *selectionFlag;         /* 0x00605A3C */
    uint8_t *selectionByte;          /* 0x006DE515 */
    uint8_t *currentWindowId;       /* 0x00E38DDA */
    uint8_t *redrawRequested;        /* 0x00E38DCA */
} MissionReplayState;

typedef struct MissionReplayOperations {
    void *userData;
    void *(*openFile)(void *userData, const char *path, /* 0x00561A0A */
        const char *mode);
    void (*closeFile)(void *userData, void *file); /* 0x00561994 */
    void (*loadSavedGame)(void *userData, const char *path); /* 0x004D51B0 */
    void (*showMainMenu)(void *userData); /* 0x004CB6A0 */
    void (*beginBriefing)(void *userData); /* 0x004181E0 */
    void (*loadCustomMap)(void *userData, const char *filename, /* 0x005405B0 */
        int32_t mode);
    const char *(*playerDirectory)(void *userData); /* 0x005169C0 */
} MissionReplayOperations;

/* Complete typed translation of native 0x00418510. Ghidra has no function
   object at this dispatcher jump target; every instruction through its RET at
   0x00418632 was verified with the REA/Ghidra listing decoder. */
void MissionReplay(MissionReplayState *state,
    const MissionReplayOperations *operations);
/* Native 0x004EA830, the defeat dialog's replay button: a jump to
   0x00418510. */
void DefeatReplayMission(MissionReplayState *state,
    const MissionReplayOperations *operations);

typedef struct MissionAdvanceState {
    CampaignIndex *index;                   /* 0x006FDD08 */
    SettingsFile *settings;                 /* 0x00E38E58 */
    /* The current player's cells at player*0x49D8 + 0x00EA5B48 and
       + 0x00EA5CC0. */
    uint32_t currentCityValueA;
    uint32_t currentCityValueB;
    uint32_t *lastCityValueA;                   /* 0x00E38EB0 */
    uint32_t *lastCityValueB;                   /* 0x00E38EB4 */
    uint32_t *missionRunCount;                   /* 0x00E38EB8 */
    int32_t scenarioMode;                         /* 0x00E38EBC */
    uint8_t *gameIsReplay;                       /* 0x007027B4 */
    /* Three DWORDs at player*0x49D8 + 0x00EA5D40. */
    uint32_t *cityEndValues;
    uint32_t *selectionFlag;                      /* 0x00605A3C */
    uint8_t *selectionByte;                       /* 0x006DE515 */
    uint32_t *mapCampaignMode;                   /* 0x00704DB0 */
    uint32_t *mapMode;                            /* 0x00704DAC */
    uint8_t *selectedChoice;                      /* 0x007027A4 */
    uint32_t *latestPeriod;                       /* 0x007027B0 */
    uint32_t *selectedPeriod;                     /* 0x007027AC */
    uint32_t *campaignMenuMode;                  /* 0x006FDC98 */
    uint8_t *currentWindowId;                    /* 0x00E38DDA */
    uint8_t *redrawRequested;                     /* 0x00E38DCA */
    uint32_t *simulationFlagA;                   /* 0x00BC9694 */
    uint32_t *simulationFlagB;                   /* 0x00E94E0C */
    int32_t screenWidth;                          /* 0x00E38DB0 */
    int32_t screenHeight;                         /* 0x00E38DAC */
    void *campaign;                                /* 0x006FDD08 */
    const BuildingRecord *buildings; /* 0x007999D8 */
    int32_t buildingCount;
    MissionSpecialPositions *specialPositions; /* 0x0070278C */
    void *videoPlayer;                            /* 0x006FDC54 */
    const char *winMovieSmall;                   /* 0x0057BFF8 */
    const char *winMovieBig;                     /* 0x0057BFD8 */
} MissionAdvanceState;

typedef struct MissionAdvanceOperations {
    void *userData;
    const char *(*recordPath)(void *userData);   /* 0x00516A20 */
    /* Profile save on the campaign (thiscall); its result is unused. */
    uint8_t (*saveProfile)(void *campaign, const char *path); /* 0x0041B8A0 */
    void (*storeMissionRecords)(void *userData); /* 0x004188F0 */
    void (*showMapSelection)(void *userData);   /* 0x0041F870 */
    void (*beginBriefing)(void *userData);       /* 0x004181E0 */
    /* Video play on the player (thiscall). */
    void (*playVideo)(void *player, const char *path,
        int32_t x, int32_t y);                     /* 0x00413580 */
    void (*showMainMenu)(void *userData);       /* 0x004CB6A0 */
} MissionAdvanceOperations;

/* Complete typed translation of native 0x00418640. A nonnegative result from
   CampaignFindMission is an index within the campaign record count. */
void MissionAdvance(MissionAdvanceState *state,
    const MissionAdvanceOperations *operations);
