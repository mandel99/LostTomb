#pragma once

#include "ui/WindowDrawOperations.h"
#include "scenario/PlayerRecord.h"

enum { AdvisorButtonCount = 14 };

typedef struct AdvisorFrameContext {
    const WindowGlobals *g;
    const WindowDrawOperations *o;
    int32_t *viewX;      /* 0x00D3B56C */
    int32_t *viewWidth;  /* 0x00D3B574 */
    int32_t *viewY;      /* 0x00D3B568 */
    int32_t *viewHeight; /* 0x00D3B570 */
    const int32_t *backgroundImage;   /* 0x00F55C0C */
    const int32_t *buttonBarImage;   /* 0x00F5691C */
    const int32_t *buttonHighlightImage; /* 0x00F56914 */
    ImageButtonRecord *buttons; /* 0x005F8320, 14 records */
    const uint8_t *advisorAvailable;  /* 0x006FDC88, indexed by button parameter */
    const int32_t *currentAdvisor;    /* 0x00605A44 */
    /* Per-advisor draw entry points for advisors 1..14. */
    void (*drawLabor)(void *userData);         /* 0x00521080 */
    void (*drawMilitary)(void *userData);      /* 0x00521B50 */
    void (*drawNavy)(void *userData);          /* 0x00522E10 */
    void (*drawRequest)(void *userData);       /* 0x00523EA0 */
    void (*drawRatings)(void *userData);       /* 0x004F6AF0 */
    void (*drawResources)(void *userData);     /* 0x00559E10 */
    void (*drawPopulation)(void *userData);    /* 0x00525CB0 */
    void (*drawHealth)(void *userData);        /* 0x00527BF0 */
    void (*drawEducation)(void *userData);     /* 0x00528360 */
    void (*drawEntertainment)(void *userData); /* 0x00528950 */
    void (*drawReligion)(void *userData);      /* 0x005298E0 */
    void (*drawFinance)(void *userData);       /* 0x0052A250 */
    void (*drawSummary)(void *userData);       /* 0x0052C570 */
    void (*drawMonuments)(void *userData);     /* 0x0052B520 */
    void *userData;
} AdvisorFrameContext;

/* Native 0x00520F40: centre the 1024x768 view, draw background and the
   advisor button bar with the current advisor highlight. */
void AdvisorFrameDraw(const AdvisorFrameContext *c);
/* Native 0x00520EA0: frame, then the current advisor's page. */
void AdvisorWindowDraw(const AdvisorFrameContext *c);

typedef struct LaborAdvisorContext {
    const WindowGlobals *g;
    const WindowDrawOperations *o;
    const CityRecord *players;            /* 0x00EA1870 */
    const uint32_t *currentPlayer;    /* 0x00EAAC28 */
    const int32_t *portraitImage;     /* 0x00F5681C */
    const int32_t *priorityImage;     /* 0x00F5670C */
    const int32_t *selectedCategory;  /* 0x00605988 */
    const uint8_t *keyboardFocus;     /* 0x00E38DDA */
    const int32_t *priorityLimit;     /* 0x00605984 */
    const char *spaceText;          /* 0x0057C048 " " */
    const char *percentCloseText;  /* 0x005F89D4 "%)" */
    const char *spaceCloseText;    /* 0x005F89D0 " )" */
    const char *debenText;          /* 0x005E03EC " Db" */
    int32_t (*wageBonus)(void *userData); /* 0x004C38F0 */
    void *userData;
} LaborAdvisorContext;

/* Native 0x00521080 (labor advisor page), 0x005215D0 (category rows),
   0x00521800 (priority popup) and 0x005219C0 (priority popup focus). */
void LaborAdvisorDraw(const LaborAdvisorContext *c);
void LaborAdvisorDrawCategories(const LaborAdvisorContext *c);
void LaborPriorityPopupDraw(const LaborAdvisorContext *c);
void LaborPriorityPopupDrawFocus(const LaborAdvisorContext *c);
