#ifndef PHARAOH_UI_WINDOW_PROCEDURE_KEYS_H
#define PHARAOH_UI_WINDOW_PROCEDURE_KEYS_H

#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/military/legion_orders.h"

/* The callees of the keyboard messages of the window procedure 0x00414CD0.
   A NULL member skips its call (a host without that owner). */
typedef struct PharaohWindowKeyOperations {
    void *user_data;
    void (*city_hotkey)(void *, uint32_t message, uint32_t key);   /* 0x0041D110 */
    void (*text_character)(void *, uint32_t key);                  /* 0x004CC250 */
    void (*text_home)(void *);                                     /* 0x004CC3C0 */
    void (*text_end)(void *);                                      /* 0x004CC3E0 */
    void (*text_right)(void *);                                    /* 0x004CC390 */
    void (*text_left)(void *);                                     /* 0x004CC370 */
    void (*text_insert)(void *);                                   /* 0x004CC360 */
    void (*text_delete)(void *);                                   /* 0x004CC350 */
    void (*text_backspace)(void *);                                /* 0x004CC330 */
    void (*text_return)(void *);                                   /* 0x004CC320 */
    void (*change_game_speed)(void *, uint32_t down);              /* 0x00416BA0 */
    void (*clear_warnings)(void *);                                /* 0x004E2AB0 */
    void (*transport_button)(void *);                              /* 0x00406B40 */
    void (*transport_return)(void *);                              /* 0x00406E80 */
    void (*warship_button)(void *);                                /* 0x00406C90 */
    void (*warship_return)(void *);                                /* 0x00406DE0 */
    void (*legion_order_button)(void *);                           /* 0x00406720 */
    void (*legion_order_toggle)(void *);                           /* 0x00407110 */
    void (*legion_return)(void *);                                 /* 0x00406FB0 */
    void (*numeric_digit)(void *);                                 /* 0x004035A0 */
    void (*numeric_cancel)(void *);                                /* 0x00403770 */
    void (*numeric_confirm)(void *);                               /* 0x004035F0 */
    void (*refresh_tomb_overlay)(void *);                          /* 0x00547A60 */
    void (*toggle_overlay)(void *, int32_t overlay);               /* 0x004168E0 */
    void (*show_advisor)(void *, uint32_t advisor);                /* 0x00416990 */
    void (*focus_next_legion)(void *);                             /* 0x00416A20 */
    void (*rotate_city)(void *);                                   /* 0x00409EB0 */
    void (*nudge_empire_object)(void *, int32_t direction, int32_t step); /* 0x00407C10 */
    void (*trade_advisor_scroll)(void *);                          /* 0x0040C760 */
    void (*storage_orders_scroll)(void *);                         /* 0x0040C6B0 */
    void (*toggle_orders_view)(void *);                            /* 0x0040C630 */
    int32_t (*storage_orders_visible_rows)(void *);                /* 0x00502780 */
    void (*file_list_scroll)(void *);                              /* 0x00402980 */
    void (*map_list_scroll)(void *);                               /* 0x0041F460 */
    void (*player_list_scroll)(void *);                            /* 0x00516890 */
    void (*god_debug_effect)(void *, int32_t god, int32_t level, int32_t effect); /* 0x004C47A0 */
    void (*update_build_menu)(void *);                             /* 0x00404350 */
    void (*update_build_buttons)(void *);                          /* 0x004051A0 */
    void (*unlock_campaign)(void *);                               /* 0x0041BAE0 */
    const char *(*player_record_path)(void *);                     /* 0x00516A20 */
    void (*save_campaign_profile)(void *, const char *path);       /* 0x0041B8A0 */
    void (*set_bookmark)(void *, int32_t bookmark);                /* 0x00416B10 */
    void (*go_to_bookmark)(void *, int32_t bookmark);              /* 0x00416AC0 */
    void (*release_graphics)(void *, int32_t full);                /* 0x004D01E0 */
    void (*begin_graphics)(void *);                                /* 0x004D0220 */
    void (*configure_display)(void *, int32_t mode);               /* 0x004CFDC0 */
    void (*resize_screen)(void *);                                 /* 0x00414BD0 */
    void (*open_display_confirmation)(void *);                     /* 0x00402DA0 */
    void (*stop_video)(void *);                                    /* 0x00539170 */
    void (*select_text)(void *, int32_t group, int32_t entry);     /* 0x004CC110 */
    void (*select_secondary_text)(void *, int32_t group, int32_t entry); /* 0x004CC160 */
    int32_t (*message_box)(void *, const char *title, const char *body,
        uint32_t type);                                            /* 0x00538CD0 */
    void (*refresh_flood_editor)(void *);                          /* 0x00406090 */
} PharaohWindowKeyOperations;

