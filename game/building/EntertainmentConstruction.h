#pragma once

#include "building/Allocation.h"
#include "building/ConstructionUndo.h"
#include "building/VenueGeometry.h"
#include "map/VenueTiles.h"

typedef enum EntertainmentKind {
    EntertainmentBandstand = 30,
    EntertainmentBooth = 31,
    EntertainmentPavilion = 33,
    EntertainmentFestivalSquare = 209
} EntertainmentKind;

/* The actual 0x49D8 player bank, shared with allocation->players. */
typedef struct EntertainmentPlayer {
    uint8_t reserved0000[0x47a0];
    uint32_t festivalSquareX, festivalSquareY;
    uint8_t reserved47a8[0x4814 - 0x47a8];
    uint16_t festivalSquarePlaced;
    uint8_t reserved4816[0x49d8 - 0x4816];
} EntertainmentPlayer;

_Static_assert(sizeof(EntertainmentPlayer) == 0x49d8 &&
    offsetof(EntertainmentPlayer, festivalSquareX) == 0x47a0 &&
    offsetof(EntertainmentPlayer, festivalSquarePlaced) == 0x4814,
    "native entertainment player fields");

/* Native read-only rank data at 0x005D2960 and 0x005D2984. Context pointers
 * remain explicit so actual live tables and permitted aliases are retained. */
extern const int32_t entertainmentBandstandRanks[9];
extern const int32_t entertainmentPavilionRanks[16];
extern const uint8_t entertainmentPattern2[4];
extern const uint8_t entertainmentPattern3[9];
extern const uint8_t entertainmentPattern4[16];
extern const uint8_t entertainmentPattern5[25];

typedef struct EntertainmentConstructionContext {
    BuildingAllocationContext *allocation;
    VenueTileContext *venueTiles;
    const ConstructionUndoContext *backup;
    EntertainmentPlayer *players;
    const uint32_t *selectionX;  /* 0x00BCA304 */
    const uint32_t *selectionY;  /* 0x00BCA308 */
    uint32_t *occupancy; /* 0x00775614, 25 DWORDs, column-major */
    const int32_t *bandstandRanks; /* 0x005D2960, nine live DWORDs */
    const int32_t *pavilionRanks; /* 0x005D2984, sixteen live DWORDs */
    const uint8_t *patternsBySize[4]; /* 0x005D2924, 0x005D2928, 0x005D2934, 0x005D2944: BYTE masks for sizes 2..5 */
    uint32_t *placedCount; /* 0x00BC971C, whole DWORD */
} EntertainmentConstructionContext;

/* All surfaces, building/player records and undo backups alias the same real
 * scene. surface->canalWater is the mutable native AE8E7C byte grid.
 * backup->savedBytes[0..2] correspond to AE8E7C/B285CC/B67D1C in that order;
 * savedTerrain/savedImages are the previous map backup, not a new snapshot.
 * Actual image groups, geometry, allocator, undo and refresh providers required.
 * Bandstand/Pavilion retain the native even view-orientation domain0..6;
 * invalid image rules leave native private locals undefined and are excluded. */

/* Native 0x0043F410, complete logical DWORD 0/1. */
uint32_t EntertainmentSiteValid(
    const EntertainmentConstructionContext *context,
    EntertainmentKind kind);

/* Native 0x00441130 algorithm for actual constructor inputs. primary is one
 * of BANDSTAND, BOOTH or PAVILION, as in its actual constructor callsites;
 * secondary must also be BANDSTAND, BOOTH or PAVILION.
 * Returns UINT32_MAX for failure, otherwise the 0/1 rotation. The native
 * unknown-secondary failure reads private stack garbage and is outside this
 * typed interface. It is not converted into an invented input or result.
 * Output coordinate pointers may alias the real occupancy/rank storage. */
uint32_t EntertainmentSelectSlot(
    const EntertainmentConstructionContext *context,
    int32_t x, int32_t y, int32_t *outX, int32_t *outY,
    EntertainmentKind primary, EntertainmentKind secondary);

/* Native 0x00440700/850/B10/ED0. The native second and third stack arguments
 * are unused; the logical C API exposes preview and the final x/y pair only.
 * Returns full DWORD 0/1. Allocation failure deliberately continues through
 * record zero, map stamping and links, just as the original constructors. */
uint32_t EntertainmentBuildBooth(
    const EntertainmentConstructionContext *context,
    uint32_t preview, int32_t x, int32_t y);
uint32_t EntertainmentBuildBandstand(
    const EntertainmentConstructionContext *context,
    uint32_t preview, int32_t x, int32_t y);
uint32_t EntertainmentBuildPavilion(
    const EntertainmentConstructionContext *context,
    uint32_t preview, int32_t x, int32_t y);
uint32_t EntertainmentBuildFestivalSquare(
    const EntertainmentConstructionContext *context,
    uint32_t preview, int32_t x, int32_t y);
