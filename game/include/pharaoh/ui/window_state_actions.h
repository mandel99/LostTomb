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
    int32_t focused_formation;           /* 0x007056C8, focused overlay row */
    int32_t focused_walker;              /* 0x007056C4, focused submenu row */
    int32_t current_tick;                /* 0x00E92E0C */
    int32_t last_focus_tick;             /* 0x00605790 */
    /* The submenu id of each overlay row. */
    const int32_t *submenu_ids;          /* 0x00576180 */
    /* The submenu rows that 0x00405170 counts. */
    const int32_t (*submenu_rows)[30];   /* 0x005CF75C */
    int32_t submenu_index;               /* 0x007056D0 */
    int32_t submenu_open;                /* 0x007056DC, open submenu id or 0 */
    int32_t submenu_count;               /* 0x007056D8 */
} PharaohOverlaySubmenuState;

typedef struct PharaohTransportShipButtonState {
    PharaohWalkerQueryRecord *walkers;       /* 0x00BCD5F8 */
    const int32_t *transport_id;             /* 0x00EADCC8 */
    const volatile uint8_t *input_locked;    /* 0x00E38E60 */
    const volatile uint32_t *button_parameter; /* 0x00D3B198 */
    volatile uint32_t *selected_transport_id; /* 0x00D05700 */
    volatile uint32_t *selected_transport_active; /* 0x00D05708 */
    uint8_t *current_window;                 /* 0x00E38DDA */
    uint8_t *redraw_requested;               /* 0x00E38DCA */
    void *callback_context;
    void (*assign_building)(void *context, int32_t walker_id); /* 0x004A45D0 */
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
    uint8_t current_window, uint32_t *button_parameter, uint32_t editor_mode,
    int32_t *game_speed, uint8_t *redraw_requested);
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
/* Button 0x00D3B198, item count 0x00F53E6C, the current player's first
   visible row +0x4834 (0x00EA60A4), redraw 0x00E38DCA (0x0040C760). */
void pharaoh_trade_advisor_scroll(uint32_t button_parameter,
    int32_t item_count, int32_t *first_visible, uint8_t *redraw_requested);

/* Labor advisor category records: player +0x2B3C (EA43AC), nine 20-byte
   records whose first DWORD is the priority (0 none, 1..9). */
enum { PHARAOH_LABOR_CATEGORIES = 9, PHARAOH_LABOR_CATEGORY_STRIDE = 5 };
/* Complete 0x0040A6C0: select the category (605988), count the priorities in
   use into the popup's button limit (605984) and open window 0x2A. */
void pharaoh_labor_advisor_open_priority(const int32_t *category_records,
    int32_t button_parameter, int32_t *selected_category, int32_t *priority_limit,
    uint8_t *current_window, uint8_t *redraw_requested);
/* Complete 0x0040A1D0: parameter 1 lowers, 0 raises the wage rate (player
   +0x2C08, EA4478), clamped to 0..100, then the three finance refreshes
   0x0045A8C0, 0x0045A990 and 0x0045A7B0 run and a redraw is requested. */
typedef struct PharaohLaborActionOperations {
    void *user_data;
    void (*estimate_wages)(void *);   /* 0x0045A8C0 */
    void (*finance_totals)(void *);   /* 0x0045A990 */
    void (*finance_tribute)(void *);  /* 0x0045A7B0 */
    void (*allocate_categories)(void *); /* 0x00459400 */
    void (*rebuild_shares)(void *);   /* 0x004595A0 */
    void (*assign_buildings)(void *); /* 0x00459670 */
    void (*no_operation)(void *);     /* 0x0051F780, called twice before assign */
} PharaohLaborActionOperations;
void pharaoh_labor_advisor_change_wages(int32_t button_parameter, int32_t *wage_rate,
    const PharaohLaborActionOperations *operations, uint8_t *redraw_requested);
/* Complete 0x0040A260: tax rate (player +0x08) down for parameter 1, up for 0,
   clamped 0..25, then 0x00459D20 (estimate_taxes), 0x0045A990 and 0x0045A7B0. */
void pharaoh_finance_advisor_change_tax(int32_t button_parameter, int32_t *tax_rate,
    void (*estimate_taxes)(void *), const PharaohLaborActionOperations *operations,
    uint8_t *redraw_requested);
