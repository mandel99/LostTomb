#ifndef PHARAOH_UI_CITY_INGAME_DISPATCH_H
#define PHARAOH_UI_CITY_INGAME_DISPATCH_H

#include "pharaoh/ui/build_menu.h"
#include "pharaoh/ui/city_input_actions.h"
#include "pharaoh/ui/city_map_input.h"
#include "pharaoh/ui/construction_finish.h"
#include "pharaoh/ui/menu_dropdown_input.h"
#include "pharaoh/ui/advisor_open.h"
#include "pharaoh/building/construction_preview.h"
#include "pharaoh/monuments/image_updates.h"
#include "pharaoh/runtime/camera_scroll.h"
#include "pharaoh/runtime/sound_effect_request.h"
#include "pharaoh/scenario/tutorial_messages.h"

typedef struct PharaohCityBuildPopupSize {
    int32_t y_offset, width;
} PharaohCityBuildPopupSize;

/* Rows covered by the popup geometry table (native 5CF63C, entries 0..24). */
#define PHARAOH_BUILD_POPUP_ROWS 31

/* Every pointer borrows its actual scene owner. In particular menu's selected
   category, construction's tool/window/drag fields, and the table's button
   parameter must be shared with the image/generic action adapters. */
typedef struct PharaohCityBuildSelectionContext {
    PharaohBuildMenuContext *menu;
    const PharaohConstructionInputContext *construction;
    PharaohConstructionRequirements *requirements;
    PharaohConstructionTerrainRule *terrain_rule;
    uint32_t *button_parameter; /* 0x00D3B198 */
    const PharaohCityBuildPopupSize *popup_sizes; /* 0x005CF63C, indexed by count */
    int32_t *popup_count, *popup_y_offset, *popup_width; /* 0x007056F0/E8/E4 */
    const int32_t *houses_frozen; /* 0x00978D70, PharaohHousesFrozen */
    const int32_t *current_tick, *orientation; /* 0x00E92E0C/BCA2E0 */
    uint32_t *selection_tick, *variation; /* 0x00BC9710/14 */
    uint32_t *selected_cell, *anchor_cell; /* 0x00BCA300/BCA2C4 */
    uint8_t *selection_locked; /* 0x00605A5C */
    int32_t *editor_category, *editor_brush_size, *editor_entry_point; /* 0x00605A30/34/2C */
    int32_t *editor_invasion_point, *editor_special_point; /* 0x00605A28/24 */
    int32_t *editor_river_point, *editor_other_point; /* 0x00605A1C/20 */
    int16_t *editor_animal; /* 0x00784B94 */
    int32_t *obelisk_size, *pyramid_choice; /* 0x005E6970/576144 */
    const int16_t *goal_definition_ids; /* 0x00784DE0; choice is one based */
    PharaohConstructionCommitCity *cities;
    const PharaohSpriteLibraryLoadContext *sprite_libraries;
    const char *const (*sphinx_stage_library_names)[3];
    const char *sphinx_fixed_library_name;
} PharaohCityBuildSelectionContext;

/* Complete ordinary C owners of native 403D70,403F10,405200. The two scalar
   dimensions retain the native table order; no geometry is invented here.
   Native producers supply categories 0..37 and previous rows -1..29. */
void pharaoh_city_sidebar_build_click(const PharaohCityBuildSelectionContext *);
int32_t pharaoh_city_build_menu_next_item(PharaohBuildMenuContext *,
    int32_t category, int32_t previous);
void pharaoh_city_build_menu_set_type(const PharaohCityBuildSelectionContext *);

typedef struct PharaohCityBuildMenuInputContext {
    const PharaohCityBuildSelectionContext *selection;
    const int32_t *expanded_x, *collapsed_x, *sidebar_collapsed;
    const int32_t *label_width, *mouse_x, *mouse_y; /* 0x00E94DAC/E38E34/30 */
    const uint8_t *left_pressed;
    /* Geometry projected from the actual thirty native 28-byte rows. */
    const PharaohMenuRect *rectangles;
    PharaohGenericButtonFocusState *focus;
    int32_t *focused_button; /* 0x007056C8 */
} PharaohCityBuildMenuInputContext;

/* Complete native 403E00. Selection and return value are one based, while
   next_item returns the native zero-based enabled row. */
uint32_t pharaoh_city_build_menu_handle_input(
    const PharaohCityBuildMenuInputContext *);

typedef struct PharaohCitySidebarActionContext {
    uint8_t *current_window, *redraw; /* 0x00E38DDA, 0x00E38DCA */
    int32_t *slide_step; /* 0x00F53F7C */
    PharaohCityViewContext *view;
    PharaohSoundEffectRequestState *sound;
    const PharaohDigitalSoundDeviceContext *sound_device;
    int32_t *popup_count, *popup_y_offset, *popup_width; /* 0x007056F0, 0x007056E8, 0x007056E4 */
    int32_t *native_7056e0; /* 0x007056E0 */
    int32_t *overlay_submenu_open; /* 0x007056DC, open submenu id */
    int32_t *overlay_submenu_count; /* 0x007056D8 */
    int32_t *native_7056d4, *overlay_submenu_index, *native_7056cc; /* 0x007056D4, 0x007056D0, 0x007056CC */
} PharaohCitySidebarActionContext;

