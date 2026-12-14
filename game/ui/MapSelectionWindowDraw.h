#pragma once

#include <stdint.h>

typedef struct MapSelectionDrawOperations {
    void *userData;
    void (*drawImage)(void *, int32_t image, int32_t x, int32_t y);                       /* 0x0053E590 */
    void (*innerPanel)(void *, int32_t x, int32_t y, int32_t widthBlocks, int32_t heightBlocks); /* 0x00536A30 */
    void (*drawList)(void *);                                                             /* 0x0041F220 */
    void (*drawScrollbar)(void *);                                                        /* 0x0041E1B0 */
    void (*selectText)(void *, int32_t group, int32_t entry);                             /* 0x004CC110 */
    void (*selectTextSecondary)(void *, int32_t group, int32_t entry);                   /* 0x004CC160 */
    void (*expandText)(void *, const char *text, char *out, int32_t size);                /* 0x00448370 */
    void (*drawCentered)(void *, const char *text, int32_t x, int32_t y, int32_t width, int32_t color, int32_t flags); /* 0x004CC720 */
    void (*drawCatalogCentered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t color, int32_t flags);                                      /* 0x004CCB30 */
    void (*drawCatalog)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t color, int32_t flags); /* 0x004CCBB0 */
    void (*drawYear)(void *, int32_t flag, int32_t year, int32_t x, int32_t y, int32_t color, int32_t flags); /* 0x004CCCB0 */
    void (*drawNumber)(void *, int32_t value, int32_t padding, const char *suffix, int32_t x, int32_t y,
        int32_t color, int32_t flags);                                                     /* 0x004CCE00 */
    void (*drawNumberBetween)(void *, int32_t value, const char *prefix, const char *suffix,
        int32_t x, int32_t y, int32_t width, int32_t color, int32_t flags);                /* 0x004CCF20 */
    void (*drawTextPair)(void *, const char *first, const char *second, int32_t x, int32_t y,
        int32_t width, int32_t color, int32_t flags);                                      /* 0x004CCD60 */
    void (*drawWrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t color, int32_t flags);                                                     /* 0x004CCFD0 */
    int32_t (*invasionCount)(void *);                                                     /* 0x0041E3B0 */
    int32_t (*rating)(void *);                                                             /* 0x0041E470 */
    int32_t (*entryKind)(void *, int32_t index);                                          /* 0x0041DFE0 */
} MapSelectionDrawOperations;

typedef struct MapSelectionDrawContext {
    const int32_t *screenWidth, *screenHeight;       /* 0x00E38DB0/0x00E38DAC */
    int32_t *viewX, *viewY, *viewWidth, *viewHeight; /* 0x00D3B56C/0x00D3B568/0x00D3B574/0x00D3B570 */
    const int32_t *originX, *originY;                /* 0x00E38DA8/0x00E38DA4 */
    uint8_t *redraw;                                   /* 0x00E38DCA */
    uint8_t *rightButtonReleased, *leftButtonReleased, *uiRedraw;           /* 0x00E38DF8/0x00E38E04/0x00E38DC9 */
    const uint32_t *editorActive;                     /* 0x00605A3C */
    const int32_t *mapList;                           /* 0x00704DB0 */
    const int32_t *mapInfo;                           /* 0x00704DAC, MapSelectionInfo */
    const int32_t *selectedFile;                      /* 0x00704DBC */
    const int32_t *editorBackground, *customBackground, *campaignBackground; /* 0x00F55C2C/0x00F55CB4/0x00F55CBC */
    const int16_t *scenarioImage;                     /* 0x00784B5E */
    const int32_t *scenarioImagesLow, *scenarioImagesHigh; /* 0x00F55C94/0x00F57314 */
    const char **currentText, **secondaryText;       /* 0x00E20768/0x00E20764 */
    int32_t *textWidth;                               /* 0x00E20778 */
    int32_t *tokenMode;                               /* 0x00784F0C */
    const char *mapName, *description;                /* 0x00E37078/0x00784914 */
    const int16_t *startYear;                         /* 0x007848D8 */
    const uint32_t *climate;                           /* 0x00784CB0 */
    const int32_t *mapSize;                           /* 0x00784904 */
    const int16_t *openPlay;                          /* 0x00784B60 */
    const uint8_t *goalCulture, *goalProsperity, *goalKingdom; /* 0x00784C3C/0x00784C3D/0x00784C3F */
    const int32_t *goalCultureValue, *goalProsperityValue, *goalKingdomValue; /* 0x00784C24/0x00784C28/0x00784C30 */
    const int32_t *goalPopulation, *goalPopulationValue; /* 0x00784C58/0x00784C5C */
    const int32_t *goalHouses, *goalHouseLevel;     /* 0x00784C34/0x00784C38 */
    const int32_t *deadlineGoalEnabled, *deadlineYears, *survivalGoalEnabled, *survivalYears; /* 0x00784C50/54/48/4C */
    const int16_t *requirements;                       /* 0x00784DE0, 3 */
    const char *numberSuffix;                         /* 0x0057C048 */
    const char *emptyText;                            /* 0x007027D4 */
    const int32_t *difficulty;                         /* 0x00E39080 */
    const int8_t *mission;                             /* 0x00E38EA8 */
    const uint8_t *missions;                           /* 0x007009DC, stride 0x4C */
    const int32_t *colorNormal, *colorHighlight, *colorButton, *colorTitle; /* 0x00F56F94/0x00F56F9C/0x00F56F8C/0x00F56FB4 */
} MapSelectionDrawContext;

/* Complete typed C translation of Pharaoh.exe 0x0041E5C0: the map / mission
   selection window: background, list, preview image, campaign title, the
   scenario facts (name, description, start year, climate, size, invasions,
   rating, goals, required buildings, difficulty) or the campaign mission
   briefing, and the button captions. */
void MapSelectionWindowDraw(const MapSelectionDrawContext *c,
    const MapSelectionDrawOperations *o);
