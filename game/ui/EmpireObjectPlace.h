#pragma once

#include <stdint.h>

#include "assets/SpriteLibraries.h"
#include "commerce/EmpireQueries.h"

typedef struct EmpireObjectPlaceOperations {
    void *userData;
    void (*showWarning)(void *, int32_t text, int32_t flags);   /* 0x004264D0 (0x22, empty 0x0051F780, 1) */
    void (*rebuildRoutes)(void *);                              /* 0x004426C0 */
    void (*refreshCities)(void *);                              /* 0x00444720 */
} EmpireObjectPlaceOperations;

typedef struct EmpireObjectPlaceContext {
    const uint8_t *mouseLeft, *mouseRight, *mouseMiddle; /* 0x00E38E00/0x00E38E04/0x00E38E03 */
    const int32_t *mouseX, *mouseY;          /* 0x00E38E34/0x00E38E30 */
    const int32_t *insetX, *insetTop, *insetBottom; /* 0x005D2A18/0x005D2A1C/0x005D2A20 */
    const int32_t *windowWidth, *windowHeight; /* 0x00E38D9C/0x00E38D98 */
    EmpireObjectRecord *objects;                          /* 0x0077F748 */
    const EmpireCityRecord *cities;           /* 0x0077DE00, cities 1..60 */
    const int32_t *placingKind;               /* 0x00775920 */
    const int32_t *placingImage;              /* 0x00775924 */
    int32_t *warningKind;                     /* 0x00775928 */
    const int32_t *ornamentBase, *ornamentMax; /* 0x00F56A0C/0x00F56A14 */
    int32_t *selectedObject;                  /* 0x0077591C */
    const int32_t *imageCount;                /* 0x0126517C */
    const SpriteImageRecordContext *imageRecords; /* 0x010D69F8 */
    const int32_t *editingSecondary;          /* 0x00784CB4 */
    const int32_t *scrollX, *scrollY;        /* 0x00775910/0x0077590C */
    int32_t *dragState;                       /* 0x005D2A2C */
    uint8_t *redraw;                           /* 0x00E38DCA */
} EmpireObjectPlaceContext;

/* Complete typed C translation of Pharaoh.exe 0x00407620: places or moves
   the empire editor object `index` at the cursor inside the map view. A
   new city (kind 1) is refused with warning 4 when all 60 routes are used;
   ornaments (kind 0) store their clamped variant. Text labels (kind 2) are
   90x20. With `editingSecondary` the second position (+0x14/+0x16) moves
   and the first only unless `keepPrimary`. */
void EmpireObjectPlace(const EmpireObjectPlaceContext *c,
    const EmpireObjectPlaceOperations *o, int32_t index, int32_t keepPrimary);

/* The empire editor's tool, image and object buttons. Objects are the
   200 records of 0x0077F748 (kind 0 ornament, 1 city). */
typedef struct EmpireEditorButtons {
    int32_t *buttonParameter;          /* 0x00D3B198 */
    const int32_t *objectCount;        /* 0x00775918 */
    int32_t *selectedObject;           /* 0x0077591C */
    int32_t *selectedImage;            /* 0x00775924 */
    int32_t *tool;                      /* 0x00775928 */
    int32_t *newObject;                /* 0x005D2A30 */
    EmpireObjectRecord *objects;                   /* 0x0077F748 */
    EmpireRoute *routes;                /* 0x00776FB0 */
    EmpireTradeAmounts *tradeAmountDefaults; /* 0x0077646C, 20 rows before the routes */
    const int32_t *imageBase;          /* 0x00F56A0C */
    const int32_t *imageLimit;         /* 0x00F56A14 */
    const uint8_t *currentWindow;      /* 0x00E38DDA */
    uint8_t *redrawRequested;          /* 0x00E38DCA */
    const void *noOperation;           /* the empty popup callback, native 0051F780 */
    void *userData;
    uint8_t (*foodKindsValid)(void *);                                  /* 0x00409820 */
    void (*openPopup)(void *, int32_t key, const void *callback, int32_t mode); /* 0x004264D0 */
    void (*cityReturn)(void *);                                          /* 0x0040B590 */
    int32_t (*freeSlot)(void *);                                         /* 0x00407340 */
    void (*removeObject)(void *, int32_t index);                         /* 0x00442540 */
    void (*updateHitIndex)(void *);                                     /* 0x00442500 */
    void (*initCities)(void *);                                          /* 0x00444720 */
    uint16_t (*cityImage)(void *, int32_t index);                        /* 0x004425C0 */
    void (*loadEmpire)(void *, int32_t slot);                            /* 0x00444270 */
} EmpireEditorButtons;

void EmpireEditorTool(const EmpireEditorButtons *b); /* 0x00407370 */
void EmpireEditorLoad(const EmpireEditorButtons *b); /* 0x004074C0 */
void EmpireEditorStepImage(const EmpireEditorButtons *b); /* 0x004074E0 */
void EmpireEditorStepObject(const EmpireEditorButtons *b); /* 0x004075A0 */
