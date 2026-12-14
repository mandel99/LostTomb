#pragma once

#include <stdint.h>

typedef struct ScenarioSettingsOperations {
    void *userData;
    void (*panel)(void *, int32_t x, int32_t y, int32_t w, int32_t h);         /* 0x00536820 */
    void (*innerPanel)(void *, int32_t x, int32_t y, int32_t w, int32_t h);   /* 0x00536A30 */
    void (*cursorReset)(void *);                                             /* 0x004CC540 */
    void (*rawCentered)(void *, const char *text, int32_t x, int32_t y, int32_t width,
        int32_t fontId, uint16_t color);                                     /* 0x004CC720 */
    void (*cursor)(void *, int32_t x, int32_t y, int32_t color);              /* 0x00537140 */
    void (*border)(void *, int32_t style, int32_t x, int32_t y, int32_t w, int32_t h,
        uint32_t focused);                                                    /* 0x00536C30 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t fontId, uint16_t color);                                     /* 0x004CCB30 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t fontId,
        uint16_t color);                                                      /* 0x004CCBB0 */
    void (*image)(void *, int32_t image, int32_t x, int32_t y);               /* 0x0053E590 */
} ScenarioSettingsOperations;

typedef struct ScenarioSettingsState {
    const int32_t *originX, *originY;      /* 0x00E38DA8/0x00E38DA4 */
    const char *scenarioName;               /* 0x00784914 */
    const int32_t *textCursorX;            /* 0x00E20770 */
    const int32_t *focus;                    /* 0x007056C8 */
    const uint32_t *climate;                 /* 0x00784CB0, low BYTE */
    const uint8_t *openPlay;                /* 0x00784CBD */
    const int16_t *startYearEntry;         /* 0x007848FC */
    const int16_t *briefImage;              /* 0x00784B5E */
    const int32_t *briefImages, *laterBriefImages; /* 0x00F55C94/0x00F57314 */
    const int32_t *fontNormal, *fontInput; /* 0x00F56F8C/0x00F56F9C */
} ScenarioSettingsState;

/* Complete typed C translation of Pharaoh.exe 0x004138D0: the scenario
   editor settings window. */
void ScenarioSettingsDraw(const ScenarioSettingsState *s,
    const ScenarioSettingsOperations *o);
