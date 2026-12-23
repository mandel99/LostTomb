#pragma once

#include "monuments/Stages.h"

#include <stdint.h>
#include "building/BuildingRecord.h"
#include "map/TileAdjacency.h"

typedef void (*RemoveBuildingTileFunction)(
    void *userData, int32_t buildingId, int32_t x, int32_t y);
typedef void (*SetTerrainFunction)(
    void *userData, int32_t x, int32_t y, uint32_t terrain);

/* The native monument tile owners read the building record and the map
   grids directly (228-tile rows from the grid start 0x00BCA2D8). The royal
   tomb part tables live at object +0x1E5C (small), +0x1CBC (medium),
   +0x4EE0 (large) and +0x5C88 (grand), the last (shaft) part at object +0x50: small 0x006F9320, medium 0x006F5648, large 0x006DE9E0,
   grand 0x006E9188. */
typedef struct MonumentTileContext {
    const BuildingRecord *buildings; /* 0x007999D8 */
    const int32_t *mapGridStart; /* 0x00BCA2D8 */
    int32_t *tileRows; /* 0x00BC9738 */
    int32_t *tileColumns; /* 0x00BC973C */
    int16_t *buildingIds; /* 0x00B4E6FC */
    uint32_t *terrain; /* 0x00AF598C */
    uint8_t *bitfields; /* 0x00B285CC */
    uint8_t *canals; /* 0x00AE8E7C */
    uint8_t *buildingDamage; /* 0x00ADC36C */
    uint8_t *edge; /* 0x00B67D1C */
    int16_t *sprite; /* 0x00A9CC1C */
    const RoyalTombPartDesc *smallTombDescs; /* 0x006FB17C */
    const RoyalTombPartDesc *mediumTombDescs; /* 0x006F7304 */
    const RoyalTombPartDesc *largeTombDescs; /* 0x006E38C0 */
    const RoyalTombPartDesc *grandTombDescs; /* 0x006EEE10 */
    int32_t smallLastPart; /* 0x006F9370 */
    int32_t mediumLastPart; /* 0x006F5698 */
    int32_t largeLastPart; /* 0x006DEA30 */
    int32_t grandLastPart; /* 0x006E91D8 */
    RemoveBuildingTileFunction removeTile; /* 0x0047C480 */
    SetTerrainFunction setTerrain; /* 0x00477A40 */
    void *userData;
} MonumentTileContext;

void PyramidStampFootprint(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingId, int32_t mapWidth, int32_t mapHeight,
    int32_t gridStart, const MapTileAreaOffset (*footprints)[6],
    uint32_t *terrain, int16_t *buildingIds,
    int32_t *mapRingSearchTile);

void AbuSimbelRemoveTiles(MonumentTileContext *context,
    const MonumentPartDesc *parts, int32_t buildingId);
void LibraryRemoveTiles(MonumentTileContext *context,
    const MonumentPartDesc *parts, int32_t buildingId);
void CaesareumRemoveTiles(MonumentTileContext *context,
    const MonumentPartDesc *parts, int32_t buildingId);
void LighthouseRemoveTiles(MonumentTileContext *context,
    const MonumentPartDesc *parts, int32_t buildingId);
void RoyalTombClearTiles(MonumentTileContext *context,
    int32_t buildingId, const RoyalTombPartDesc *descs,
    int32_t lastPart);
void SmallRoyalTombClearTiles(
    MonumentTileContext *context, int32_t buildingId);
void MediumRoyalTombClearTiles(
    MonumentTileContext *context, int32_t buildingId);
void LargeRoyalTombClearTiles(
    MonumentTileContext *context, int32_t buildingId);
void GrandRoyalTombClearTiles(
    MonumentTileContext *context, int32_t buildingId);
