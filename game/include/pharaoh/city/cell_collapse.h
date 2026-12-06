#ifndef PHARAOH_CITY_CELL_COLLAPSE_H
#define PHARAOH_CITY_CELL_COLLAPSE_H

#include <stdint.h>

/* Native state of the tile collapse/robbery handler 0x00469140 and its
   neighbours 0x004690F0 and 0x00469F80. */
typedef struct PharaohCellCollapseContext {
    uint8_t *buildings;             /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building;/* 0x0078D790 */
    const int16_t *building_ids;    /* 0x00B4E6FC */
    const uint32_t *terrain;        /* 0x00AF598C */
    uint8_t *players;               /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    const uint32_t *difficulty;     /* 0x00E39080, index 0..4 */
    int32_t *undo_venue_flag;       /* 0x0077567C */
    int32_t *money_popup;           /* 0x00E950DC */
    int16_t *heat;                  /* 0x00A9CC1C */
    const int32_t *grid_start;      /* 0x00BCA2D8 */
    int32_t *routing_dirty;         /* 0x00BC9694 */
    void *user;
    void (*kill_sentries_at)(void *user, int32_t x, int32_t y);                  /* 0x004B7510 */
    void (*clear_building_rect)(void *user, int32_t id, int32_t x, int32_t y, int32_t w,
        int32_t h);                                                              /* 0x0047C2B0 */
    void (*complex_clear_parts)(void *user, int32_t id);                         /* 0x004C03D0 */
    void (*undo_venue_remove)(void *user, int32_t id, int32_t kind);             /* 0x0043FD00 */
    void (*refresh_money_values)(void *user);                                    /* 0x004684E0 */
    void (*post_warning)(void *user, int32_t id, int32_t a, int32_t b);          /* 0x004E2970 */
    void (*spawn_dust)(void *user, int32_t x, int32_t y, int32_t size, uint8_t collapse); /* 0x0048C0E0 */
    void (*destroy_linked_parts)(void *user, int32_t id, int32_t flag);          /* 0x004695D0 */
    void (*repair_sentries)(void *user);                                         /* 0x00497B90 */
    void (*refresh_wall_region)(void *user, int32_t x, int32_t y, int32_t size); /* 0x0047AFD0 */
    void (*refresh_channel_region)(void *user, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
        int32_t flag);                                                           /* 0x0047BAE0 */
    void (*routing_init_citizen)(void *user);                                    /* 0x00517370 */
    void (*routing_init_noncitizen)(void *user);                                 /* 0x00517660 */
    void (*routing_init_walls)(void *user);                                      /* 0x005178E0 */
    void (*play_sound)(void *user, int32_t id);                                  /* 0x0053B090 */
    void (*routing_update_citizen_rect)(void *user, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1, int32_t flag);                                               /* 0x00516F90 */
    void (*routing_update_noncitizen_rect)(void *user, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1);                                                             /* 0x005173A0 */
} PharaohCellCollapseContext;

/* 0x004690F0: raise the WORD heat of grid cell; collapse it above threshold. */
void pharaoh_city_cell_add_heat(PharaohCellCollapseContext *c, int32_t cell, int32_t threshold);
/* 0x00469140: collapse the building or terrain at cell (x, y); houses, mansions
   and treasury holders lose money by the difficulty rate {0,15,30,60,100}. */
void pharaoh_city_cell_collapse(PharaohCellCollapseContext *c, int32_t x, int32_t y, int32_t cell);
/* 0x00469F80: destroy the first active building of type; returns its grid
   offset DWORD (+0x0C), or 0. */
int32_t pharaoh_city_destroy_first_of_type(PharaohCellCollapseContext *c, int32_t type);

#endif
