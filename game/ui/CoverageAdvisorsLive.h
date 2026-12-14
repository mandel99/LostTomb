#pragma once
#include "ui/UiTextLayout.h"
#include "scenario/PlayerRecord.h"
#include "ui/PanelFrame.h"
#include "ui/BuildingInfoDrawLive.h"
#include "rendering/ImageDraw.h"
#include "rendering/Primitives.h"
#include "population/CultureMetrics.h"
typedef struct CoverageAdvisorLive {
    const volatile int32_t *originX; /* 0x00E38DA8 */
    const volatile int32_t *originY; /* 0x00E38DA4 */
    const volatile int32_t *animation; /* 0x00F53F48 */
    volatile int32_t *left; /* 0x00F53F0C */
    volatile int32_t *top; /* 0x00F53F08 */
    volatile int32_t *width; /* 0x00F53F04 */
    volatile int32_t *height; /* 0x00F53F00 */
    const volatile int32_t *imageBase; /* 0x00F5681C */
    const volatile int32_t *titleFont; /* 0x00F56FB4 */
    const volatile int32_t *normalFont; /* 0x00F56F8C */
    const volatile int32_t *smallFont; /* 0x00F56F9C */
    volatile int32_t *textWidth; /* 0x00E20778 */
    const volatile int32_t *serviceCounts; /* 0x0070573C, at least 227 entries */
    const volatile int32_t *coverage; /* 0x0078D5F0, seven entries */
    const volatile uint32_t *currentPlayer; /* 0x00EAAC28 */
    const ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const char *suffix; /* 0x0057C048 */
    char *scratchText;
    GraphicsPrimitives *graphics;
    ImageDrawContext *images;
    const PanelFrameNativeContext *panel;
    const UiTextLayoutContext *text;
    const InfoLayoutDrawContext *layout;
    const BitmapTextCenteredNativeContext *number;
    const BitmapTextCatalogWrappedNativeContext *wrapped;
    const BitmapFont *(*fontById)(void *,int32_t);
    void *user;
    void (*updateEntertainment)(void *,int32_t); /* 0x004E9890 */
    /* Binding must publish the clean culture metrics into live player fields. */
    void (*calculateCulture)(void *); /* 0x004550E0 */
} CoverageAdvisorLive;
void AdvisorEducationCoverageLive(const CoverageAdvisorLive *c); /* 0x00528360 */
void AdvisorEntertainmentCoverageLive(const CoverageAdvisorLive *c); /* 0x00528950 */
