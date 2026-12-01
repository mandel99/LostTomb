#ifndef PHARAOH_MAP_FERTILITY_REFRESH_ALL_H
#define PHARAOH_MAP_FERTILITY_REFRESH_ALL_H
#include <stdint.h>
typedef struct PharaohFertilityRefreshContext {
    const int32_t *width; /* 0x00BCA2D0 */
    const int32_t *height; /* 0x00BCA2D4 */
    void *user_data;
    void (*refresh_region)(void *, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1, uint8_t refresh_meadow); /* 0x00488E90 */
} PharaohFertilityRefreshContext;
void pharaoh_map_fertility_refresh_all(const PharaohFertilityRefreshContext *c); /* 0x00489030 */
#endif