/* Complete 0x0040A730: set the selected category's priority to the button
   parameter, reorder the nine categories in the 605768 scratch order (nine
   bubble passes) and renumber the used priorities 1..n, then reallocate the
   labor (0x00459400, 0x004595A0, two no-op 0x0051F780 calls, 0x00459670).
   Window 7 and a redraw are requested first, even when nothing changes. */
void pharaoh_labor_advisor_set_priority(int32_t *category_records,
    int32_t button_parameter, int32_t selected_category, int32_t order[9],
    const PharaohLaborActionOperations *operations, uint8_t *current_window,
    uint8_t *redraw_requested);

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
    const uint8_t *left_pressed;      /* 0x00E38E03 */
    const int32_t *hovered_header;    /* 0x007056A8, not an item count */
    uint8_t *current_window;          /* 0x00E38DDA */
    uint8_t *flag_de0;                /* 0x00E38DE0 */
    uint8_t *flag_de1;                /* 0x00E38DE1 */
    uint8_t *redraw_requested;        /* 0x00E38DCA */
    uint32_t *return_window;          /* 0x00705728 */
    uint32_t *selected_header;        /* 0x00705730 */
    uint32_t *hovered_item;           /* 0x0070572C */
    const struct PharaohMenuBarFocusRecord **active_header; /* 0x00705724 */
    int32_t *refresh_mode;            /* 0x00F53F74 */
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
    uint8_t current_window;   /* 0x00E38DDA */
    /* 0x004264E9 stores the zero-extended window; the buttons read its low byte. */
    uint32_t previous_window; /* 0x0070570C */
    int32_t origin_x;         /* 0x00E38DA8, left edge of the 640x480 area */
    int32_t origin_y;         /* 0x00E38DA4 */
    int32_t popup_x;          /* 0x00705718 */
    int32_t popup_y;          /* 0x00705714 */
    uint8_t popup_flag;       /* 0x00D3B439, 1 after the accept button */
    /* The native callback 0x00705704; a relocated callback takes the
       context form below instead. */
    void (*callback)(void);
    void (*context_callback)(const void *);
    uint32_t key;             /* 0x00705710 */
    uint32_t mode;            /* 0x00705708 */
    uint8_t redraw_requested; /* 0x00E38DCA */
    uint8_t callback_uses_context;
    const void *callback_context;
} PharaohPopupWindowState;

/* The popup's native callback, stored at 0x00705704. */
typedef void (*PharaohPopupCallback)(void);
void pharaoh_popup_window_open(PharaohPopupWindowState *state,
    uint32_t key, PharaohPopupCallback callback, uint32_t mode);
/* Relocated callbacks borrow persistent scene state. The union still holds
 * the actual callable procedure, never an original-code token or stub. */
void pharaoh_popup_window_open_context(PharaohPopupWindowState *,uint32_t key,
    void (*callback)(const void *),const void *context,uint32_t mode);
void pharaoh_popup_window_invoke_callback(const PharaohPopupWindowState *);
/* Popup buttons 0x005C8168: accept 0x00426590 and cancel 0x004265B0 set the
   flag D3B439, call the callback 705704 and return to the window 70570C. */
void PopUpValidationConfirm(PharaohPopupWindowState *);
void PopUpValidationCancel(PharaohPopupWindowState *);

/* Request page dialogs (windows 0x2C salary, 0x2D donate, 0x2E gift). Offsets are
   into the current player's 0x49D8 record (native EA1870 bank). */
