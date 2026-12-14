#pragma once

#include "ui/BuildingInfoDrawLive.h"
#include "building/OccupancyQuery.h"
#include "commerce/ResourceSupply.h"
#include "rendering/CityRender.h"
#include "rendering/SpriteRawBlit.h"
#include "ui/BuildingInfoInitSupport.h"
#include "ui/WalkerPortrait.h"
#include "commerce/TraderRecords.h"
#include "map/BuildingAccessQueries.h"
#include "population/HouseEconomy.h"
#include "building/BuildingRecord.h"

typedef struct InfoPreviewContext {
    BuildingInfoLiveContext *ui;
    CityViewContext *view;
    CityRenderContext *render;
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const int32_t *panelPositionMode; /* 0x00F53F78 */
    int32_t *projectedX; /* 0x00D3B4E4, output */
    int32_t *projectedY; /* 0x00D3B4E0, output */
    const SpriteImageRecordContext *images; /* 0x010D69F8, stride 64 */
    const int32_t *imageCount; /* 0x0126517C */
    const int32_t *menuBarImages; /* 0x00F567E4 */
    const int32_t *captureX; /* 0x0070E3E4 */
    const int32_t *captureY; /* 0x0070E3E0 */
    int32_t *drawX; /* 0x00D3B5E0 */
    int32_t *drawY; /* 0x00D3B5DC */
    uint16_t *drawWidth; /* 0x00D3B5BE, WORD store */
    uint16_t *drawHeight; /* 0x00D3B5BC, WORD store */
    uint8_t *surfacePixels;
    const int32_t *surfacePitch; /* 0x00E38D94 */
    uint8_t *previewBase; /* pointer value stored in the native preview buffer global */
    const uint32_t *previewOffsets; /* 0x005F76E8, BYTE offsets */
} InfoPreviewContext;

/* Whole430E60,4FA330,4FA3C0. Render/view/viewport/clip/pass contexts share
 * the scene's real state. Each captured picture has48 rows of96 raw bytes. */
void InfoRenderSelectedScene(CityRenderContext *,
    int32_t x,int32_t y,int32_t gridOrigin,int32_t actor);
void InfoPrepareWalkerPreview(const InfoPreviewContext *,
    int32_t grid,int32_t actor);
void InfoPrepareWalkerPictures(const InfoPreviewContext *);

typedef struct InfoContentDrawContext {
    const StorageInfoDrawContext *drawing;
    OccupancyState *occupancy; /* actual 0x00BCA350 child state */
    const InfoPreviewContext *previews;
} InfoContentDrawContext;

void InfoDrawNoInfo(const InfoContentDrawContext *);
void InfoDrawHousePopulation(const InfoContentDrawContext *,int32_t y);
void InfoDrawHouseTaxes(const InfoContentDrawContext *,int32_t y);
void InfoDrawHouseCrime(const InfoContentDrawContext *,int32_t y);
void InfoDrawFarmWorkers(const InfoContentDrawContext *,int32_t y);
void InfoDrawMudWall(const InfoContentDrawContext *);
void InfoDrawBrickWall(const InfoContentDrawContext *);
void InfoDrawStrongWall(const InfoContentDrawContext *);
void InfoDrawStatue(const InfoContentDrawContext *);
void InfoDrawTriumphalArch(const InfoContentDrawContext *);
void InfoDrawBurningRuin(const InfoContentDrawContext *);

typedef struct InfoWorstDesirabilityContext {
    BuildingInfoLiveContext *ui;
    const BuildingModelRecord *models; /* 0x00705EA4 */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    const int32_t *mapWidth; /* 0x00BCA2D0 */
    const int32_t *mapHeight; /* 0x00BCA2D4 */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    int32_t *worstDesirabilityBuilding; /* 0x00EADCD4, alias window.worstDesirabilityBuilding */
    int32_t *worstDesirabilityScore; /* 0x00EADCD8, alias window.worstDesirabilityScore */
    int32_t *distanceX; /* 0x00D3B4FC */
    int32_t *distanceY; /* 0x00D3B4F8 */
} InfoWorstDesirabilityContext;
void InfoHouseFindWorstDesirability(const InfoWorstDesirabilityContext *);

typedef struct InfoEmpireCulture {
    int32_t reserved,luxuryName;
} InfoEmpireCulture;
typedef struct InfoHouseTradeContext {
    const EmpireSupplyContext *supply;
    const InfoEmpireCulture *cultures; /* 0x005D2A38, stride 8 */
    const int32_t *luxuryIndustryCount; /* 0x0078D728 */
    const int16_t *luxuryImportStatus; /* EA40BC + selected player*49D8 */
} InfoHouseTradeContext;
/* Whole50E3C0. Caller-owned16DWORD counters are read/updated, not cleared.
 * Original culture names must map into these16 slots after subtracting38. */
int32_t InfoHouseTradeGoods(const InfoHouseTradeContext *,
    int32_t counts[16],int32_t imports);

typedef struct InfoWalkerContentContext {
    const InfoContentDrawContext *content;
    const InfoWalkerPortraitCodeContext *portraitCodes;
    const ClimatePreyRecord *portraitScripts; /* 0x005E4C20, 48-byte script rows */
    const WalkerPortraitImages *portraitImages;
    const BitmapFont *fontName;
    const int32_t *fontNameId; /* 0x00F56FBC */
    const EmpireSupplyContext *supply;
    const TraderRecord *traders; /* 0x0077AF00, stride 88 */
    const uint8_t *classicalNames; /* 0x00E39088 */
    ImageButtonDrawState *imageButtons;
} InfoWalkerContentContext;

/* Whole4FAB20. All saved fields are read from the actual388-byte walker,
 * 264-byte building,144-byte formation,106-byte city and88-byte trader pools.
 * UI width shares the real text cursor; button drawing uses real sprite data. */
void InfoDrawWalker(const InfoWalkerContentContext *,int32_t walker);
void InfoDrawWalkerList(const InfoWalkerContentContext *);

typedef struct InfoTerrainContentContext {
    const InfoWalkerContentContext *walkers;
    const InfoWalkerSelectionVoiceContext *selectionVoice;
} InfoTerrainContentContext;
void InfoDrawTerrain(const InfoTerrainContentContext *);

typedef struct InfoHouseContentContext {
    const InfoWalkerContentContext *walkers;
    const BuildingRecord *houses; /* 0x007999D8, alias of the building pool */
    const HouseModel *models; /* 0x0070CDCC */
    const RoadAccessMap *roads;
    const InfoHouseTradeContext *trade;
    const uint8_t *listOr,*comma,*closeParenthesis; /* 0x005F7E74/5E0400/5F7E78 */
} InfoHouseContentContext;
void InfoDrawVacantLot(const InfoHouseContentContext *);
void InfoDrawHouse(const InfoHouseContentContext *);
