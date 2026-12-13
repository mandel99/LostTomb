#ifndef PHARAOH_PLATFORM_WINDOWS_CITY_UI_H
#define PHARAOH_PLATFORM_WINDOWS_CITY_UI_H
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/scenario/saved_scene_storage.h"
#include "pharaoh/ui/build_menu.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/runtime/camera_scroll.h"
#include "pharaoh/ui/sidebar_background.h"
#include "pharaoh/ui/city_map_input.h"
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/ui/bitmap_font.h"

struct PharaohWindowsStartupHost;
struct PharaohWindowsCityUi;
struct PharaohMissionScene;
struct PharaohRichTextState;
struct PharaohCityRenderContext;
struct PharaohPopupWindowState;
struct PharaohMessageDialogLiveCloseContext;
struct PharaohCityMessageQueueContext;
typedef struct PharaohWindowsCityUiScene {
    const PharaohSavedSceneStorage *saved;
    const PharaohCityViewContext *view;
    const PharaohBuildMenuContext *build_menu;
    const int32_t *overlay,*message_count,*problem_count;
    uint16_t *tint; /* actual mutable70E120, distinct from font color */
    struct PharaohMissionScene *scene;
    struct PharaohRichTextState *text_metrics; /* shared briefing/UI E207xx */
    int32_t *minimap_dirty; /* the simulation's 0x00F53FD0, or NULL without one */
    /* 0x0070E3E4/0x0070E3E0: the walker draw's selected-actor position. */
    const int32_t *selected_walker_x,*selected_walker_y;
    const uint8_t *game_paused;     /* 0x00E38E60, toggled by the P key */
    const uint8_t *royal_tomb_tool; /* 0x006DE514, the royal tomb placement tool */
} PharaohWindowsCityUiScene;
/* Actual locked frame and live scene inputs. The current scene adapter
 * supports the normal mission view and its overlays; the editor fails. */
int32_t pharaoh_windows_city_ui_begin_frame(struct PharaohWindowsStartupHost *,
    PharaohImageDrawContext *,const PharaohWindowsCityUiScene *,
    uint8_t *window_id,const int32_t *image_group_first);
void pharaoh_windows_city_ui_draw_foreground(struct PharaohWindowsStartupHost *);
/* Complete normal, nonmodal Window2 owner: Native51FD60 over the live city,
 * sidebar, image tables, viewport and startup-measured E39104 duration. */
uint8_t pharaoh_windows_city_ui_sidebar_slide(
    struct PharaohWindowsStartupHost *,struct PharaohCityRenderContext *);
void pharaoh_windows_city_ui_sidebar_slide_input(
    struct PharaohWindowsStartupHost *,int32_t mouse_x,int32_t mouse_y,
    const PharaohCameraScrollInput *,const PharaohCameraScrollContext *);
/* The live sidebar background owner, or 0 before the city UI is opened. */
int32_t pharaoh_windows_city_ui_sidebar(struct PharaohWindowsStartupHost *,
    const PharaohSidebarBackgroundState **state,
    const PharaohSidebarBackgroundOperations **operations);
void pharaoh_windows_city_ui_release(struct PharaohWindowsStartupHost *);
/* 0x00F53F78, the sidebar-collapsed cell; NULL before the city UI exists,
   whose zero start it then still has. */
const int32_t *pharaoh_windows_city_ui_collapsed_cell(struct PharaohWindowsStartupHost *);
/* 0x00775680, the minimap show-all byte F12 toggles; NULL before the city UI. */
uint8_t *pharaoh_windows_city_ui_show_all_cell(struct PharaohWindowsStartupHost *);
/* The building-info window state 0x00EADCB8 (orders shown 0x00EADCC0, the
   panel warship/transport/formation ids 0x00EADCC4/C8/CC, the panel kind
   0x00EADD50 and the shown building 0x00EADD6C); NULL before the city UI. */
struct PharaohBuildingInfoLiveState;
struct PharaohBuildingInfoLiveState *pharaoh_windows_city_ui_info_state(
    struct PharaohWindowsStartupHost *);
