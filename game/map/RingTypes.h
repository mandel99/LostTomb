#pragma once

#include <stddef.h>
#include <stdint.h>

enum {
    MapRingDistanceCount = 12,
    MapRingBuildingSizeCount = 5,
    MapRingBuildingDistanceCount = 6,
    MapRingDistanceGridOffsetCount = 624,
    MapRingGridWidth = 228
};

typedef struct RingTile {
    int8_t x;
    int8_t y;
} RingTile;

typedef struct RingOffsetTables {
    RingTile distance12Tiles[96];
    RingTile distance11Tiles[88];
    RingTile distance10Tiles[80];
    RingTile distance9Tiles[72];
    RingTile distance8Tiles[64];
    RingTile distance7Tiles[56];
    RingTile distance6Tiles[48];
    RingTile distance5Tiles[40];
    RingTile distance4Tiles[32];
    RingTile distance3Tiles[24];
    RingTile distance2Tiles[16];
    RingTile distance1Tiles[8];
    int16_t size6Offsets[288];
    int16_t size5Offsets[264];
    int16_t size4Offsets[240];
    int16_t size3Offsets[216];
    int16_t size2Offsets[192];
} RingOffsetTables;

typedef struct MapRingInitContext {
    RingOffsetTables *ringOffsets; /* 0x0070BAAC */
    int16_t *distanceGridOffsets; /* 0x0070C8EC */
} MapRingInitContext;

_Static_assert(sizeof(RingTile) == 2,
    "native ring tile coordinates are signed bytes");
_Static_assert(offsetof(RingOffsetTables, size6Offsets) == 0x4e0 &&
    offsetof(RingOffsetTables, size2Offsets) == 0xcc0 &&
    sizeof(RingOffsetTables) == 0xe40,
    "ring coordinate and building offset tables preserve native layout");