/* Complete 409D10/409D40. Collapse uses actual viewport, clamp and digital
   sound C children; the original extra47D350 argument is unused. */
void pharaoh_city_sidebar_collapse(const PharaohCitySidebarActionContext *);
void pharaoh_city_overlay_menu_open(const PharaohCitySidebarActionContext *);

/* Complete 407320: the real image/generic adapter must publish the selected
   row's secondary DWORD D3B194 before calling this concrete help action. */
void pharaoh_city_button_message_help(const PharaohCityMessageQueueContext *,
    const uint32_t *secondary_parameter, uint8_t *redraw);

typedef struct PharaohCityOverlayRefreshContext {
    const int32_t *highest_building_id; /* 0x0078D790 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    /* Native receivers in this order. */
    PharaohMonumentImageContext *tombs[4]; /* 0x006F9320, 0x006F5648, 0x006DE9E0, 0x006E9188 */
} PharaohCityOverlayRefreshContext;

/* Complete native 547A60. It intentionally tests type without a state gate. */
void pharaoh_city_refresh_tomb_overlay(const PharaohCityOverlayRefreshContext *);

/* The overlay menu (window 8). Native 0x005CF734: the overlay (and label
   entry) of each of the ten rows; 0x005CF75C: thirty per submenu id 0..5;
   0x00576180: the submenu id of the focused row 1..10 (entry 0 is unused). */
extern const int32_t pharaoh_overlay_menu_rows[10];
extern const int32_t pharaoh_overlay_menu_submenus[6][30];
extern const int32_t pharaoh_overlay_menu_row_submenu[11];
typedef struct PharaohOverlayMenuSelectContext {
    const int32_t *button_parameter; /* 0x00D3B198 */
    const int32_t *submenu; /* 0x007056DC, the submenu id */
    int32_t *overlay, *previous_overlay; /* 0x00E94E0C, 0x00E94E10 */
    uint8_t *current_window, *redraw; /* 0x00E38DDA, 0x00E38DCA */
    const PharaohCityOverlayRefreshContext *refresh; /* 0x00547A60; NULL skips it */
} PharaohOverlayMenuSelectContext;
void pharaoh_overlay_menu_select_row(const PharaohOverlayMenuSelectContext *); /* 0x00409DA0 */
void pharaoh_overlay_menu_select_submenu_row(const PharaohOverlayMenuSelectContext *); /* 0x00409E00 */

typedef struct PharaohCityHotkeyContext {
    uint8_t *current_window, *redraw; /* 0x00E38DDA, 0x00E38DCA */
    const uint32_t *message_return_window; /* 0x00D3A6C4 */
    int32_t *overlay, *previous_overlay; /* 0x00E94E0C, 0x00E94E10 */
    const PharaohCityOverlayRefreshContext *overlay_refresh;
    uint32_t *button_parameter; /* 0x00D3B198 */
    const PharaohAdvisorOpenContext *advisors;
    const int32_t *bookmarks; /* 0x00E94DDC, ten DWORDs, five pairs */
    PharaohCityViewContext *view;
    int32_t *focus_x, *focus_y; /* 0x00D3B4E4, 0x00D3B4E0 */
} PharaohCityHotkeyContext;

void pharaoh_city_hotkey_toggle_overlay(const PharaohCityHotkeyContext *,
    int32_t overlay); /* 4168E0 */
PharaohPercentageScaleStatus pharaoh_city_hotkey_show_advisor(
    const PharaohCityHotkeyContext *, uint32_t advisor); /* 416990 */
void pharaoh_city_hotkey_go_to_bookmark(const PharaohCityHotkeyContext *,
    int32_t bookmark); /* 416AC0 */

typedef enum PharaohCityIngameDisposition {
    PHARAOH_CITY_INPUT_HANDLED,
    PHARAOH_CITY_INPUT_OTHER_WINDOW,
    PHARAOH_CITY_INPUT_OPEN_BUILDING_INFO,
    PHARAOH_CITY_INPUT_EDITOR_DISPATCH_REQUIRED,
    PHARAOH_CITY_INPUT_EDITOR_PAINT_REQUIRED,
    PHARAOH_CITY_INPUT_ARITHMETIC_FAULT,
    /* A map-input member has no host owner yet: the dispatcher skipped it and
       the caller must run its legacy navigation path. */
    PHARAOH_CITY_INPUT_UNBOUND_SKIPPED
} PharaohCityIngameDisposition;

