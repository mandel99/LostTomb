#pragma once
#include "ui/WindowDrawOperations.h"
#include "scenario/PlayerRecord.h"
/* The player records read by the native 0052A250 routine. */
typedef struct FinancePlayerRecord {
    ScenarioPlayerRuntime player;
} FinancePlayerRecord;
typedef struct FinanceAdvisorLive {
    WindowGlobals g;
    const WindowDrawOperations *draw;
    const FinancePlayerRecord *players;
    const int32_t *currentPlayer;   /* 0x00EAAC28 */
    const int32_t *taxRate;         /* 0x00784DDC */
    const int32_t *advisorImageBase; /* 0x00F5681C */
    const char *percentText;        /* 0x005E03FC "%" */
    const char *debenShortText;    /* 0x005F89D8 "db" */
    const char *spaceText;          /* 0x0057C048 " " */
    void *userData;
    int32_t (*buildingGroupIndex)(void *, int32_t); /* 004C5120 */
    void (*amount)(void *, int32_t group, int32_t entry, int32_t value,
                   int32_t x, int32_t y, int32_t font, uint16_t color); /* 004CCC30 */
    void (*separator)(void *, int32_t x, int32_t y, int32_t width); /* 00536BA0 */
} FinanceAdvisorLive;
void FinanceAdvisorDrawLive(FinanceAdvisorLive *c);
