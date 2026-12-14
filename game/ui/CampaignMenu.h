#pragma once

#include "runtime/TimedWindowTransition.h"
#include "runtime/TextLoading.h"
#include "ui/Briefing.h"
#include "ui/BitmapFont.h"
#include "ui/LabelText.h"
#include "ui/MainMenu.h"
#include "ui/TokenExpansion.h"
#include "rendering/ImageDraw.h"
#include "scenario/CampaignStart.h"

#include <stdint.h>

typedef struct CampaignMenuState {
    uint8_t *currentWindowId; /* 0x00E38DDA */
    uint8_t *redrawRequested; /* 0x00E38DCA */
    uint32_t *selectedPeriod; /* 0x007027AC */
    uint32_t *latestPeriod; /* 0x007027B0 */
    uint32_t *campaignMode; /* 0x006FDC98, CampaignMenuMode */
    uint32_t *mapList; /* 0x00704DB0 */
    uint32_t *returnsToFrontMenu; /* 0x00605A3C */
    uint8_t *selectionFlag; /* 0x006DE515 */
    uint32_t *mapMode; /* 0x00704DAC */
    uint32_t *campaignStarted; /* 0x005D2A2C */
    int8_t *missionId; /* 0x00E38EA8 */
    uint8_t *selectionKind; /* 0x007027B4 */
    uint32_t *scenarioMode; /* 0x00E38EBC */
    const int32_t *videoMemory; /* 0x00E38EDC: high-resolution intro above 0xE8 */
    const int32_t *screenWidth; /* 0x00E38DB0 */
    const int32_t *screenHeight; /* 0x00E38DAC */
    void *const *videoPlayer; /* 0x006FDC54 */
    /* Low and high resolution intro movie of each of the five periods
       (campaignPeriodMovies). */
    const char *const (*periodMovies)[2];
} CampaignMenuState;

typedef struct CampaignMenuRenderRecord {
    MenuRect rect;
    int16_t unknown08_19[6];
    int32_t periodId;
    int16_t unknown24_27[2];
} CampaignMenuRenderRecord;

typedef struct CampaignMenuDrawContext {
    CampaignMenuState *menuState;
    ImageDrawContext *imageDraw;
    TextSelection *textSelection;
    const char **currentText;
    const TokenExpansionEntry *tokenEntries;
    const TokenExpansionOperations *tokenOperations;
    const uint8_t *glyphMap;
    BitmapTextDrawState *textDrawState;
    RichTextState *wrappedWordMetrics;
    uint8_t *lineBuffer; /* 0x00E3439C */
    int32_t *maximumWidth; /* 0x00E2076C */
    const BitmapFont *titleFont;
    const BitmapFont *largeTitleFont;
    const BitmapFont *mutedFont;
    const BitmapFont *normalFont;
    const BitmapFont *selectedFont;
    int32_t *textCursorX; /* 0x00E20770 */
    uint32_t *textResetFlag; /* 0x00D3B504 */
    const MenuRenderer *menuRenderer;
    const LabelRenderer *labelRenderer;
    const CampaignMenuRenderRecord *rowGeometry; /* 0x0057BE78 */
    uint8_t *menuRedraw; /* 0x00E38DC9 */
    uint8_t *windowRedrawRequest; /* 0x00E38DCA */
    uint32_t *textFormatMode; /* 0x00784F0C */
    int32_t *screenOriginX; /* 0x00E38DA8 */
    int32_t *screenOriginY; /* 0x00E38DA4 */
    int32_t *screenWidth; /* 0x00E38DB0 */
    int32_t *screenHeight; /* 0x00E38DAC */
    int32_t *focusedRow; /* 0x007056C8 */
    int32_t *titleImageBase; /* 0x00F55C94 */
    int32_t *periodImageBase; /* 0x00F57314 */
    int32_t *titleFontId; /* 0x00F56FB4 */
    int32_t *largeTitleFontId; /* 0x00F56FBC */
    int32_t *mutedFontId; /* 0x00F56F94 */
    int32_t *normalFontId; /* 0x00F56F8C */
    int32_t *selectedFontId; /* 0x00F56FA4 */
    int32_t *layoutX; /* 0x00D3B56C */
    int32_t *layoutY; /* 0x00D3B568 */
    int32_t *layoutWidth; /* 0x00D3B574 */
    int32_t *layoutHeight; /* 0x00D3B570 */
} CampaignMenuDrawContext;

_Static_assert(sizeof(CampaignMenuRenderRecord) == 0x1c,
    "native campaign menu geometry stride");

/* The period intro movies the native 0x0041BB70 names inline. */
extern const char *const campaignPeriodMovies[5][2];

typedef struct CampaignMenuOperations {
    void *userData;
    void (*showIndividualMissions)(void *userData); /* 0x0041F870 */
    /* Video player method on the player object (thiscall). */
    int32_t (*playVideo)(void *player, const char *path, int32_t x,
        int32_t y); /* 0x00413580 */
    void (*startCampaign)(void *userData, uint32_t period); /* 0x00417DD0 */
    void (*beginBriefing)(void *userData); /* 0x004181E0 */
} CampaignMenuOperations;

typedef struct CampaignBriefingContext {
    const CampaignIndex *index;            /* 0x006FDD08 */
    const SettingsFile *settings;          /* 0x00E38E58 */
    uint32_t isCustomScenario;                  /* 0x00E38EBC */
    TimedWindowTransitionStartContext transition;
    BriefingState *briefing;
} CampaignBriefingContext;

/* Complete typed C translations of native 0x0041BA00, 0x0041BAD0 and
   0x0041BB30. */
int32_t CampaignMenuPeriodValid(int32_t period);
uint32_t CampaignMenuPeriodLockMask(uint32_t period);
int32_t CampaignMenuImageButtonCount(
    uint32_t campaignMode, uint32_t selectedPeriod,
    uint32_t latestPeriod);
/* State helper used by the reconstructed period-button callbacks. */
void CampaignMenuSelectPeriod(
    CampaignMenuState *state, uint32_t period);

/* Typed logical callbacks 0x0041C310 and 0x0041C350. */
int32_t CampaignMenuOpenIndividualMissions(
    CampaignMenuState *state,
    const CampaignMenuOperations *operations);
int32_t CampaignMenuOpenCampaigns(
    CampaignMenuState *state);

/* Complete typed translation of Pharaoh.exe 0x0041BE10. */
void CampaignMenuDraw(const CampaignMenuDrawContext *context);

/* Complete typed translation of Pharaoh.exe 0x0041C2D0. */
void CampaignMenuDrawBackground(ImageDrawContext *drawing,
    int32_t image, int32_t originX, int32_t originY,
    int32_t *loadingProgress, uint8_t *menuRedraw);

/* Typed logical callback 0x0041BB70 with explicit child operations. */
void CampaignMenuStartSelected(
    CampaignMenuState *state,
    const CampaignMenuOperations *operations);

/* Complete typed C translations of native 0x00418140 and 0x004181E0. */
int32_t CampaignBriefingMessageId(
    const CampaignIndex *index, const SettingsFile *settings,
    uint32_t campaignMode);
void CampaignBeginBriefing(
    const CampaignBriefingContext *context);
