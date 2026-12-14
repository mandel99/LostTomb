#pragma once
#include <stdint.h>
#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"

typedef struct TooltipHoverLive {
    uint8_t *redraw; /* 0x00E38DCA */
    uint8_t *window; /* 0x00E38DDA */
    int32_t *mode; /* 0x00E38EAC */
    int32_t *clockMs; /* 0x00E92E0C */
    int32_t *lastMs; /* 0x00D3A6C8 */
    int32_t *textId; /* 0x00D3A6E4 */
    int32_t *panelKind; /* 0x00D3A6C0 */
    int32_t *panelWindow; /* 0x00D3A6C4 */
    int32_t *panelX; /* 0x00D3A6B8 */
    int32_t *panelY; /* 0x00D3A6B4 */
    int32_t *panelAux; /* 0x00D3A6BC */
    int32_t *panelReset; /* 0x00D3A6E0 */
    const int32_t *anchorX; /* 0x00D3B13C */
    const int32_t *anchorY; /* 0x00D3B138 */
    const int32_t *anchorAux; /* 0x00D3B130 */
    const int32_t *focus; /* 0x007056C8 */
    const int32_t *imageFocus; /* 0x007056B8 */
    const int32_t *arrowFocus; /* 0x007056B0 */
    const int32_t *submenuFocus; /* 0x00705698 */
    const int32_t *focusA0; /* 0x007056A0 */
    const int32_t *focusA8; /* 0x007056A8 */
    const int32_t *focus9c; /* 0x0070569C */
    const int32_t *floodSuppressed; /* 0x00605A3C */
    const int32_t *floodFocusAvailable; /* 0x00605A38 */
    const int32_t *cityPanelMode; /* 0x00F53F78 */
    const int32_t *suppressImage45; /* 0x00E38EBC */
    const int32_t *hoverTile; /* 0x00BCA2C4 */
    const int32_t *overlay; /* 0x00E94E0C */
    const int16_t *walkerGrid; /* 0x00B350DC */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const uint32_t *terrainGrid; /* 0x00AF598C */
    const WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *advisor; /* 0x00605A44 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const uint8_t *playerRecords; /* 0x00EA1870; stride 0x49D8 */
    const uint16_t *festivalCounts; /* 0x007848E2, five words */
    const int32_t *buildingInfoKind; /* 0x00EADD50 */
    const int32_t *buildingInfoId; /* 0x00EADD6C */
    const int32_t *buildingButtonText; /* 0x005E0274, indexed 40..54 */
    const int32_t *messageFirst; /* 0x00E95120 */
    int32_t *messageSelected; /* 0x00E951E8 */
    const int32_t *messageCount; /* 0x00E951EC */
    const int32_t *menuRecordId; /* 0x00D3B124 */
    const uint8_t *menuRecords; /* 0x00E209B8, stride 80, compared word */
    /* Integration adapters call the existing typed owners with live contexts. */
    int32_t (*empireResource)(void *, uint8_t *); /* 0x004C9340 */
    int32_t (*editorResource)(void *, uint8_t *); /* 0x004C95D0 */
    int32_t (*briefingResource)(void *); /* 0x004C92A0 */
    void *user;
} TooltipHoverLive;
/* Native 0x005E0274: tooltip text of the building info image buttons, read
   for the focus 40..54; the entries below 40 are zero. */
extern const int32_t tooltipBuildingButtonText[55];
int32_t TooltipHandleHoverLive(TooltipHoverLive *c); /* 0x004C8750 */