int32_t pharaoh_windows_city_ui_navigation(struct PharaohWindowsStartupHost *,
    int32_t mouse_x,int32_t mouse_y,uint8_t left_down,uint8_t right_went_down);
/* The minimap part of the navigation (0x00406190 and 0x004061E0 while the
   sidebar is expanded), as the unit command windows run it. Returns 1 when
   the minimap took the click. */
int32_t pharaoh_windows_city_ui_minimap_input(struct PharaohWindowsStartupHost *,
    int32_t mouse_x,int32_t mouse_y,uint8_t left_down,uint8_t right_went_down);
/* Native 4D8310 owner for windows 1,3,6. Returns 1 only when the dispatcher
   handled the frame. While any dispatcher member lacks a real host owner it
   returns 0 without calling the dispatcher, and the caller keeps the legacy
   navigation path. */
struct PharaohWindowsSimulation;
struct PharaohWindowsCityConstruction;
int32_t pharaoh_windows_city_ui_ingame_dispatch(struct PharaohWindowsStartupHost *,
    int32_t mouse_x,int32_t mouse_y,const PharaohCameraScrollInput *,
    const PharaohCameraScrollContext *,const PharaohCityMapInputContext *,
    int32_t *construction_place_ok,const struct PharaohWindowsSimulation *simulation,
    struct PharaohWindowsCityConstruction *construction);
/* Actual Native empty-terrain path; unsupported building/walker/action
 * providers are reported as unavailable, never replaced by success callbacks.
 * open returns-1 for an unavailable domain;0/1 are the actual initializer result. */
int32_t pharaoh_windows_city_ui_open_empty_terrain(struct PharaohWindowsStartupHost *,
    struct PharaohMissionScene *,struct PharaohWindowsSimulation *,
    struct PharaohWindowsCityConstruction *,const int32_t *tile_x,const int32_t *tile_y);
int32_t pharaoh_windows_city_ui_empty_info_input(struct PharaohWindowsStartupHost *);
int32_t pharaoh_windows_city_ui_draw_empty_info(struct PharaohWindowsStartupHost *,
    struct PharaohCityRenderContext *);
/* Fill the shared window draw operations (advisor and dialog pages) with the
   city UI's live owners. Returns 0 before the city UI exists. */
struct PharaohWindowDrawOperations;
int32_t pharaoh_windows_city_ui_bind_window_draw(struct PharaohWindowsStartupHost *host,
    struct PharaohWindowDrawOperations *operations);
/* Native 0x004E2720: the tutorial hint strip and the city warnings, drawn
   after the top bar and the sidebar. window is the native E38DDA. */
struct PharaohBriefingHintContext;
/* Native 0x00536710, the large animated label strip. */
void pharaoh_windows_city_ui_draw_large_label(struct PharaohWindowsStartupHost *host,int32_t id,
    int32_t x,int32_t y,int32_t width_blocks,int32_t type);
void pharaoh_windows_city_ui_draw_warnings(struct PharaohWindowsStartupHost *host,
    struct PharaohWindowsSimulation *simulation,const uint8_t *window,
    const struct PharaohBriefingHintContext *hint);
/* Native 0x004E2AB0 on the warnings the city frame bound (the P key). */
void pharaoh_windows_city_ui_clear_warnings(struct PharaohWindowsStartupHost *host);
/* The trade advisor scroll 0x0040C760 with the key's direction in the
   button parameter. */
void pharaoh_windows_city_ui_trade_advisor_scroll(struct PharaohWindowsStartupHost *host);
/* Runs a building-info action of the bound panel for the window keys. */
void pharaoh_windows_city_ui_run_info_action(struct PharaohWindowsStartupHost *host,
    uint32_t native_token);
/* Fill the draw owners of the popup window 0x3F (0x00425570/0x00425640): panel
   0x00536820, catalog text 0x004CCB30/0x004CCFD0, width 0x004CC6C0 and the image
   buttons 0x00425730. The caller supplies buttons_mouse (0x00425990). */
