#pragma once

#include "runtime/SettingsIni.h"
#include "scenario/CampaignStart.h"

#include <stdint.h>

typedef struct MissionChoiceInputState {
    const CampaignIndex *index;
    const SettingsFile *settings;
    uint8_t inputEnabled;
    int32_t originX;
    int32_t originY;
    uint8_t *selectedChoice;
    uint8_t *redrawRequested;
} MissionChoiceInputState;

typedef struct MissionChoiceInputOperations {
    void *userData;
    int32_t (*mouseInside)(void *userData, int32_t x, int32_t y,
        int32_t width, int32_t height);
    void (*playFanfare)(void *userData, const char *path,
        uint32_t one, uint32_t zero);
    void (*selectionFailure)(void *userData, uint32_t origin);
} MissionChoiceInputOperations;

/* Complete typed translation of native 0x00419090. selectionFailure must not
   return, matching the old verified C owner's campaign invariant guard. */
void MissionChoiceHandleInput(
    MissionChoiceInputState *state,
    const MissionChoiceInputOperations *operations);

typedef struct IntermezzoState {
    int32_t screenWidth;
    int32_t screenHeight;
    uint32_t mode;
    uint32_t backgroundImage;
    int32_t scenarioMode;
    int8_t missionId;
    uint8_t classicalNames;
    int32_t *viewX;
    int32_t *viewY;
    int32_t *viewWidth;
    int32_t *viewHeight;
    uint32_t *musicFlagA;
    uint32_t *musicFlagB;
    uint8_t *redrawRequested;
} IntermezzoState;

typedef struct IntermezzoOperations {
    void *userData;
    void (*drawSprite)(void *userData, uint32_t image,
        int32_t x, int32_t y);
    void (*playMissionTrack)(void *userData, uint32_t victory,
        uint8_t classicalNames, int8_t missionId);
} IntermezzoOperations;

/* Complete typed translation of native 0x0041A850. */
void IntermezzoPrepare(IntermezzoState *state,
    const IntermezzoOperations *operations);

/* Complete typed translation of native 0x004181A0. */
int32_t MissionTransitionTextId(
    const CampaignIndex *index, const SettingsFile *settings,
    int32_t scenarioMode);

typedef struct MissionChoiceRenderState {
    const CampaignIndex *index;
    const SettingsFile *settings;
    uint8_t selectedChoice;
    int32_t originX;
    int32_t originY;
    int32_t screenWidth;
    int32_t screenHeight;
    int32_t choiceBackgroundImage;
    int32_t choiceLinkImageBase;
    int32_t markerImageBase;
    int32_t largeFont;
    int32_t blackFont;
    int32_t *panelX;
    int32_t *panelY;
    int32_t *viewX;
    int32_t *viewY;
    int32_t *viewWidth;
    int32_t *viewHeight;
} MissionChoiceRenderState;

typedef struct MissionChoiceRenderOperations {
    void *userData;
    int32_t (*mouseInside)(void *userData, int32_t x, int32_t y,
        int32_t width, int32_t height);                 /* 0x004CF620 */
    /* Sprite draw 0x0053E590 on the graphics object 0x00F55BB0. */
    void (*drawSprite)(void *userData, int32_t image,
        int32_t x, int32_t y);                          /* 0x0053E590 */
    void (*drawLanguage)(void *userData, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t font, int32_t color); /* 0x004CCBB0 */
    void (*drawLanguageMultiline)(void *userData, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color);                   /* 0x004CCFD0 */
} MissionChoiceRenderOperations;

/* Complete typed translations of native 0x00419140 and 0x0041AAA0. */
void MissionChoiceDrawMarkers(
    const MissionChoiceRenderState *state,
    const MissionChoiceRenderOperations *operations);
void MissionChoiceDraw(
    MissionChoiceRenderState *state,
    const MissionChoiceRenderOperations *operations);
