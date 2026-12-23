#pragma once

#include <stdint.h>

typedef struct VenueTileContext {
    uint32_t *images;               /* 0x00B7482C */
    uint32_t *terrain;              /* 0x00AF598C */
    int16_t *buildingIds;          /* 0x00B4E6FC */
    uint8_t *buildingFootprints;   /* 0x00B285CC */
    const uint8_t *random;          /* 0x00ACF85C */
    uint8_t *citizenRouting;       /* 0x00EE0C50 */
    uint8_t *edges;                 /* 0x00B67D1C */
    uint32_t orientation;
    uint32_t skipImageA;
    uint32_t plazaImageBase;
    uint32_t skipImageB;
    uint32_t randomPlazaBase;
    uint32_t defaultVenueImage;
    uint32_t venueImageBase2x2;  /* venue tiles by footprint size */
    uint32_t venueImageBase3x3;
    uint32_t venueImageBase4x4;
    uint32_t venueImageBase5x5;
    const int32_t *venueOffsets;   /* 0x005D2078: 4 turns per venue */
} VenueTileContext;

struct MapSurfaceContext;
/* The caller supplies citizenRouting (the live citizen-routing byte grid). */
void MapBindVenueTiles(VenueTileContext *context,
    const struct MapSurfaceContext *surface);

void MapAddVenuePlazaTiles(VenueTileContext *context,
    uint32_t gridOffset, int32_t buildingType, uint16_t buildingId);
