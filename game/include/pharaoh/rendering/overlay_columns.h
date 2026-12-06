#ifndef PHARAOH_RENDERING_OVERLAY_COLUMNS_H
#define PHARAOH_RENDERING_OVERLAY_COLUMNS_H

#include <stdbool.h>
#include <stdint.h>
#include "pharaoh/rendering/overlay_column_draw.h"

enum PharaohOverlayColumnStyle {
    PHARAOH_OVERLAY_COLUMN_SERVICE = 0,
    PHARAOH_OVERLAY_COLUMN_RISK = 1,
    PHARAOH_OVERLAY_COLUMN_WATER = 2
};

enum PharaohHouseEducation {
    PHARAOH_HOUSE_EDUCATION_NONE = 0,
    PHARAOH_HOUSE_EDUCATION_SCHOOL_OR_LIBRARY = 1,
    PHARAOH_HOUSE_EDUCATION_SCHOOL_AND_LIBRARY = 2,
    PHARAOH_HOUSE_EDUCATION_HIGHER = 3
};

typedef struct PharaohTileOffset {
    int32_t x;
    int32_t y;
} PharaohTileOffset;

typedef struct PharaohOverlayBuilding {
    int32_t previous_part_building_id;
    int32_t type;
    int32_t tile_x;
    int32_t tile_y;
    uint8_t house_size;
    uint8_t temple_orientation;
    int16_t fire_risk;
    int16_t damage_risk;
    int32_t plague_risk;
    int32_t malaria_risk;
    int32_t crime_risk;
    int8_t entertainment;
    int8_t education;
    uint8_t juggler_access;
    uint8_t musician_access;
    uint8_t dancer_access;
    uint8_t senet_access;
    uint8_t zoo_access;
    uint8_t water_access;
    uint8_t school_access;
    uint8_t library_access;
    uint8_t dentist_access;
    uint8_t physician_access;
    uint8_t apothecary_access;
    uint8_t mortuary_access;
    uint8_t courthouse_access;
    int32_t houses_covered;
    uint8_t num_gods;
    int32_t tax_coverage;
} PharaohOverlayBuilding;

/* The building columns of the overlay top pass 0x00439F10 over the native
   building records (0x007999D8, 0x108 bytes). Every column but fire and damage
   first stores the tile's image in 0x00D3B5C0. */
typedef struct PharaohOverlayColumnContext {
    const PharaohOverlayColumnDrawContext *column; /* 0x004361A0 */
    const uint8_t *buildings;            /* 0x007999D8 */
    const uint32_t *images;              /* 0x00B7482C */
    const uint8_t *edges;                /* 0x00B67D1C */
    const uint32_t *tile;                /* 0x0070E488 */
    int32_t *active_image;               /* 0x00D3B5C0 */
    const int32_t *orientation;          /* 0x00BCA2E0 */
    const int32_t (*part_offsets)[2];    /* 0x005D1FF8 */
    const uint8_t *house_food_types;     /* 0x0070CDF4 DWORD, stride 0x58 by house level */
    const int32_t *coin_image_base;      /* 0x00F56A34 */
    void *user_data;
    uint8_t (*is_farm)(void *user_data, int32_t building);              /* 0x00488030 AL */
    void (*tile_to_pixel)(void *user_data, int32_t x, int32_t y,
        int32_t *pixel_x, int32_t *pixel_y);                             /* 0x004F0BA0 */
    uint32_t (*can_produce)(void *user_data, int32_t resource);         /* 0x00443B90 */
    uint32_t (*can_import_potentially)(void *user_data, int32_t resource); /* 0x004439C0 */
    int32_t (*house_tax_income)(void *user_data, int32_t building);     /* 0x0046F1C0 */
    void (*status_top)(void *user_data, int32_t building, int32_t x, int32_t y);   /* 0x00435E70 */
    void (*house_status)(void *user_data, int32_t building, int32_t x, int32_t y); /* 0x004360A0 */
} PharaohOverlayColumnContext;

typedef void (*PharaohOverlayColumnFunction)(const PharaohOverlayColumnContext *,
    int32_t building, int32_t x, int32_t y);
/* Complete C translations of Pharaoh.exe entries. */
void pharaoh_overlay_draw_fire_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435290 */
void pharaoh_overlay_draw_damage_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x004353A0 */
void pharaoh_overlay_draw_malaria_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x004354B0 */
void pharaoh_overlay_draw_disease_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435510 */
void pharaoh_overlay_draw_crime_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435570 */
void pharaoh_overlay_draw_entertainment_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x004355D0 */
void pharaoh_overlay_draw_education_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435630 */
void pharaoh_overlay_draw_booth_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x004356A0 */
void pharaoh_overlay_draw_bandstand_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435700 */
void pharaoh_overlay_draw_pavilion_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435760 */
void pharaoh_overlay_draw_senet_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x004357C0 */
void pharaoh_overlay_draw_zoo_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435820 */
void pharaoh_overlay_draw_bazaar_access_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435880 */
void pharaoh_overlay_draw_water_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435A10 */
void pharaoh_overlay_draw_religion_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435A70 */
void pharaoh_overlay_draw_school_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435AC0 */
void pharaoh_overlay_draw_library_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435B20 */
void pharaoh_overlay_draw_physician_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435B80 */
void pharaoh_overlay_draw_dentist_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435BE0 */
void pharaoh_overlay_draw_apothecary_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435C40 */
void pharaoh_overlay_draw_mortuary_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435CA0 */
void pharaoh_overlay_draw_courthouse_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435D00 */
void pharaoh_overlay_draw_tax_income_column(const PharaohOverlayColumnContext *, int32_t, int32_t, int32_t); /* 0x00435D60 */
void pharaoh_overlay_draw_tax_coins(const PharaohOverlayColumnContext *, int32_t value, int32_t x, int32_t y); /* 0x00435DE0 */
/* The column switch of 0x00439F10 (0x0043A64D): the overlay's column, if any. */
void pharaoh_overlay_draw_building_column(const PharaohOverlayColumnContext *, uint32_t overlay,
    int32_t building, int32_t x, int32_t y);

#endif
