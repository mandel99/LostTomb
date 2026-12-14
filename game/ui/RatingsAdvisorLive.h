#pragma once
#include "ui/WindowDrawOperations.h"
#include "ui/TabStripDraw.h"
#include "assets/SpriteLibraries.h"
#include "scenario/PlayerRecord.h"

/* The extra adapters bind the indicated clean owners with the host's layout,
 * font and scratch-text contexts. */
typedef struct RatingsAdvisorLive {
    const WindowGlobals *g;
    const WindowDrawOperations *o;
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *portraitImage; /* 0x00F5681C */
    const int32_t *backgroundImage; /* 0x00F55BC4 */
    const int32_t *goals; /* 0x00784C24, 4 rating targets */
    const uint8_t *goalEnabled; /* 0x00784C3C, 4 flags */
    const int32_t *populationEnabled; /* 0x00784C58 */
    const int32_t *populationGoal; /* 0x00784C5C */
    const int16_t *scenarioMode; /* 0x00784B60 */
    /* Housing goal: houses wanted, their level, and the house count for that
       level that 0x004F6AD0 stores when the advisors open. */
    const int32_t *houseGoal; /* 0x00784C34 */
    const int32_t *houseLevel; /* 0x00784C38 */
    const int32_t *houseCount; /* 0x00EADB28 */
    const char *suffixGeneral; /* 0x0057C048 */
    const char *suffixCentered; /* 0x005F76C0 */
    const char *suffixGoal; /* 0x007027D4 */
    const SpriteGroupRecord *spriteGroups; /* 0x004381A0 owner input */
    const TabStripContext *tabs;
    const SpriteColumnContext *columns;
    const int32_t *storedAmounts; /* 0x00784E7C */
    const int32_t *requiredAmounts; /* 0x00784DEC */
    void (*numberCentered)(void *, int32_t value, char prefix, const char *suffix,
        int32_t x, int32_t y, int32_t width, int32_t font, uint16_t color); /* 0x004CCE90 */
    void (*multiline)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font, uint16_t color, int32_t ox, int32_t oy); /* 0x004D6160 */
    void *user; /* first argument of numberCentered and multiline */
} RatingsAdvisorLive;
void RatingsAdvisorDrawLive(const RatingsAdvisorLive *c); /* 004F6AF0 */