typedef struct PharaohCityIngameResult {
    PharaohCityIngameDisposition disposition;
    PharaohPercentageScaleStatus arithmetic_status;
} PharaohCityIngameResult;

typedef struct PharaohCityConstructionDragContext {
    const PharaohConstructionInputContext *input;
    const uint32_t *selected_cell;
    const int32_t *map_x, *map_y, *editor_active;
    const uint8_t *placement_locked;
    uint32_t *fallback_cell;
    const PharaohConstructionPreviewContext *preview;
} PharaohCityConstructionDragContext;

/* Native 405D90 in-game path and editor tools 5,88,89,93. The remaining
   editor path requires unmigrated native 478440 and returns that exact gap;
   it is not a complete owner of the entire native entrypoint. */
PharaohCityIngameResult pharaoh_city_construction_drag(
    const PharaohCityConstructionDragContext *);

typedef struct PharaohCityIngameFrame {
    const int32_t *mouse_x, *mouse_y; /* 0x00E38E34/30 */
    const uint8_t *left_pressed, *left_down, *left_released; /* 0x00E38E03/00/04 */
    const uint8_t *right_pressed, *right_released; /* 0x00E38DF7/E38DF8 */
} PharaohCityIngameFrame;

typedef struct PharaohCityInputImageTable {
    PharaohImageButtonRecord *records;
    /* Actual trigger after the counted records; never the hovered trigger. */
    const int16_t *trailing_trigger;
} PharaohCityInputImageTable;

typedef struct PharaohCityIngameButtonTables {
    PharaohCityInputImageTable expanded_extra, expanded_build, expanded_top;
    PharaohCityInputImageTable collapsed_expand, collapsed_build;
    PharaohCityInputImageTable editor_full, editor_preview;
    PharaohGenericButton *problem;
} PharaohCityIngameButtonTables;

typedef struct PharaohCityIngameDispatchContext {
    const PharaohCityIngameFrame *frame;
    uint8_t *current_window, *redraw, *ui_redraw;
    int32_t *keyboard_field, *image_focus, *arrow_focus, *menu_focus; /* 0x00E20990/7056B8/B0/A8 */
    int32_t *ui_mouse_x, *ui_mouse_y; /* 0x00E38E2C/28; shared hit-coordinate owners */
    int32_t *mouse_drag_state, *city_transient; /* 0x00E38E14/E94E14 */
    const int32_t *editor_active, *sidebar_collapsed;
    const int32_t *expanded_x, *collapsed_x, *editor_map_preview;
    const PharaohMenuBarFocusRecord *game_headers, *editor_headers;
    const PharaohMenuBarState *menu_bar;
    const PharaohMenuDropdownInputContext *dropdown;
    const PharaohTutorialMissionMessagesContext *tutorial;
    const PharaohCameraScrollInput *scroll_input;
    const PharaohCameraScrollContext *scroll;
    const PharaohMinimapClickContext *minimap;
    int32_t *minimap_hover; /* 0x007056A0; same storage as minimap->hovered */
    const PharaohCityRotateInputContext *rotate;
    const int32_t *top_info_left_edges; /* 0x00F53DBC, native order */
    int32_t *top_info_focus; /* 0x0070569C */
    const PharaohCityMessageQueueContext *messages;
    PharaohImageButtonInputState *image_input;
    PharaohGenericButtonInputState *generic_input;
    PharaohButtonHitState *tooltip;
    const PharaohCityIngameButtonTables *buttons;
    const PharaohCityBuildMenuInputContext *build_menu;
    const PharaohCityMapInputContext *map;
    const PharaohCitySelectionContext *selection;
    const PharaohConstructionInputContext *construction;
    const PharaohCityConstructionDragContext *drag;
    const PharaohConstructionFinishContext *finish;
    uint32_t *construction_place_ok; /* 0x00605994 */
} PharaohCityIngameDispatchContext;

/* Native 4D8310 common prefix and windows 1,3,6,18 only. Other windows are
   returned untouched. The City editor subbranch is explicitly unresolved.
   OPEN_BUILDING_INFO is the real final 4F7E50 call boundary, to be continued by
   the host's complete building-info owner, not an invented click behavior.

   The caller supplies full, native frame flags. Image input's misleadingly
   named right_pressed slot consumes native RIGHT RELEASE at E38DF8; the
   minimap's misleading left_down slot consumes LEFT PRESS at E38E03 and its
   right_went_down consumes the separate E38DF7 press slot. These mappings
   are performed here from frame pointers. Image
   input's redraw_requested aliases ui_redraw (E38DC9), not redraw (E38DCA).
   Image/generic actions share the real parameters/window fields, and the
   host adapters publish their selected parameters before invoking an action.
   Their callbacks must bind real C actions before this dispatcher is used;
   callback DWORD tokens are never invoked as process addresses. */
PharaohCityIngameResult pharaoh_city_ingame_dispatch(
    const PharaohCityIngameDispatchContext *);

#endif