struct PharaohPopupMessageOperations;
int32_t pharaoh_windows_city_ui_bind_popup_message(struct PharaohWindowsStartupHost *host,
    struct PharaohPopupMessageOperations *operations);

/* Shared graph/image/text state for the population advisor's existing C
 * graph bodies. The caller owns the scene values and the stable number view. */
struct PharaohAdvisorGraphsLive;
struct PharaohBitmapTextCenteredNativeContext;
int32_t pharaoh_windows_city_ui_bind_advisor_graphs(struct PharaohWindowsStartupHost *host,
    struct PharaohAdvisorGraphsLive *graphs,
    struct PharaohBitmapTextCenteredNativeContext *number);
void pharaoh_windows_city_ui_draw_year(struct PharaohWindowsStartupHost *host,
    int32_t mode,int32_t year,int32_t x,int32_t y,int32_t font_id,uint16_t color);
struct PharaohRatingsAdvisorLive;
struct PharaohTabStripContext;
struct PharaohSpriteColumnContext;
int32_t pharaoh_windows_city_ui_bind_ratings_advisor(struct PharaohWindowsStartupHost *host,
    struct PharaohRatingsAdvisorLive *ratings,struct PharaohTabStripContext *tabs,
    struct PharaohSpriteColumnContext *columns);

/* Native 0x004CCC30 and 0x004D6160 over the city UI's text owners. */
void pharaoh_windows_city_ui_draw_amount(struct PharaohWindowsStartupHost *host,int32_t group,
    int32_t entry,int32_t value,int32_t x,int32_t y,int32_t font_id,uint16_t color);
/* World map (window 0x14) services: inset 0x004CD890, dash blink 0x004CD810,
   dashed rectangle 0x004CD710 and catalog entry width 0x004CC6C0. */
void pharaoh_windows_city_ui_draw_inset_rect(struct PharaohWindowsStartupHost *host,int32_t x,
    int32_t y,int32_t width,int32_t height);
void pharaoh_windows_city_ui_dash_blink(struct PharaohWindowsStartupHost *host);
void pharaoh_windows_city_ui_draw_dashed_rect(struct PharaohWindowsStartupHost *host,int32_t x,
    int32_t y,int32_t width,int32_t height);
int32_t pharaoh_windows_city_ui_entry_width(struct PharaohWindowsStartupHost *host,int32_t group,
    int32_t entry,int32_t font_id);
/* Window 0x26 (trade route opened) background 0x00525B90 for the city
   `*city_index` of the empire cities 0x0077DE00. */
struct PharaohEmpireCityRecord;
void pharaoh_windows_city_ui_draw_trade_route_opened(struct PharaohWindowsStartupHost *host,
    const struct PharaohEmpireCityRecord *cities,const int32_t *city_index);
struct PharaohCoverageAdvisorLive;
int32_t pharaoh_windows_city_ui_bind_coverage_advisor(struct PharaohWindowsStartupHost *host,
    struct PharaohCoverageAdvisorLive *advisor);
void pharaoh_windows_city_ui_draw_strip(struct PharaohWindowsStartupHost *host,int32_t x,
    int32_t y,int32_t count);
void pharaoh_windows_city_ui_draw_number_centered(struct PharaohWindowsStartupHost *host,
    int32_t value,char prefix,const char *suffix,int32_t x,int32_t y,int32_t width,
    int32_t font_id,uint16_t color);
void pharaoh_windows_city_ui_draw_multiline(struct PharaohWindowsStartupHost *host,int32_t group,
    int32_t entry,int32_t x,int32_t y,int32_t width,int32_t font_id,uint16_t color,
    int32_t origin_x,int32_t origin_y);
/* Overseers rows (0x0040A0E0) call this hook with the button parameter set. */
/* The building info buttons 0x0040AA50, 0x0040AD30 and 0x004E2360: the
   advisors' popup 0x004264D0, message dialog close 0x004C7F30, the message
   queue and the advisor panel origin 0x00F53F0C/0x00F53F08. */
