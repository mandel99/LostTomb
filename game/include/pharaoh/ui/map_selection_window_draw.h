#ifndef PHARAOH_UI_MAP_SELECTION_WINDOW_DRAW_H
#define PHARAOH_UI_MAP_SELECTION_WINDOW_DRAW_H

#include <stdint.h>

typedef struct PharaohMapSelectionDrawOperations {
    void *user_data;
    void (*draw_image)(void *, int32_t image, int32_t x, int32_t y);                       /* 0x0053E590 */
    void (*inner_panel)(void *, int32_t x, int32_t y, int32_t width_blocks, int32_t height_blocks); /* 0x00536A30 */
    void (*draw_list)(void *);                                                             /* 0x0041F220 */
    void (*draw_scrollbar)(void *);                                                        /* 0x0041E1B0 */
    void (*select_text)(void *, int32_t group, int32_t entry);                             /* 0x004CC110 */
    void (*select_text_secondary)(void *, int32_t group, int32_t entry);                   /* 0x004CC160 */
    void (*expand_text)(void *, const char *text, char *out, int32_t size);                /* 0x00448370 */
    void (*draw_centered)(void *, const char *text, int32_t x, int32_t y, int32_t width, int32_t color, int32_t flags); /* 0x004CC720 */
    void (*draw_catalog_centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t color, int32_t flags);                                      /* 0x004CCB30 */
    void (*draw_catalog)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t color, int32_t flags); /* 0x004CCBB0 */
    void (*draw_year)(void *, int32_t flag, int32_t year, int32_t x, int32_t y, int32_t color, int32_t flags); /* 0x004CCCB0 */
    void (*draw_number)(void *, int32_t value, int32_t padding, const char *suffix, int32_t x, int32_t y,
        int32_t color, int32_t flags);                                                     /* 0x004CCE00 */
    void (*draw_number_between)(void *, int32_t value, const char *prefix, const char *suffix,
        int32_t x, int32_t y, int32_t width, int32_t color, int32_t flags);                /* 0x004CCF20 */
    void (*draw_text_pair)(void *, const char *first, const char *second, int32_t x, int32_t y,
        int32_t width, int32_t color, int32_t flags);                                      /* 0x004CCD60 */
    void (*draw_wrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t color, int32_t flags);                                                     /* 0x004CCFD0 */
    int32_t (*invasion_count)(void *);                                                     /* 0x0041E3B0 */
    int32_t (*rating)(void *);                                                             /* 0x0041E470 */
    int32_t (*entry_kind)(void *, int32_t index);                                          /* 0x0041DFE0 */
} PharaohMapSelectionDrawOperations;

typedef struct PharaohMapSelectionDrawContext {
    const int32_t *screen_width, *screen_height;       /* 0x00E38DB0/0x00E38DAC */
    int32_t *view_x, *view_y, *view_width, *view_height; /* 0x00D3B56C/0x00D3B568/0x00D3B574/0x00D3B570 */
    const int32_t *origin_x, *origin_y;                /* 0x00E38DA8/0x00E38DA4 */
    uint8_t *redraw;                                   /* 0x00E38DCA */
    uint8_t *flag_df8, *flag_e04, *flag_dc9;           /* 0x00E38DF8/0x00E38E04/0x00E38DC9 */
    const uint32_t *editor_active;                     /* 0x00605A3C */
    const int32_t *map_list;                           /* 0x00704DB0 */
    const int32_t *map_info;                           /* 0x00704DAC, PharaohMapSelectionInfo */
    const int32_t *selected_file;                      /* 0x00704DBC */
    const int32_t *editor_background, *custom_background, *campaign_background; /* 0x00F55C2C/0x00F55CB4/0x00F55CBC */
    const int16_t *scenario_image;                     /* 0x00784B5E */
    const int32_t *scenario_images_low, *scenario_images_high; /* 0x00F55C94/0x00F57314 */
    const char **current_text, **secondary_text;       /* 0x00E20768/0x00E20764 */
    int32_t *text_width;                               /* 0x00E20778 */
    int32_t *token_mode;                               /* 0x00784F0C */
    const char *map_name, *description;                /* 0x00E37078/0x00784914 */
    const int16_t *start_year;                         /* 0x007848D8 */
    const uint32_t *climate;                           /* 0x00784CB0 */
    const int32_t *map_size;                           /* 0x00784904 */
    const int16_t *open_play;                          /* 0x00784B60 */
    const uint8_t *goal_culture, *goal_prosperity, *goal_kingdom; /* 0x00784C3C/0x00784C3D/0x00784C3F */
    const int32_t *goal_culture_value, *goal_prosperity_value, *goal_kingdom_value; /* 0x00784C24/0x00784C28/0x00784C30 */
    const int32_t *goal_population, *goal_population_value; /* 0x00784C58/0x00784C5C */
    const int32_t *goal_houses, *goal_house_level;     /* 0x00784C34/0x00784C38 */
    const int32_t *goal_c50, *goal_c54, *goal_c48, *goal_c4c; /* 0x00784C50/54/48/4C */
    const int16_t *requirements;                       /* 0x00784DE0, 3 */
    const char *number_suffix;                         /* 0x0057C048 */
    const char *empty_text;                            /* 0x007027D4 */
    const int32_t *difficulty;                         /* 0x00E39080 */
    const int8_t *mission;                             /* 0x00E38EA8 */
    const uint8_t *missions;                           /* 0x007009DC, stride 0x4C */
    const int32_t *color_normal, *color_highlight, *color_button, *color_title; /* 0x00F56F94/0x00F56F9C/0x00F56F8C/0x00F56FB4 */
} PharaohMapSelectionDrawContext;

/* Complete typed C translation of Pharaoh.exe 0x0041E5C0: the map / mission
   selection window: background, list, preview image, campaign title, the
   scenario facts (name, description, start year, climate, size, invasions,
   rating, goals, required buildings, difficulty) or the campaign mission
   briefing, and the button captions. */
void pharaoh_map_selection_window_draw(const PharaohMapSelectionDrawContext *c,
    const PharaohMapSelectionDrawOperations *o);

#endif
