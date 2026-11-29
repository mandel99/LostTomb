#ifndef PHARAOH_UI_WINDOW_STATE_ACTIONS_H
#define PHARAOH_UI_WINDOW_STATE_ACTIONS_H

#include <stdint.h>
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohCityShipSelectionState {
    uint8_t current_window;
    int32_t editor_construction_tool;
    int32_t selected_grid;
    int32_t cursor_x;
    int32_t cursor_y;
    int32_t grid_start;
    const int32_t *direction_deltas;
    const int16_t *walker_heads;
    PharaohWalkerQueryRecord *walkers;
    int32_t selected_warship_id;
    int32_t selected_warship_active;
    int32_t selected_transport_id;
    int32_t selected_transport_active;
    uint8_t redraw_requested;
} PharaohCityShipSelectionState;

typedef struct PharaohOverlaySubmenuState {
    int32_t focused_formation;
    int32_t focused_walker;
    int32_t current_tick;
    int32_t last_focus_tick;
    const int32_t *const *submenu_tables;
    int32_t submenu_index;
    const int32_t *submenu_open;
    int32_t submenu_count;
} PharaohOverlaySubmenuState;

typedef struct PharaohTransportShipButtonState {
    PharaohWalkerQueryRecord *walkers;
    int32_t transport_id;
    uint8_t input_locked;
    uint32_t button_parameter;
    int32_t selected_transport_id;
    int32_t selected_transport_active;
    uint8_t current_window;
    uint8_t redraw_requested;
    void *callback_context;
    void (*assign_building)(void *context, int32_t walker_id);
} PharaohTransportShipButtonState;

void pharaoh_editor_menu_exit(
    uint8_t *current_window, uint8_t *redraw_requested);
void pharaoh_building_info_show_orders(
    int32_t *orders_active, uint8_t *redraw_requested);
void pharaoh_window_cheat_input_show(int32_t *return_pressed,
    uint32_t *return_window, uint8_t *current_window);
void pharaoh_city_ratings_store_culture_lowest(
    int32_t *culture_explanation, int32_t culture_lowest);
void pharaoh_event_editor_back(uint8_t return_window,
    uint8_t *current_window, uint8_t *redraw_requested);
void pharaoh_game_undo_finish_build(uint32_t placement_cursor,
    uint32_t *undo_cursor, int32_t *undo_ticks,
    int32_t *undo_ready, uint8_t *redraw_requested);
void pharaoh_tooltip_invalidate(int32_t current_tick,
    int32_t *tooltip_id, int32_t *tooltip_tick);
void pharaoh_build_sidebar_hover_update(int32_t mouse_x, int32_t mouse_y,
    int32_t left, int32_t top, int32_t right, int32_t bottom,
    int32_t *hovered);
void pharaoh_window_advisors_draw_foreground(
    int32_t *foreground_state, uint8_t *redraw_requested);
void pharaoh_settings_change_game_speed(uint32_t button_parameter,
    uint32_t editor_mode, int32_t *game_speed,
    uint8_t *redraw_requested);
void pharaoh_hotkey_change_game_speed(uint32_t down,
    uint8_t current_window, uint32_t editor_mode, int32_t *game_speed,
    uint8_t *redraw_requested);
uint32_t pharaoh_city_select_warship(
    PharaohCityShipSelectionState *state);
uint32_t pharaoh_city_select_transport(
    PharaohCityShipSelectionState *state);
uint32_t pharaoh_overlay_menu_handle_submenu(
    PharaohOverlaySubmenuState *state);
void pharaoh_transport_ship_button(PharaohTransportShipButtonState *state);
void pharaoh_transport_ship_return_button(
    PharaohTransportShipButtonState *state,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int16_t *slot_walkers, int32_t selected_walker_id,
    PharaohBuildingTileResolver resolve_tile, void *resolve_context);
void pharaoh_top_menu_hover_index(int32_t mouse_x, int32_t mouse_y,
    const int32_t left_edges[3], int32_t *hovered);
void pharaoh_trade_advisor_scroll(uint32_t button_parameter,
    int32_t item_count, int32_t *first_visible, uint8_t *redraw_requested);

typedef struct PharaohMapSampleState {
    uint8_t current_window;
    int32_t view_x;
    int32_t view_y;
    int32_t map_base_x;
    int32_t map_base_y;
    const int32_t *map_values;
    int32_t sampled_values[10];
} PharaohMapSampleState;

void pharaoh_window_sample_map_value(
    PharaohMapSampleState *state, int32_t sample_index);

struct PharaohMenuBarFocusRecord;
typedef struct PharaohMenuBarState {
    const uint8_t *left_pressed; /* E38E03 */
    const int32_t *hovered_header; /* 7056A8; not an item count */
    uint8_t *current_window,*flag_de0,*flag_de1,*redraw_requested;
    uint32_t *return_window,*selected_header,*hovered_item;
    const struct PharaohMenuBarFocusRecord **active_header;
    int32_t *refresh_mode;
} PharaohMenuBarState;

/* Complete native00426030/6090/60D0. Supply a relocated backing catalogue
 * including the opaque preceding16 bytes: native index0 stores headers-1.
 * Pointer offset uses the original DWORD multiply. Native direct producers
 * keep selected_header0..count; resulting C references must be in that backing.
 * The active header is a relocated C pointer, never a native integer VA. */
int32_t pharaoh_menu_bar_select(const PharaohMenuBarState *,
    const struct PharaohMenuBarFocusRecord *headers);
void pharaoh_menu_bar_close(const PharaohMenuBarState *);
void pharaoh_menu_bar_clear(const PharaohMenuBarState *);

typedef struct PharaohPopupWindowState {
    uint8_t current_window;
    uint8_t previous_window;
    int32_t mouse_x;
    int32_t mouse_y;
    int32_t popup_x;
    int32_t popup_y;
    uint8_t popup_flag;
    union {
        void (*callback)(void);
        void (*context_callback)(const void *);
    };
    uint32_t key;
    uint32_t mode;
    uint8_t redraw_requested;
    uint8_t callback_uses_context;
    const void *callback_context;
} PharaohPopupWindowState;

void pharaoh_popup_window_open(PharaohPopupWindowState *state,
    uint32_t key, void (*callback)(void), uint32_t mode);
/* Relocated callbacks borrow persistent scene state. The union still holds
 * the actual callable procedure, never an original-code token or stub. */
void pharaoh_popup_window_open_context(PharaohPopupWindowState *,uint32_t key,
    void (*callback)(const void *),const void *context,uint32_t mode);
void pharaoh_popup_window_invoke_callback(const PharaohPopupWindowState *);

#endif