typedef struct PharaohWindowKeyContext {
    const PharaohWindowKeyOperations *operations;
    uint8_t *current_window;                  /* 0x00E38DDA */
    uint8_t *redraw;                          /* 0x00E38DCA */
    uint8_t *key_pressed;                     /* 0x00E38E4E, set by every WM_KEYDOWN */
    uint32_t *button_parameter;               /* 0x00D3B198 */
    uint32_t *button_secondary_parameter;     /* 0x00D3B194 */
    int32_t *control_held;                    /* 0x00E92E20 */
    int32_t *shift_held;                      /* 0x00E92E24 */
    const int32_t *editor_active;             /* 0x00605A3C */
    const uint8_t *cheats_disabled;           /* 0x00578C68 */
    const uint8_t *campaign_loaded;           /* 0x00E38E74 */
    uint8_t *game_paused;                     /* 0x00E38E60 */
    uint8_t *placement_toggle;                /* 0x00605A5C */
    int32_t *extra_camera_bounds;             /* 0x006FDC50 */
    uint8_t *alternate_overlay;               /* 0x006DE515 */
    uint8_t *show_all;                        /* 0x00775680 */
    int32_t *overlay;                         /* 0x00E94E0C */
    int32_t *previous_overlay;                /* 0x00E94E10 */
    int32_t *key_scroll_east;                 /* 0x00E92E2C, VK_RIGHT */
    int32_t *key_scroll_west;                 /* 0x00E92E30, VK_LEFT */
    int32_t *key_scroll_south;                /* 0x00E92E34, VK_DOWN */
    int32_t *key_scroll_north;                /* 0x00E92E38, VK_UP */
    const int32_t *selected_formation;        /* 0x00BCB9C0 */
    PharaohNativeLegionRecord *legions;       /* 0x00BCB9C8, stride 0x90 */
    int32_t *selected_formation_id;           /* 0x00EADCCC */
    const int32_t *transport_enabled;         /* 0x00D05708 */
    const int32_t *ship_enabled;              /* 0x00D0570C */
    const int32_t *selected_transport;        /* 0x00D05700 */
    const int32_t *selected_ship;             /* 0x00D05704 */
    int32_t *panel_warship_id;                /* 0x00EADCC4 */
    int32_t *panel_transport_id;              /* 0x00EADCC8 */
    const int32_t *building_info_kind;        /* 0x00EADD50 */
    const int32_t *selected_building;         /* 0x00EADD6C */
    const int32_t *selection_mode;            /* 0x00EADCC0 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *advisor;                   /* 0x00605A44 */
    int32_t *debug_god;                       /* 0x00605A08 */
    int32_t *debug_level;                     /* 0x00605A04 */
    int32_t *debug_effect;                    /* 0x00605A00 */
    int32_t *allow_all_buildings;             /* 0x00605A0C */
    int32_t *debug_grid_overlay;              /* 0x00E38E94 */
    int32_t *fullscreen;                      /* 0x00E38E5C */
    int32_t *display_transition;              /* 0x005E06B0 */
    void *const *main_window;                 /* 0x00E39140 */
    const int32_t *client_width;              /* 0x00E38D9C */
    const int32_t *client_height;             /* 0x00E38D98 */
    const int32_t *screen_width;              /* 0x00E38DB0 */
    const int32_t *screen_height;             /* 0x00E38DAC */
    const int32_t *desktop_width;             /* 0x00E38DB8 */
    const int32_t *desktop_height;            /* 0x00E38DB4 */
    const char *const *current_text;          /* 0x00E20768 */
    const char *const *secondary_text;        /* 0x00E20764 */
    uint8_t *raw_button_bits;                 /* 0x00E38E07 */
    uint8_t *quit_requested;                  /* 0x00D3B43D */
} PharaohWindowKeyContext;

/* Complete typed C translation of the keyboard messages of Pharaoh.exe
   0x00414CD0 (WM_KEYDOWN 0x004158BA, WM_KEYUP 0x004162CB, WM_CHAR 0x004150C2,
   WM_SYSKEYDOWN 0x00415071; WM_DEADCHAR takes the default path). The
   entry gates of the procedure that precede them, the input capture
   0x006FDC40 and the video player 0x006FDC54, are the caller's: the C starts
   at 0x00414D68 with both inactive. Returns 0 after VK_ESCAPE and otherwise
   DefWindowProcA's result, as the native's common exit 0x0041635D. */
intptr_t pharaoh_window_procedure_keyboard(const PharaohWindowKeyContext *c,
    void *window, uint32_t message, uintptr_t wparam, intptr_t lparam);

#endif
