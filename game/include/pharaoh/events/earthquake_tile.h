#ifndef PHARAOH_EVENTS_EARTHQUAKE_TILE_H
#define PHARAOH_EVENTS_EARTHQUAKE_TILE_H

#include <stdint.h>

#include "pharaoh/building/type_queries.h"

/* Bind these to the canonical owners named in the comments. */
typedef struct PharaohEarthquakeTileOperations {
    void *user_data;
    void (*destroy_by_fire)(void *, int32_t building, uint8_t origin);   /* 0x0046D100 */
    void (*destroy_linked)(void *, int32_t building, int32_t burn);      /* 0x004695D0 */
    void (*sound)(void *, int32_t effect);                               /* 0x0053B090 */
    void (*set_fault_image)(void *, int32_t x, int32_t y, int32_t value); /* 0x004798E0 */
    void (*refresh_gardens)(void *);                                     /* 0x00476530 */
    void (*refresh_roads)(void *);                                       /* 0x0047B570 */
    void (*refresh_paved)(void *, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t mode); /* 0x00475720 */
    void (*routing_citizen)(void *, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t mode); /* 0x00516F90 */
    void (*routing_noncitizen)(void *, int32_t x0, int32_t y0, int32_t x1, int32_t y1);  /* 0x005173A0 */
    void (*routing_walls)(void *);                                       /* 0x005178E0 */
    void (*spawn_dust)(void *, int32_t x, int32_t y, int32_t size, uint8_t collapse); /* 0x0048C0E0 */
} PharaohEarthquakeTileOperations;

typedef struct PharaohEarthquakeTileState {
    PharaohBuildingTypeRecord *buildings;
    const int16_t *building_ids;           /* 0x00B4E6FC */
    uint32_t *terrain;                     /* 0x00AF598C */
    const int32_t *grid_start;             /* 0x00BCA2D8 */
    const int32_t *map_width, *map_height; /* 0x00BCA2D0/0x00BCA2D4 */
} PharaohEarthquakeTileState;

/* Complete typed C translation of Pharaoh.exe 0x0044BD50: an earthquake
   destroys the building on (x, y) (state 5), clears the terrain and opens a
   fault, then refreshes images and routing around it. */
void pharaoh_earthquake_break_tile(const PharaohEarthquakeTileState *s,
    const PharaohEarthquakeTileOperations *o, int32_t x, int32_t y);

#endif
