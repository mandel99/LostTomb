#ifndef PHARAOH_UI_CITY_INPUT_ACTIONS_H
#define PHARAOH_UI_CITY_INPUT_ACTIONS_H
#include "pharaoh/rendering/minimap.h"
#include "pharaoh/ui/city_chrome_draw.h"
#include "pharaoh/ui/image_button_input.h"
#include "pharaoh/ui/city_message_queue.h"
#include "pharaoh/ui/transport_cursor.h"
#include "pharaoh/military/formation_counts.h"

/* Native0043EF10: all minimap scratch fields alias the draw owner's fields;
   mouse coordinates are actual E38E34/E38E30 slots. */
uint32_t pharaoh_minimap_mouse_grid(PharaohMinimap *,
    const int32_t *mouse_x,const int32_t *mouse_y,
    int32_t x,int32_t y,int32_t width,int32_t height);

typedef struct PharaohMinimapClickContext {
    PharaohMinimap *minimap; /* C state for 0043EF10 */
    PharaohCityViewContext *view;
    const int32_t *mouse_x;         /* 0x00E38E34 */
    const int32_t *mouse_y;         /* 0x00E38E30 */
    const int32_t *hovered;         /* 0x007056A0 */
    const int32_t *sidebar_x;       /* 0x00F53F64 */
    const uint8_t *left_down;       /* 0x00E38E03 */
    const uint8_t *right_went_down; /* 0x00E38DF7 */
    const uint32_t *editor_active;  /* 0x00605A3C */
    int32_t *focus_x;               /* 0x00D3B4E4, actual 00430CD0 output */
    int32_t *focus_y;               /* 0x00D3B4E0 */
} PharaohMinimapClickContext;
uint32_t pharaoh_minimap_sidebar_click(const PharaohMinimapClickContext *);

typedef struct PharaohCityRotateInputContext {
    PharaohCityChromeDrawContext *chrome;
    PharaohImageButtonInputState *input; /* actual shared cursor/parameter slots */
    const int16_t *trailing_trigger; /* actual adjacent storage used by00425990 */
    uint32_t *tooltip;               /* 0x007056B8 */
    uint32_t *selected_mode;         /* 0x00705698 */
    uint8_t *redraw;                 /* 0x00E38DC9 */
} PharaohCityRotateInputContext;
uint8_t pharaoh_city_rotate_button_input(const PharaohCityRotateInputContext *);
void pharaoh_city_top_menu_help(const int32_t *hovered,
    const PharaohCityMessageQueueContext *messages,uint8_t *redraw);

typedef struct PharaohCitySelectionContext {
    uint8_t *current_window;              /* 0x00E38DDA */
    uint8_t *redraw;                      /* 0x00E38DCA */
    const int32_t *construction_tool;     /* 0x006059E8 */
    const int32_t *selected_grid;         /* 0x00BCA2C4 */
    const int32_t *cursor_x;              /* 0x00BCA2C8 */
    const int32_t *cursor_y;              /* 0x00BCA2CC */
    const int32_t *grid_start;            /* 0x00BCA2D8 */
    const int32_t *direction_deltas;      /* 0x005F80FC, eight entries */
    const int16_t *walker_heads;          /* 0x00B350DC */
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    /* Passed only to the legion lookup 0x004B5520. */
    const PharaohTransportCursorGrid *legion_grid; /* [scratch] */
    const PharaohFormationCountRecord *formations; /* 0x00BCB9C8, 50 x 144 */
    int32_t *selected_legion;             /* 0x00BCB9C0 */
    int32_t *selected_warship;            /* 0x00D05704 */
    int32_t *warship_active;              /* 0x00D0570C */
    int32_t *selected_transport;          /* 0x00D05700 */
    int32_t *transport_active;            /* 0x00D05708 */
} PharaohCitySelectionContext;

/* Complete0040B630/0040B6D0/0040B790. Borrow actual pools and shared fields.
   Native IDs/list/cell domains required; no invented bounds/cycle guards. */
uint32_t pharaoh_city_select_legion(const PharaohCitySelectionContext *);
uint32_t pharaoh_city_select_warship_live(const PharaohCitySelectionContext *);
uint32_t pharaoh_city_select_transport_live(const PharaohCitySelectionContext *);
#endif
