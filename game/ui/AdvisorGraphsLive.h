#pragma once
#include "ui/BuildingInfoDrawLive.h"
#include "rendering/Primitives.h"
#include "ui/UnitPanelLive.h"
#include <stdint.h>
#include "scenario/PlayerRecord.h"
typedef struct AdvisorGraphsLive {
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *player; /* 0x00EAAC28 */
    int32_t *scale; /* 0x00F53DCC */
    int32_t *shift; /* 0x00F53DC8 */
    int32_t *clipBottom; /* 0x00D3B550 */
    const int32_t *screenHeight; /* 0x00E38DAC */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *imageBase; /* 0x00F56904 */
    const int32_t *fontId; /* 0x00F56F84 */
    GraphicsPrimitives *graphics;
    ImageDrawContext *drawing;
    const BitmapTextCenteredNativeContext *number;
    char *scratch;
    const char *suffix; /* 0x0057C048 */
    const UiTextLayoutContext *text;
    const BitmapFont *font;
} AdvisorGraphsLive;
void AdvisorDrawPopulationAgeGraph(AdvisorGraphsLive *c,int32_t large,int32_t x,int32_t y); /*00527710*/
void AdvisorDrawPopulationAgeGroupGraph(AdvisorGraphsLive *c,int32_t large,int32_t x,int32_t y); /*005278E0*/
typedef struct AdvisorPanelLive {
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *player; /* 0x00EAAC28 */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    int32_t *x; /* 0x00F53F0C */
    int32_t *y; /* 0x00F53F08 */
    int32_t *width; /* 0x00F53F04 */
    int32_t *height; /* 0x00F53F00 */
    const int32_t *animation; /* 0x00F53F48 */
    const int32_t *titleImage; /* 0x00F5681C */
    const int32_t *religionImage; /* 0x00F55C5C */
    const int32_t *fontTitleId; /* 0x00F56FB4 */
    const int32_t *fontSmallId; /* 0x00F56F8C */
    const int32_t *fontBodyId; /* 0x00F56F9C */
    const BitmapFont *fontTitle,*fontSmall,*fontBody;
    int32_t *textWidth; /* 0x00E20778 */
    const int16_t *godAvailable; /* 0x007848E2 */
    const int32_t *provisionAmounts; /* 0x00784DE8 */
    GraphicsPrimitives *graphics;
    ImageDrawContext *drawing;
    const PanelFrameNativeContext *panel;
    const InfoLayoutDrawContext *layout;
    const UiTextLayoutContext *text;
    const UnitPanelLiveContext *unitPanel;
    void *userData;
    void (*drawReligionDetails)(void *); /* 0x00529530 */
} AdvisorPanelLive;
void AdvisorDrawProvisionPanel(AdvisorPanelLive *c); /*0052B520*/
void AdvisorDrawReligionPanel(AdvisorPanelLive *c); /*00529320*/
