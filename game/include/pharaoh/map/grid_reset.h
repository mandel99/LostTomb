#ifndef PHARAOH_MAP_GRID_RESET_H
#define PHARAOH_MAP_GRID_RESET_H

#include <stdint.h>

enum { PHARAOH_MAP_RESET_GRID_COUNT = 18, PHARAOH_MAP_RESET_IMAGE_TABLE_COUNT = 11 };

/* Native state of 0x0046FA40. grids[] are, in native clear order:
   0x00B7482C images, 0x00B67D1C edges, 0x00B4E6FC building ids,
   0x00AF598C terrain, 0x00A5D4CC soil, 0x00AE8E7C, 0x00B350DC,
   0x00B285CC footprint, 0x00ADC36C, 0x00ACF85C variant,
   0x00AC2D4C desirability, 0x00AB623C, 0x00A9CC1C heat, 0x00A9010C,
   0x00A835FC, 0x00A76AEC, 0x00A69FDC, 0x00A509BC. image_tables[] are
   0x005CA658..0x005CC678 with the native counts. */
typedef struct PharaohMapGridResetContext {
    void *grids[PHARAOH_MAP_RESET_GRID_COUNT]; /* 0x00B7482C 0x00B67D1C 0x00B4E6FC 0x00AF598C 0x00A5D4CC 0x00AE8E7C 0x00B350DC 0x00B285CC 0x00ADC36C 0x00ACF85C 0x00AC2D4C 0x00AB623C 0x00A9CC1C 0x00A9010C 0x00A835FC 0x00A76AEC 0x00A69FDC 0x00A509BC */
    uint32_t *distance_grid;          /* 0x00A43EAC, 0x32C4 DWORDs set to -1 */
    void *image_tables[PHARAOH_MAP_RESET_IMAGE_TABLE_COUNT]; /* 0x005CA658 0x005CA958 0x005CAC58 0x005CB9D8 0x005CBCD8 0x005CBDC8 0x005CBEA8 0x005CC158 0x005CC268 0x005CC378 0x005CC678 */
    void *user;
    void (*floods_reset)(void *user);                                   /* 0x004BE0F0 */
    void (*image_context_reset)(void *user, void *table, int32_t count); /* 0x00484EE0 */
    void (*terrain_initialize_outside)(void *user);                     /* 0x0046FC30 */
    void (*random_init)(void *user);                                    /* 0x0046FC80 */
    void (*alternate_terrain_init)(void *user);                         /* 0x00475B80 */
} PharaohMapGridResetContext;

/* 0x0046FA40: clear every map grid and reinitialise map image state. */
void pharaoh_map_grids_clear_all(const PharaohMapGridResetContext *c);

#endif