void pharaoh_windows_city_ui_bind_info_dialogs(struct PharaohWindowsStartupHost *h,
    struct PharaohPopupWindowState *popup,const struct PharaohMessageDialogLiveCloseContext *dialog_close,
    const struct PharaohCityMessageQueueContext *messages,int32_t *panel_x,int32_t *panel_y);
void pharaoh_windows_city_ui_bind_advisor_hook(struct PharaohWindowsStartupHost *host,
    void (*open_advisor)(void *user_data),void *user_data);
/* The editor sidebar's Kingdom button 0x0040B590 enters the empire editor
   with these cells (NULL leaves it unbound). */
struct PharaohEditorCityRouteLiveContext;
void pharaoh_windows_city_ui_bind_editor_route(struct PharaohWindowsStartupHost *host,
    const struct PharaohEditorCityRouteLiveContext *route);
/* The editor windows' message popups 0x004264D0 (callback 0x0051F780, mode
   1) through the owner of the popup window; NULL leaves them logged. */
void pharaoh_windows_city_ui_bind_editor_popup(struct PharaohWindowsStartupHost *host,
    void (*open)(void *owner, int32_t message), void *owner);
/* The keypad keys of the window procedure while window 0x0E is open: a
   digit (0x004035A0 with the button parameter 0x00D3B198 set to it), Delete
   (0x00403770) and Return (0x004035F0). */
typedef enum PharaohWindowsKeypadKey {
    WindowsKeypadDigit, WindowsKeypadCancel, WindowsKeypadConfirm
} PharaohWindowsKeypadKey;
void pharaoh_windows_city_ui_editor_keypad_key(struct PharaohWindowsStartupHost *host,
    PharaohWindowsKeypadKey key);
/* The editor keypad's empire slot confirmation 0x00444270 (its mode 2). */
void pharaoh_windows_city_ui_bind_empire_load(struct PharaohWindowsStartupHost *host,
    void (*load)(void *owner, int32_t slot), void *owner);
/* The empire editor's resource rows over the city UI's list and warning:
   0x00442A40 checks object `index`'s rows (the warning opens window 0x47);
   the rows 0x00408610/0x00408840/0x00408920 open the resource list. */
void pharaoh_windows_city_ui_editor_validate_resources(struct PharaohWindowsStartupHost *host,
    int32_t index);
typedef enum PharaohWindowsEditorResourceRow {
    EditorResourceRowSold,   /* 0x00408610, our city's sold rows */
    EditorResourceRowBought, /* 0x00408840 */
    EditorResourceRowSecond  /* 0x00408920 */
} PharaohWindowsEditorResourceRow;
void pharaoh_windows_city_ui_editor_resource_row(struct PharaohWindowsStartupHost *host,
    PharaohWindowsEditorResourceRow row);
/* The editor keypad (window 0x0E) over the frozen frame of another editor
   window: 0x00403790 without a completion, otherwise 0x004038E0, 0x00403800
   or the 16-bit form for the target width 1, 4 or 2. The completion runs
   with its data when the value is confirmed. */
void pharaoh_windows_city_ui_editor_keypad(struct PharaohWindowsStartupHost *host,
    int32_t x, int32_t y, int32_t width, uint8_t *target8, int16_t *target16,
    int32_t *target32, void (*completion)(void *data), void *completion_data);
/* The shared rich-text metrics (native E207xx) of the live city frame, the
   native D3B5BC image-height cell, and the 0x004CC720/0x004CD010 string
   leaves over the city UI's fonts. NULL before the city UI exists. */
struct PharaohRichTextState;
struct PharaohRichTextState *pharaoh_windows_city_ui_rich_text(
    struct PharaohWindowsStartupHost *host);
int16_t *pharaoh_windows_city_ui_image_height_cell(
    struct PharaohWindowsStartupHost *host);
void pharaoh_windows_city_ui_draw_centered_string(struct PharaohWindowsStartupHost *host,
    const uint8_t *text,int32_t x,int32_t y,int32_t width,int32_t font_id,uint16_t color);
