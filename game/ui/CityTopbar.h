#pragma once
#include "scenario/ScenarioInitCustom.h"
#include "ui/SidebarBackground.h"
#include "ui/GenericButtonFocus.h"

typedef struct CityTopbar {
    const uint8_t *windowId;                    /* 0x00E38DDA */
    const int32_t *editorActive;                /* 0x00605A3C */
    const int32_t *screenWidth;                 /* 0x00E38DB0 */
    const int32_t *currentPlayer;               /* 0x00EAAC28 */
    const int32_t *month;                        /* 0x0078D7C0 */
    const int32_t *year;                         /* 0x0078D7BC */
    const ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *bodyFont;                    /* 0x00F56F8C */
    const int32_t *negativeFont;                /* 0x00F56FA4 */
    const int32_t *headingFont;                 /* 0x00F56F9C */
    const int32_t *originX;                     /* 0x00E38DA8 */
    const int32_t *originY;                     /* 0x00E38DA4 */
    const char *scenarioName;                   /* 0x00E37078 */
    const char *spaceText;                      /* 0x0057C048 " " */
    int32_t *previousPopulation;                /* 0x00F53DAC */
    int32_t *previousTreasury;                  /* 0x00F53DA8 */
    const int32_t *previousMonth;               /* 0x00F53DA4 */
    int32_t *redrawMode;                        /* 0x00F53F74 */
    int32_t *treasuryX;                         /* 0x00F53DC4 */
    int32_t *populationX;                       /* 0x00F53DC0 */
    int32_t *dateX;                             /* 0x00F53DBC */
    int32_t *textAdvance;                       /* 0x00E20778 */
    int16_t *menuButtonX;                      /* 0x005C79C8 */
    MenuBarFocusRecord *gameMenu;        /* 0x005C91F0 */
    MenuBarFocusRecord *editorMenu;      /* 0x005C9230 */
    void *userData;
    void (*drawText)(void *,const char *,int32_t x,int32_t y,int32_t font,int32_t color); /* 0x004CC770 */
    void (*drawBackground)(void *,int32_t x,int32_t width); /* 0x00536670 */
    void (*drawButtons)(void *,MenuBarFocusRecord *buttons,int32_t count); /* 0x00425330 */
    void (*drawLanguage)(void *,int32_t group,int32_t entry,int32_t x,int32_t y,
        int32_t font,int32_t color,int32_t originX,int32_t originY); /* 0x004D62F0 */
    void (*drawNumber)(void *,int32_t value,int32_t prefix,const char *suffix,int32_t x,int32_t y,
        int32_t font,int32_t color,int32_t originX,int32_t originY); /* 0x004D6860 */
    void (*drawYear)(void *,int32_t mode,int32_t year,int32_t x,int32_t y,int32_t font,int32_t color); /* 0x004CCCB0 */
    void (*drawMenuButton)(void *); /* 0x00425900 */
} CityTopbar;

void CityDrawTopbar(CityTopbar *,int32_t force);
void SidebarBindTopbar(SidebarBackgroundOperations *,CityTopbar *);