typedef struct PharaohRequestDialogContext {
    uint8_t *player;           /* EA1870 + current*0x49D8 */
    int32_t *kingdom_rating;   /* rating changed by native 004E96C0 */
    uint8_t *current_window;   /* 0x00E38DDA */
    uint8_t *redraw_requested; /* 0x00E38DCA */
    int32_t button_parameter;  /* D3B198 */
    const int32_t *rate_values; /* 0x005D0320, 11 DWORDs */
    void *user_data;
    void (*finance_totals)(void *);   /* 0x0045A990 */
    void (*finance_tribute)(void *);  /* 0x0045A7B0 */
    void (*estimate_salary)(void *);  /* 0x0045A970 */
    void (*kingdom_explanation)(void *); /* 0x0046EC70 */
    void (*title_panel)(void *);      /* 0x004CF1F0 with F53F0C/08 = E38DA8/A4; NULL skips */
} PharaohRequestDialogContext;
void pharaoh_request_open_donate(const PharaohRequestDialogContext *);   /* 0x0040AD00 */
void pharaoh_request_open_salary(const PharaohRequestDialogContext *);   /* 0x0040AD30 */
void pharaoh_request_open_gift(const PharaohRequestDialogContext *);     /* 0x0040AD90 */
void pharaoh_request_salary_back(const PharaohRequestDialogContext *);   /* 0x0040AF00 */
void pharaoh_request_set_salary(const PharaohRequestDialogContext *);    /* 0x0040AF30 */
void pharaoh_request_donate(const PharaohRequestDialogContext *);        /* 0x0040AF90 */
void pharaoh_request_donation_amount(const PharaohRequestDialogContext *); /* 0x0040AFF0 */
void pharaoh_request_donation_step(const PharaohRequestDialogContext *); /* 0x0040B0B0 */
void pharaoh_request_select_gift(const PharaohRequestDialogContext *);   /* 0x0040B140 */
void pharaoh_request_send_gift(const PharaohRequestDialogContext *);     /* 0x0040B1C0 */
void pharaoh_request_apply_gift(const PharaohRequestDialogContext *);    /* 0x0046EDD0 */
void pharaoh_request_dialog_back(const PharaohRequestDialogContext *);   /* 0x00559E00 */

/* Festival dialog 0x2B/0x52 actions over the live player record. */
typedef struct PharaohFestivalDialogContext {
    uint8_t *player;             /* EA1870 + current*0x49D8 */
    int32_t current_player;      /* EAAC28 */
    const int16_t *gods_enabled; /* 0x007848E2, 5 WORDs */
    int32_t *festival_cost_step; /* 0x00775678 */
    uint8_t *current_window;     /* 0x00E38DDA */
    uint8_t *redraw_requested;   /* 0x00E38DCA */
    int32_t button_parameter;    /* D3B198 */
    int32_t secondary_parameter; /* D3B194 */
    void *user_data;
    /* 0x0045B4D0 (player, resource, amount); NULL skips the beer withdrawal. */
    void (*withdraw_city)(void *, int32_t player, int32_t resource, int32_t amount);
} PharaohFestivalDialogContext;
/* Monument advisor go-to (0x0040CF20). The progress callees of the
   class-object monuments run as thiscall on their fixed native object. */
typedef struct PharaohMonumentGotoContext {
    const uint8_t *player;      /* EA1870 + current*0x49D8 */
    int32_t button_parameter;   /* D3B198 */
    const uint8_t *buildings;   /* 0x007999D8, 0x108-byte records */
    uint8_t *current_window;    /* 0x00E38DDA */
    uint8_t *redraw_requested;  /* 0x00E38DCA */
    void *user_data;
    void (*pyramid_report)(void *, int32_t building, uint8_t *report);   /* 0x004F1310 */
    int32_t (*sun_temple_progress)(void *, int32_t building, int32_t z); /* 0x00542AD0 */
    int32_t (*library_progress)(void *, int32_t building, int32_t z);    /* 0x0040D940 */
    int32_t (*caesareum_progress)(void *, int32_t building, int32_t z);  /* 0x00417050 */
    int32_t (*lighthouse_progress)(void *, int32_t building, int32_t z); /* 0x004E6710 */
    int32_t (*mausoleum_progress)(void *, int32_t building, int32_t z);  /* 0x004DF040 */
    int32_t (*small_tomb_progress)(void *, int32_t building, int32_t z); /* 0x00545740 */
    int32_t (*medium_tomb_progress)(void *, int32_t building, int32_t z); /* 0x00558BE0 */
    int32_t (*large_tomb_progress)(void *, int32_t building, int32_t z); /* 0x00555E80 */
    int32_t (*grand_tomb_progress)(void *, int32_t building, int32_t z); /* 0x0054F470 */
    int32_t (*abu_simbel_progress)(void *, int32_t building, int32_t z); /* 0x00401540 */
    void (*focus_tile)(void *, int32_t grid_offset);                     /* 0x00430CD0 */
} PharaohMonumentGotoContext;
void pharaoh_monument_advisor_goto(const PharaohMonumentGotoContext *); /* 0x0040CF20 */