void pharaoh_windows_city_ui_draw_wrapped_string(struct PharaohWindowsStartupHost *host,
    const uint8_t *text,int32_t x,int32_t y,int32_t width,int32_t font_id,uint16_t color);
/* File rows 3..5 (0x00402450/0x00402540/0x00402630) call this hook with the
   native dialog mode: 0 save, 1 load, 2 delete. */
void pharaoh_windows_city_ui_bind_file_dialog_hook(struct PharaohWindowsStartupHost *host,
    void (*open_file_dialog)(void *user_data,int32_t mode),void *user_data);
/* File row 2 (0x00418510): the campaign replay owner, bound by the host that
   owns the campaign state. */
void pharaoh_windows_city_ui_bind_replay_hook(struct PharaohWindowsStartupHost *host,
    void (*mission_replay)(void *user_data),void *user_data);
/* File row 0 (0x004023A0): the cells and front-end owners restart uses. The
   scene's cells come from the runtime; the city UI binds its own (0x00BC9694
   and the editor flag) each frame. NULL without a city UI. */
struct PharaohWindowsMenuRestartCells;
struct PharaohWindowsMenuRestartCells *pharaoh_windows_city_ui_restart_cells(
    struct PharaohWindowsStartupHost *host);
/* Live leaves for the window 5 controls 0x004C7340: the UI redraw byte
   0x00E38DC9, the shared image-button draw state and a font by native id. */
uint8_t *pharaoh_windows_city_ui_redraw_cell(struct PharaohWindowsStartupHost *host);
/* 0x007056B8, the hovered image-button id of the live city tooltip. NULL
   without a city UI, so the caller keeps its own cell for the menu path. */
int32_t *pharaoh_windows_city_ui_tooltip_focus_cell(
    struct PharaohWindowsStartupHost *host);
/* The sidebar message cells 0x004E1620 runs on (bound by the city input
   frame), or NULL before the first complete bind. */
struct PharaohCityPendingMessageContext;
const struct PharaohCityPendingMessageContext *pharaoh_windows_city_ui_pending_messages(
    struct PharaohWindowsStartupHost *host);
PharaohImageButtonDrawState *pharaoh_windows_city_ui_image_button_draw(
    struct PharaohWindowsStartupHost *host);
const PharaohBitmapFont *pharaoh_windows_city_ui_font(
    struct PharaohWindowsStartupHost *host,int32_t font_id);
/* 0x00536990, the panel interior texture over the outer panel group 0x00F5683C. */
void pharaoh_windows_city_ui_draw_panel_pattern(struct PharaohWindowsStartupHost *host,
    int32_t x,int32_t y,int32_t width,int32_t height);
/* 0x004DDDC0, the city repaint behind a dialog or the editor sidebar. Its
   renderer context belongs to the mission runtime, which binds this for the
   frames it owns and clears it when the mission is released. */
void pharaoh_windows_city_ui_bind_city_render(struct PharaohWindowsStartupHost *host,
    void (*city_render)(void *user_data),void *user_data);

/* Advisor page 6: header 0x00559E10 owners and the resource list 0x0055A0E0 adapters
   (square buttons 0x00425E80/0x00425C40/0x004256A0, scroll action 0x0040C760,
   scroll bar 0x0055A060). */
struct PharaohPanelExtensions;
struct PharaohWindowExtensionsLive;
struct PharaohResourceListLive;
struct PharaohPlayerListScroll;
int32_t pharaoh_windows_city_ui_bind_panel_extensions(struct PharaohWindowsStartupHost *host,
    struct PharaohPanelExtensions *panel,struct PharaohWindowExtensionsLive *page);
int32_t pharaoh_windows_city_ui_bind_resource_list(struct PharaohWindowsStartupHost *host,
    struct PharaohResourceListLive *list,struct PharaohPlayerListScroll *scroll);
