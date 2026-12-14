#pragma once

#include "runtime/FileLoading.h"
#include "scenario/CampaignStart.h"

typedef struct MainMenuWindowState {
    uint8_t campaignPeriodOpen;     /* 0x00D3B189 */
    uint8_t menuActive;              /* 0x00D3B188 */
    uint8_t saveDirectoryHasFiles; /* 0x00D3B18A */
    uint8_t selectedSaveAvailable;  /* 0x00D3B18B */
    uint8_t activeWindow;            /* 0x00E38DDA */
    uint8_t redrawRequested;         /* 0x00E38DCA */
} MainMenuWindowState;

typedef struct MainMenuOpenOperations {
    void *userData;
    ReadOnlyFile *(*openFile)(void *userData, const char *filename,
                                      const char *mode);
    int32_t (*closeFile)(void *userData, ReadOnlyFile *file);
    int32_t (*countMatchingFiles)(void *userData, const char *pattern,
                                    int32_t searchMode);
} MainMenuOpenOperations;

typedef struct MainMenuOpenContext {
    const CampaignIndex *campaignIndex;
    MainMenuWindowState *state;
    const char *selectedSaveFilename;
    const char *saveDirectory;
    const MainMenuOpenOperations *operations;
} MainMenuOpenContext;

typedef struct MainMenuActionState {
    MainMenuWindowState *windowState;
    uint8_t *currentWindowId;            /* 0x00E38DDA */
    uint8_t *redrawRequested;             /* 0x00E38DCA */
    uint32_t *selectionFlag605a3c;       /* 0x00605A3C */
    uint8_t *selectionFlag6de515;        /* 0x006DE515 */
    uint32_t *mainMenuField7027ac;      /* 0x007027AC */
    uint32_t *mainMenuField7027b0;      /* 0x007027B0 */
    uint32_t *campaignMode6fdc98;        /* 0x006FDC98 */
    uint32_t *campaignModeE38ebc;        /* 0x00E38EBC */
    uint32_t *mapMode704dac;             /* 0x00704DAC */
    uint32_t *mapChanged704db0;          /* 0x00704DB0 */
    uint32_t *loadDialogReturnWindow;   /* 0x00D3B1BC */
} MainMenuActionState;

typedef struct MainMenuActionOperations {
    void *userData;
    void (*stopSound)(void *userData); /* 0x0055F561, receiver 0x00E92BF8 */
    void (*loadSelectedSave)(void *userData, const char *path); /* 0x004D5100 */
    int32_t (*hasCampaignHistory)(void *userData); /* 0x0041BA80, receiver 0x006FDD08 */
    int32_t (*confirmCampaignRestart)(void *userData); /* 0x00538CD0 */
    void (*openMapSelection)(void *userData); /* 0x0041F870 */
    void (*openSavedGameDialog)(void *userData); /* 0x00402450 */
    void (*openPlayerSelection)(void *userData); /* 0x00516BB0 */
} MainMenuActionOperations;

typedef struct MainMenuActionContext {
    MainMenuActionState *state;
    const MainMenuActionOperations *operations;
    const char *selectedSavePath; /* 0x00700998 */
} MainMenuActionContext;

/* Native entry 0x004CB6A0. Updates menu availability and opens screen 0x30. */
void MainMenuWindowShow(const MainMenuOpenContext *context);

/* Native state-0x30 callbacks from table 0x005E0408, action IDs 0 through 4. */
void MainMenuRunContinue(
    const MainMenuActionContext *context);
void MainMenuRunCampaign(
    const MainMenuActionContext *context);
void MainMenuRunLoadSave(
    const MainMenuActionContext *context);
void MainMenuRunCustomMaps(
    const MainMenuActionContext *context);
void MainMenuDispatchAction(
    const MainMenuActionContext *context, int32_t action);