/* Player record buttons: player is EA1870 + current*0x49D8. */
void pharaoh_ratings_advisor_select(uint8_t *player, int32_t button_parameter,
    uint8_t *redraw_requested); /* 0x0040ACE0 */
void pharaoh_resource_advisor_toggle_filter(uint8_t *player,
    uint8_t *redraw_requested); /* 0x00559860 */
void pharaoh_festival_select_god(const PharaohFestivalDialogContext *);  /* 0x0040AC50 */
void pharaoh_festival_select_size(const PharaohFestivalDialogContext *); /* 0x0040AC80 */
void pharaoh_festival_hold(const PharaohFestivalDialogContext *);        /* 0x0040AB00 */
void pharaoh_festival_back(const PharaohFestivalDialogContext *);        /* 0x0040AAE0 */

/* Resource settings window 0x28 actions (resource 60598C) over the live player record. */
typedef struct PharaohResourceSettingsActionContext {
    uint8_t *player;               /* EA1870 + current*0x49D8 */
    int32_t resource;              /* 60598C */
    int32_t button_parameter;      /* D3B198 */
    const int32_t *industry_total; /* 0x0078D6DC */
    const int32_t *export_keep;    /* 0x00775810 */
    uint8_t *redraw_requested;     /* 0x00E38DCA */
    void *user_data;
    uint32_t (*can_import)(void *, int32_t);       /* 0x00443950 */
    uint32_t (*potential_import)(void *, int32_t); /* 0x004439C0 */
    uint32_t (*can_export)(void *, int32_t);       /* 0x00443B20 */
    uint32_t (*potential_export)(void *, int32_t); /* 0x00443A20 */
    void (*export_keep_update)(void *);            /* 0x00443330 */
    /* The trade warning: group 5 title and body texts, then a message box. */
    void (*select_text)(void *, int32_t group, int32_t entry);           /* 0x004CC110 */
    void (*select_text_secondary)(void *, int32_t group, int32_t entry); /* 0x004CC160 */
    int32_t (*message_box)(void *, const char *title, const char *body, uint32_t type); /* 0x00538CD0 */
    const char **current_text;   /* 0x00E20768 */
    const char **secondary_text; /* 0x00E20764 */
} PharaohResourceSettingsActionContext;
void pharaoh_resource_settings_toggle_industry(const PharaohResourceSettingsActionContext *); /* 0x005598A0 */
void pharaoh_resource_settings_import(const PharaohResourceSettingsActionContext *);  /* 0x00559A60 */
void pharaoh_resource_settings_export(const PharaohResourceSettingsActionContext *);  /* 0x00559B50 */
void pharaoh_resource_settings_amount(const PharaohResourceSettingsActionContext *);  /* 0x00559CD0 */
void pharaoh_resource_settings_stockpile(const PharaohResourceSettingsActionContext *); /* 0x00559D70 */
void pharaoh_resource_settings_cycle_trade(const PharaohResourceSettingsActionContext *); /* 0x005598F0 */

/* Resource advisor row click 0x00559820 and the settings window's return to
   the city 0x00559890. */
typedef struct PharaohResourceSelectContext {
    const uint8_t *player;         /* EA1870 + current*0x49D8; list scroll at +0x4834 */
    int32_t button_parameter;      /* 0x00D3B198 */
    const int32_t *resource_list;  /* 0x00F53E6C: count, then the listed resources */
    int32_t *resource;             /* 0x0060598C */
    uint8_t *current_window;       /* 0x00E38DDA */
    uint8_t *redraw_requested;     /* 0x00E38DCA */
    void *user_data;
    uint32_t (*trade_status_update)(void *, int32_t); /* 0x005599C0 */
    void (*enter_city)(void *);                       /* 0x00409FA0 */
} PharaohResourceSelectContext;
void pharaoh_resource_advisor_select(const PharaohResourceSelectContext *); /* 0x00559820 */
void pharaoh_resource_settings_return(const PharaohResourceSelectContext *); /* 0x00559890 */

#endif
