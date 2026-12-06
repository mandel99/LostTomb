#ifndef PHARAOH_MAP_WATER_LIFT_PROPAGATION_H
#define PHARAOH_MAP_WATER_LIFT_PROPAGATION_H

#include <stdint.h>

typedef struct PharaohWaterLiftOperations {
    void *user_data;
    void (*reset_water_tiles)(void *);                                       /* 0x00468790 */
    uint8_t (*lift_has_source)(void *, int32_t building);                    /* 0x00487E60 AL */
    void (*lift_state_changed)(void *, int32_t building);                    /* 0x00487EC0 */
    void (*refresh_floods)(void *);                                          /* 0x004BEB90 on 0x00D05720 */
    int32_t (*water_orientation)(void *, int32_t x, int32_t y, uint32_t rotate, uint8_t allow); /* 0x0047CC70 */
    void (*irrigate_from)(void *, int32_t tile);                             /* 0x00468590 */
    void (*mark_terrain)(void *, int32_t x, int32_t y, int32_t size, int32_t radius, uint32_t bits); /* 0x004824B0 */
    void (*set_building_image)(void *, uint16_t building, int32_t x, int32_t y, int32_t w, int32_t h,
        int32_t image, int32_t flags);                                       /* 0x0047BF50 */
} PharaohWaterLiftOperations;

typedef struct PharaohWaterLiftContext {
    uint32_t *terrain;                    /* 0x00AF598C, 0xCB10 tiles */
    uint8_t *buildings;                   /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building;      /* 0x0078D790 */
    int16_t *work_list;                   /* 0x0078E178, 8000 bytes */
    int32_t *work_count;                  /* 0x0078D83C */
    int32_t *work_cursor;                 /* 0x0078D840 */
    const int32_t *lifts_disabled;        /* 0x0078D7B0 */
    int32_t *lift_orientation;            /* 0x00BC96DC */
    const int32_t *front_offsets;         /* 0x005CD6C8, by orientation ^ 2 */
    const int32_t *back_offsets;          /* 0x005CD6D8 */
    const int8_t *desirability;           /* 0x00AC2D4C */
    const int32_t *well_image;            /* 0x00F564D4 */
    const int32_t *fountain_image;        /* 0x00F56644 */
} PharaohWaterLiftContext;

/* Complete typed C translation of Pharaoh.exe 0x004555D0: clears the
   water terrain bits, re-evaluates every water lift (type 0x5A, state BYTE
   +0x35), propagates staffed active lifts in repeated work-list passes,
   marks their irrigation, then refreshes wells (0x5C) and water supplies
   (0xB4) with the desirable image variant. */
void pharaoh_water_lift_propagation_rebuild(const PharaohWaterLiftContext *c,
    const PharaohWaterLiftOperations *o);

#endif