/* Advisor page 11: footer 0x00528F10 adapters and the border 0x005292B0. */
struct PharaohAdvisorFestivalLive;
struct PharaohAdditionalBorderBindings;
int32_t pharaoh_windows_city_ui_bind_festival(struct PharaohWindowsStartupHost *host,
    struct PharaohAdvisorFestivalLive *festival,struct PharaohAdditionalBorderBindings *border);
/* Window 0x50 background 0x00538850 (god help) over the city UI's owners. */
void pharaoh_windows_city_ui_draw_god_help(struct PharaohWindowsStartupHost *host,
    const int32_t *button_parameter,const int32_t *panel_x,const int32_t *panel_y);
/* Advisor page 13: number rect 0x004CD290 and the divide-fault adapter. */
struct PharaohCitySummaryLive;
int32_t pharaoh_windows_city_ui_bind_summary(struct PharaohWindowsStartupHost *host,
    struct PharaohCitySummaryLive *summary);
/* Advisor page 14 background (0x0052B520) owners. */
struct PharaohAdvisorPanelLive;
int32_t pharaoh_windows_city_ui_bind_advisor_panel(struct PharaohWindowsStartupHost *host,
    struct PharaohAdvisorPanelLive *panel);
struct PharaohSquareButtonRecord;
/* Square buttons 0x00425E80/0x00425C40/0x004256A0 on the shared state; input sets
   the button parameter, then calls action with the record's token. */
void pharaoh_windows_city_ui_square_focus(struct PharaohWindowsStartupHost *host,int32_t x,
    int32_t y,const struct PharaohSquareButtonRecord *buttons,int32_t count,int32_t first);
/* The focused square button id (0x007056B0), or NULL without the city UI. */
const int32_t *pharaoh_windows_city_ui_square_focus_id(const struct PharaohWindowsStartupHost *host);
int32_t pharaoh_windows_city_ui_square_input(struct PharaohWindowsStartupHost *host,int32_t x,
    int32_t y,struct PharaohSquareButtonRecord *buttons,int32_t count,
    void (*action)(void *user_data,uint32_t token),void *user_data);
void pharaoh_windows_city_ui_square_draw(struct PharaohWindowsStartupHost *host,int32_t x,
    int32_t y,const struct PharaohSquareButtonRecord *buttons,int32_t count);
/* Native 0x005271F0 (window 7 foreground case 7) over the info layout border owner;
   focus 7056C8, previous 5F825C. */
void pharaoh_windows_city_ui_two_button_focus(struct PharaohWindowsStartupHost *host,
    const int32_t *focus,int32_t *previous_focus,const int32_t *panel_x,const int32_t *panel_y);
/* The single 0x005C8D38 tax-arrow cell shared by the info panel and finance page 12;
   NULL before the city UI exists. */
struct PharaohSquareButtonRecord *pharaoh_windows_city_ui_tax_arrows(struct PharaohWindowsStartupHost *host);
/* Native 0x004D8310 input for the option windows 0x56 (game), 0x0b (sound)
   and 0x0c (speed): the pinned row and arrow tables over the C owners of
   their callbacks. Returns 1 when the window is one of the three. */
int32_t pharaoh_windows_city_ui_options_input(struct PharaohWindowsStartupHost *host,
    int32_t mouse_x,int32_t mouse_y);
int32_t pharaoh_windows_city_ui_owns_option_window(uint8_t window);
/* The editor windows the map dialog opens (0x16, 0x19, 0x1B, 0x1C, 0x25,
   0x27, 0x46, 0x4B): the right-press return of 0x004D8310 only. Returns 1
   when the editor flag is set and the window is one of them. */
int32_t pharaoh_windows_city_ui_editor_window_input(struct PharaohWindowsStartupHost *host);
int32_t pharaoh_windows_city_ui_owns_editor_window(uint8_t window);

/* Generic focus 0x00426450 and layout 0x004D6740; returns the 7056C8 value. */
struct PharaohGenericButton;
/* Window 8, the overlay menu (native 0x004D8C00); returns 0 for other windows. */
int32_t pharaoh_windows_city_ui_overlay_menu_input(struct PharaohWindowsStartupHost *host,
    int32_t mouse_x,int32_t mouse_y);
