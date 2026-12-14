#pragma once
#include "rendering/Minimap.h"
#include "ui/CityChromeDraw.h"
#include "ui/ImageButtonInput.h"
#include "ui/CityMessageQueue.h"
#include "ui/TransportCursor.h"
#include "military/FormationCounts.h"
#include "military/FormationRecord.h"

/* Native0043EF10: all minimap scratch fields alias the draw owner's fields;
   mouse coordinates are actual E38E34/E38E30 slots. */
uint32_t MinimapMouseGrid(Minimap *,
    const int32_t *mouseX,const int32_t *mouseY,
    int32_t x,int32_t y,int32_t width,int32_t height);

typedef struct MinimapClickContext {
    Minimap *minimap; /* C state for 0043EF10 */
    CityViewContext *view;
    const int32_t *mouseX;         /* 0x00E38E34 */
    const int32_t *mouseY;         /* 0x00E38E30 */
    const int32_t *hovered;         /* 0x007056A0 */
    const int32_t *sidebarX;       /* 0x00F53F64 */
    const uint8_t *leftDown;       /* 0x00E38E03 */
    const uint8_t *rightWentDown; /* 0x00E38DF7 */
    const uint32_t *editorActive;  /* 0x00605A3C */
    int32_t *focusX;               /* 0x00D3B4E4, actual 00430CD0 output */
    int32_t *focusY;               /* 0x00D3B4E0 */
} MinimapClickContext;
uint32_t MinimapSidebarClick(const MinimapClickContext *);

typedef struct CityRotateInputContext {
    CityChromeDrawContext *chrome;
    ImageButtonInputState *input; /* actual shared cursor/parameter slots */
    const int16_t *trailingTrigger; /* actual adjacent storage used by00425990 */
    uint32_t *tooltip;               /* 0x007056B8 */
    uint32_t *selectedMode;         /* 0x00705698 */
    uint8_t *redraw;                 /* 0x00E38DC9 */
} CityRotateInputContext;
uint8_t CityRotateButtonInput(const CityRotateInputContext *);
void CityTopMenuHelp(const int32_t *hovered,
    const CityMessageQueueContext *messages,uint8_t *redraw);

typedef struct CitySelectionContext {
    uint8_t *currentWindow;              /* 0x00E38DDA */
    uint8_t *redraw;                      /* 0x00E38DCA */
    const int32_t *constructionTool;     /* 0x006059E8 */
    const int32_t *selectedGrid;         /* 0x00BCA2C4 */
    const int32_t *cursorX;              /* 0x00BCA2C8 */
    const int32_t *cursorY;              /* 0x00BCA2CC */
    const int32_t *gridStart;            /* 0x00BCA2D8 */
    const int32_t *directionDeltas;      /* 0x005F80FC, eight entries */
    const int16_t *walkerHeads;          /* 0x00B350DC */
    const WalkerRecord *walkers; /* 0x00BCD5F8 */
    /* Passed only to the legion lookup 0x004B5520. */
    const TransportCursorGrid *legionGrid; /* [scratch] */
    const FormationRecord *formations; /* 0x00BCB9C8, 50 x 144 */
    int32_t *selectedLegion;             /* 0x00BCB9C0 */
    int32_t *selectedWarship;            /* 0x00D05704 */
    int32_t *warshipActive;              /* 0x00D0570C */
    int32_t *selectedTransport;          /* 0x00D05700 */
    int32_t *transportActive;            /* 0x00D05708 */
} CitySelectionContext;

/* Complete0040B630/0040B6D0/0040B790. Borrow actual pools and shared fields.
   Native IDs/list/cell domains required; no invented bounds/cycle guards. */
uint32_t CitySelectLegion(const CitySelectionContext *);
uint32_t CitySelectWarshipLive(const CitySelectionContext *);
uint32_t CitySelectTransportLive(const CitySelectionContext *);
