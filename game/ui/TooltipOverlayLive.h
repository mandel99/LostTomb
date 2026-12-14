#pragma once
#include "building/TypeQueries.h"
#include "commerce/ResourceSupply.h"
#include "runtime/TextLoading.h"
#include <stdint.h>
#include "scenario/PlayerRecord.h"
/* All pointers refer to shared live state. Native-valid grid, overlay, building,
   model and player indices and sufficient composed-text storage are required. */
typedef struct TooltipOverlayRule {uint8_t houseMode,needsBuilding,needsFertility;} TooltipOverlayRule;
_Static_assert(sizeof(TooltipOverlayRule)==3,"overlay rule stride");
typedef struct TooltipOverlayLive {
    const int32_t *mode,*suppressFlood,*selectedTile,*overlay; /* 0x00E38EAC,0x00605A3C,0x00BCA2C4,0x00E94E0C */
    const uint8_t *rightDown,*window; /* 0x00E38DF4,0x00E38DDA */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const TooltipOverlayRule *rules; /* 0x005E0350, writable native table */
    const uint8_t *fertility; /* 0x00A5D4CC */
    const int8_t *desirability; /* 0x00AC2D4C */
    const HouseModel *houseModels; /* 0x0070CDCC */
    const EmpireSupplyContext *supply;
    const EmpireCityRecord *cities;
    const EmpireTradeAmounts *limits;
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    TextSelection *selection; /* 0x00E20764, current 0x00E20768 */
    char *integerText; /* 0x00E34238, 256 bytes */
    char *composed; /* 0x00D3A4C0 */
    const int32_t *anchorX,*anchorY,*anchorAux; /* 0x00D3B13C,0x00D3B138,0x00D3B130 */
    int32_t *panelX,*panelY,*panelAux,*panelReset,*panelTile,*panelWindow,*textId,*panelKind; /* 0x00D3A6B8/B4/BC/E0/DC/C4/E4/C0 */
    uint8_t *redraw; /* 0x00E38DCA */
    void *userData;
    void (*goods)(void *,int32_t building,int32_t resource,int32_t index,int32_t *len); /* 4CA3D0 */
    void (*disease)(void *,int32_t building); /* 4CA6D0 */
    void (*malaria)(void *,int32_t building); /* 4CA600 */
    uint8_t (*problems)(void *,int32_t building); /* 4CA770 */
} TooltipOverlayLive;
/* Native 0x005E0350: one rule per overlay 0..51. */
extern const TooltipOverlayRule tooltipOverlayRules[52];
int32_t TooltipHandleOverlayLive(const TooltipOverlayLive *c); /* 004C9750 */