int32_t pharaoh_windows_city_ui_generic_focus(struct PharaohWindowsStartupHost *host,int32_t x,
    int32_t y,struct PharaohGenericButton *buttons,int32_t count,uint8_t window_key);

/* Mouse help. The input prefix of 0x004D8310 clears 0x007056B8/0x007056B0/
   0x007056A8 and copies the cursor to E38E2C/E38E28; 0x00425BC0 then marks the
   hovered image button in 0x007056B8. */
struct PharaohImageButtonRecord;
struct PharaohEmpireTradeTooltipView;
void pharaoh_windows_city_ui_tooltip_input_prefix(struct PharaohWindowsStartupHost *host);
void pharaoh_windows_city_ui_image_tooltip(struct PharaohWindowsStartupHost *host,int32_t x,
    int32_t y,const struct PharaohImageButtonRecord *buttons,int32_t count,int32_t first);
/* The window owner's cells the hover 0x004C8750 reads besides the shared ones. */
typedef struct PharaohWindowsTooltipOwner {
    const int32_t *focus;       /* 0x007056C8, the focused generic button */
    const int32_t *advisor;     /* 0x00605A44 */
    const int32_t *origin_x,*origin_y; /* 0x00E38DA8/E38DA4 */
    /* Window 0x14: the trade rows under the cursor (0x004C9340). */
    struct PharaohEmpireTradeTooltipView *trade;
    const void *empire_objects; /* the saved empire objects, PharaohEmpireHitObject view */
    const int32_t *selected_object; /* 0x00784F14 */
    /* Window 0x15: the editor's object 0x0077591C and its price rows
       (0x004C95D0): the city's sold rows 0x005C3EC0 and trade rows 0x005C4048. */
    const int32_t *editor_object;
    const struct PharaohGenericButton *editor_sold_rows,*editor_trade_rows;
    const uint16_t *gods;       /* 0x007848E2, five words (festival rows) */
    const uint8_t *players;     /* 0x00EA1870, stride 0x49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    /* Window 1: the editor cells, the tile under the cursor and the city grids. */
    const int32_t *editor_active,*editor_preview; /* 0x00605A3C, 0x00605A38 */
    const int32_t *scenario_mode; /* 0x00E38EBC */
    const int32_t *hover_tile,*overlay; /* 0x00BCA2C4, 0x00E94E0C */
    const int16_t *walker_grid,*building_grid; /* 0x00B350DC, 0x00B4E6FC */
    const uint32_t *terrain_grid; /* 0x00AF598C */
    const struct PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const struct PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    /* The overlay help 0x004C9750: fertility, desirability and the trade
       context the food overlay tests imports with. */
    const uint8_t *fertility; /* 0x00A5D4CC */
    const int8_t *desirability; /* 0x00AC2D4C */
    const struct PharaohEmpireSupplyContext *supply;
    /* Window 7 panel 3 (0x004CB300): the luxury goods counter 0x00559FC0. */
    const struct PharaohLuxuryGoodsContext *luxury;
} PharaohWindowsTooltipOwner;
/* The tail of the frame 0x004D6B60: the hover 0x004C8750, then, with a text
   in D3A6E4, the active tooltip 0x004CABD0 and the commit 0x004CA930. */
void pharaoh_windows_city_ui_tooltip_frame(struct PharaohWindowsStartupHost *host,
    const PharaohWindowsTooltipOwner *owner);

/* The text owners of the debug panels (0x00534610, 0x00534DF0, 0x00535080,
   0x00536120). Returns 0 before the city UI exists. */
struct PharaohDebugInfoText;
struct PharaohPanelBlocksContext;
int32_t pharaoh_windows_city_ui_bind_debug_text(struct PharaohWindowsStartupHost *host,
    struct PharaohDebugInfoText *text,struct PharaohBitmapTextCenteredNativeContext *centered,
    struct PharaohPanelBlocksContext *panel);

#endif
