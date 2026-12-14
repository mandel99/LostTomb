#pragma once

#include "runtime/FileList.h"
#include "ui/PanelFrame.h"

#include <stddef.h>

enum {
    PlayerSelectionVisibleRows = 12,
    PlayerNameCapacity = 32,
    PlayerPathBytes = 260
};

typedef struct PlayerSelectionState {
    FileList *profiles; /* 0x00EADFA8, count 0x00EADFB0 */
    /* 0x00E38E74, the settings record 0x00E38E58 + 0x1C that 0x005169C0
       and 0x00516A20 append to their save paths. The owner binds this to
       that one cell; this state keeps no copy of its own. */
    char *playerName;
    int32_t selectedProfile;
    int32_t firstVisibleProfile; /* 0x00EADFC8 */
    int32_t selectedNameChoice;
    uint8_t *redraw; /* 0x00E38DCA */
    /* The static path buffers the native helpers return. */
    char *recordPath; /* 0x00EADDA0, 0x00516A20's buffer */
    char *directoryPath; /* 0x00EADEA4, 0x005169C0's buffer */
} PlayerSelectionState;

typedef struct PlayerSelectionDrawOperations {
    void *userData;
    void (*drawLanguage)(void *userData, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color);
    void (*drawText)(void *userData, const char *text, int32_t x,
        int32_t y, int32_t font, int32_t color);
    void (*drawCaret)(void *userData, const char *text, int32_t x,
        int32_t y, int32_t font, int32_t color);
    void (*drawSprite)(void *userData, int32_t image, int32_t x, int32_t y);
    int32_t panelImageBase;
    int32_t innerPanelImageBase;
    int32_t buttonImageBase;
    int32_t arrowImageBase;
    int32_t scrollbarThumbImage;
    int32_t acceptImage;
} PlayerSelectionDrawOperations;

typedef struct PlayerDeleteOperations {
    void *userData;
    int32_t (*deleteFile)(void *userData, const char *path);
    int32_t (*removeDirectory)(void *userData, const char *path);
    void (*reloadProfiles)(void *userData, int32_t previousProfile);
} PlayerDeleteOperations;

/* Native 0x00516B50/0x00516BB0: load Save\\*.dat, remove extensions,
   sort names case-insensitively and restore the previous profile index. */
int32_t PlayerSelectionLoadProfiles(
    PlayerSelectionState *state, int32_t previousProfile);
/* Complete typed translation of native list loader 0x00516B50 (pattern). */
void PlayerSelectionLoadProfileList(
    PlayerSelectionState *state, const char *pattern);
int32_t PlayerSelectionImageButtonCount(void);

/* Stateful selection helpers; native 0x00516890 scrolls the profile list. */
int32_t PlayerSelectionSelectVisible(
    PlayerSelectionState *state, int32_t visibleRow);
/* direction is 0x00D3B198: 0 up, 1 down. */
void PlayerSelectionScroll(
    PlayerSelectionState *state, int32_t direction);
int32_t PlayerSelectionDragScrollbar(
    PlayerSelectionState *state, int32_t mouseY, int32_t originY);

/* Native 0x0041ACD0 and the path helpers 0x005169C0/0x00516A20. */
void PlayerNameTrim(char name[PlayerNameCapacity]);
char *PlayerDirectoryPath(char *destination, const char *name);
char *PlayerRecordPath(char *destination, const char *name);
int32_t PlayerSelectionFindProfile(
    const PlayerSelectionState *state, const char *name);
int32_t PlayerProfilePaths(const char *name,
    char *directory, size_t directoryCapacity,
    char *profile, size_t profileCapacity);

/* Complete typed translation of native delete confirmation callback
   0x00516DD0.  The filesystem endpoints remain explicit host operations. */
void PlayerSelectionConfirmDelete(
    PlayerSelectionState *state, uint8_t accepted,
    const PlayerDeleteOperations *operations);

/* Complete typed translations of native 0x0040C890 and 0x0040C810. */
void PlayerNameChoicesOpen(uint8_t *currentWindowId,
    uint8_t *redrawRequested);
void PlayerNameChoicesClose(uint32_t *menuActionReset,
    uint8_t *currentWindowId, uint8_t *redrawRequested);

/* Native 0x00516630/0x00516720, with host supplied bitmap-asset drawing. */
void PlayerSelectionDraw(
    const PlayerSelectionState *state,
    const PlayerSelectionDrawOperations *operations,
    int32_t originX, int32_t originY, int32_t focusedButton);

/* Native 0x00520B90. The background is the state-zero menu image drawn by
   0x00520B60; this function draws the centered name-entry panel above it. */
void PlayerNameInputDraw(
    const PlayerSelectionState *state,
    const PlayerSelectionDrawOperations *operations,
    int32_t originX, int32_t originY, int32_t focusedButton);

/* Native 0x00520D00: 42 catalog entries and the close button. */
void PlayerNameChoicesDraw(
    const PlayerSelectionState *state,
    const PlayerSelectionDrawOperations *operations,
    int32_t originX, int32_t originY, int32_t focusedButton);
