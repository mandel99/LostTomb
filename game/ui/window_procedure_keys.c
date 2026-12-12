#include "pharaoh/ui/window_procedure_keys.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "pharaoh/ui/window_ids.h"
#include "pharaoh/military/formation_ids.h"
#include "pharaoh/walker/walker_type_ids.h"

_Static_assert(offsetof(PharaohNativeLegionRecord, strength_class) == 0x04 &&
    offsetof(PharaohNativeLegionRecord, movement_mode) == 0x2a &&
    offsetof(PharaohNativeLegionRecord, previous_movement_mode) == 0x62 &&
    offsetof(PharaohNativeLegionRecord, alternate_order) == 0x77 &&
    offsetof(PharaohNativeLegionRecord, move_order_active) == 0x7e &&
    sizeof(PharaohNativeLegionRecord) == 0x90, "legion record layout");
_Static_assert(offsetof(PharaohBuildingTypeRecord, building_type) == 0x10,
    "building type offset");

/* 0x00414D68: this window passes only mouse, paint and cursor messages. */
enum { WindowKeyboardBlocked = 0x54 };

/* The legion kind whose formations have a fort command (0x00415403). */

/* The building types whose info window scrolls its storage orders
   (0x00415B0E). */
enum {
    StorageOrdersTypeA = 0x48,
    StorageOrdersTypeB = 0x49,
    StorageOrdersTypeC = 0xc1
};

/* The advisor whose page scrolls with the arrow keys (0x00415AD7). */
enum { AdvisorTrade = 6 };

/* The second building info kinds of 0x00EADD50. */
enum { InfoKindLegion = 4, InfoKindWarship = 5, InfoKindTransport = 6 };

#define OPS(c) ((c)->operations)
#define CALL0(c, op) do { if (OPS(c)->op != NULL) OPS(c)->op(OPS(c)->user_data); } while (0)
#define CALL(c, op, ...) do { if (OPS(c)->op != NULL) \
    OPS(c)->op(OPS(c)->user_data, __VA_ARGS__); } while (0)

static int32_t increment(int32_t value)
{
    return (int32_t)((uint32_t)value + 1u);
}

static int32_t command_window(uint8_t window)
{
    return window == WindowLegionCommand || window == WindowFortLegionCommand ||
        window == WindowTransportCommand || window == WindowWarshipCommand;
}

static int32_t storage_orders_info(const PharaohWindowKeyContext *c)
{
    const int16_t type = c->buildings[*c->selected_building].building_type;
    return type == StorageOrdersTypeA || type == StorageOrdersTypeC ||
        type == StorageOrdersTypeB;
}

/* 0x0041522B..0x004152A7: H/E/K/R move the transport, W returns it; the
   button parameter is restored after the call. */
static void transport_key(const PharaohWindowKeyContext *c, uint32_t key)
{
    uint32_t parameter;
    switch (key) {
    case 'H': case 'h': parameter = 0; break;
    case 'E': case 'e': parameter = 1; break;
    case 'K': case 'k': parameter = 2; break;
    case 'R': case 'r': parameter = 3; break;
    case 'W': case 'w': parameter = 4; break;
    default: return;
    }
    const uint32_t saved = *c->button_parameter;
    *c->button_parameter = parameter;
    if (parameter == 4) CALL0(c, transport_return);
    else CALL0(c, transport_button);
    *c->button_parameter = saved;
}

/* 0x00415309..0x00415385: H/N/A/R order the warship, W returns it. */
static void warship_key(const PharaohWindowKeyContext *c, uint32_t key)
{
    uint32_t parameter;
    switch (key) {
    case 'H': case 'h': parameter = 0; break;
    case 'N': case 'n': parameter = 1; break;
    case 'A': case 'a': parameter = 2; break;
    case 'R': case 'r': parameter = 3; break;
    case 'W': case 'w': parameter = 4; break;
    default: return;
    }
    const uint32_t saved = *c->button_parameter;
    *c->button_parameter = parameter;
    if (parameter == 4) CALL0(c, warship_return);
    else CALL0(c, warship_button);
    *c->button_parameter = saved;
}

/* 0x004153E3..0x00415486 and the shared 0x0041583D/0x00415882: the legion
   keys of the fort's building info. */
static void info_legion_key(const PharaohWindowKeyContext *c, int32_t formation,
    uint32_t key)
{
    const PharaohNativeLegionRecord *const legion = &c->legions[formation];
    switch (key) {
    case 'T': case 't':
        *c->button_parameter = 0;
        CALL0(c, legion_order_button);
        break;
    case 'L': case 'l':
        if (legion->strength_class == WalkerTypeCharioteer) break;
        *c->button_parameter = 1;
        CALL0(c, legion_order_button);
        break;
    case 'N': case 'n':
        *c->button_parameter = 2;
        CALL0(c, legion_order_button);
        break;
    case 'M': case 'm':
        *c->button_parameter = 3;
        CALL0(c, legion_order_button);
        if (legion->movement_mode == FormationLayoutMopUp) *c->current_window = WindowCity;
        break;
    case 'C': case 'c':
        if (legion->strength_class == WalkerTypeCharioteer && legion->move_order_active == 0) {
            *c->button_parameter = 1;
            CALL0(c, legion_order_button);
        }
        break;
    case 'R': case 'r': CALL0(c, legion_order_toggle); break;
    case 'F': case 'f': CALL0(c, legion_return); break;
    default: break;
    }
}

/* 0x004157D3..0x004158AE: the legion command window. */
static void legion_command_key(const PharaohWindowKeyContext *c, int32_t formation,
    uint32_t key)
{
    PharaohNativeLegionRecord *const legion = &c->legions[formation];
    switch (key) {
    case 'T': case 't':
        legion->movement_mode = legion->alternate_order != 0 ? FormationLayoutTightLineTurned : FormationLayoutTightLine;
        break;
    case 'L': case 'l':
        if (legion->strength_class == WalkerTypeCharioteer) break;
        legion->movement_mode = legion->alternate_order != 0 ? FormationLayoutLooseLineTurned : FormationLayoutLooseLine;
        break;
    case 'R': case 'r':
        *c->button_secondary_parameter = 1;
        CALL0(c, legion_order_toggle);
        break;
    case 'N': case 'n': legion->movement_mode = FormationLayoutCharge; break;
    case 'M': case 'm':
        legion->previous_movement_mode = legion->movement_mode;
        legion->movement_mode = FormationLayoutMopUp;
        break;
    case 'F': case 'f':
        *c->selected_formation_id = formation;
        CALL0(c, legion_return);
        break;
    case 'C': case 'c':
        if (legion->strength_class == WalkerTypeCharioteer && legion->move_order_active == 0)
            *c->current_window = WindowFortLegionCommand;
        break;
    default: break;
    }
}

/* 0x004151C8..0x00415795: the overlay swap, overlay and advisor hotkeys and
   the legion focus of the city windows. */
static void general_key(const PharaohWindowKeyContext *c, uint8_t window, uint32_t key)
{
    static const struct { uint32_t key; int32_t overlay; } overlays[] = {
        {'F', 8}, {'D', 9}, {'C', 10}, {'T', 31}, {'W', 45}, {'H', 51},
        {'X', 25}, {'Y', 48}, {'Z', 43}};
    static const struct { uint32_t key; uint32_t advisor; } advisors[] = {
        {'`', 1}, {'1', 2}, {'2', 4}, {'3', 5}, {'4', 6}, {'5', 7}, {'6', 8},
        {'7', 9}, {'8', 10}, {'9', 11}, {'0', 12}, {'-', 13}, {'=', 14}};
    if (key == ' ' && (window == WindowFortLegionCommand ||
            window == WindowTransportCommand || window == WindowWarshipCommand ||
            window == WindowCity)) {
        if (window != WindowCity) *c->current_window = WindowCity;
        const int32_t previous = *c->previous_overlay;
        *c->previous_overlay = *c->overlay;
        *c->overlay = previous;
        *c->redraw = 1;
        CALL0(c, refresh_tomb_overlay);
    }
    if (*c->editor_active != 0) {
        if (key == 'H' || key == 'h') *c->alternate_overlay = *c->alternate_overlay == 0;
        return;
    }
    for (size_t i = 0; i < sizeof overlays / sizeof overlays[0]; ++i) {
        if (key == overlays[i].key || key == overlays[i].key + ('a' - 'A'))
            CALL(c, toggle_overlay, overlays[i].overlay);
    }
    for (size_t i = 0; i < sizeof advisors / sizeof advisors[0]; ++i) {
        if (key == advisors[i].key) {
            CALL(c, show_advisor, advisors[i].advisor);
            return;
        }
    }
    if (key == 'L' || key == 'l') CALL0(c, focus_next_legion);
}

/* WM_CHAR 0x004150C2. */
static void character(const PharaohWindowKeyContext *c, uint32_t key)
{
    CALL(c, text_character, key);
    if (key == '[') {
        CALL(c, change_game_speed, 1);
    } else if (key == ']') {
        CALL(c, change_game_speed, 0);
    } else {
        if (key == 'P' || key == 'p') {
            /* 0x0041510D: the command windows pause as the city window. */
            const uint8_t window = *c->current_window;
            if (command_window(window)) *c->current_window = WindowCity;
            if (*c->current_window == WindowCity && *c->editor_active == 0) {
                *c->game_paused = *c->game_paused == 0;
                CALL0(c, clear_warnings);
            }
            *c->current_window = window;
        }
        if ((key == 'M' || key == 'm') && *c->editor_active == 0) {
            *c->extra_camera_bounds = 0;
            *c->placement_toggle = *c->placement_toggle == 0;
        }
    }
    const uint8_t window = *c->current_window;
    const int32_t formation = *c->selected_formation;
    switch (window) {
    case WindowLegionCommand:
        legion_command_key(c, formation, key);
        return;
    case WindowFortLegionCommand:
        if (formation != 0) {
            *c->current_window = WindowLegionCommand;
            legion_command_key(c, formation, key);
            return;
        }
        break;
    case WindowTransportCommand:
        if (*c->transport_enabled != 0) {
            *c->panel_transport_id = *c->selected_transport;
            transport_key(c, key);
            return;
        }
        break;
    case WindowWarshipCommand:
        if (*c->ship_enabled != 0) {
            *c->panel_warship_id = *c->selected_ship;
            warship_key(c, key);
            return;
        }
        break;
    case WindowBuildingInfo:
        if (*c->building_info_kind == InfoKindLegion) {
            info_legion_key(c, formation, key);
            return;
        }
        if (*c->building_info_kind == InfoKindWarship) {
            *c->panel_warship_id = *c->selected_ship;
            warship_key(c, key);
            return;
        }
        if (*c->building_info_kind == InfoKindTransport) {
            /* 0x004154F8 stores the transport in the warship cell. */
            *c->panel_warship_id = *c->selected_transport;
            transport_key(c, key);
            return;
        }
        break;
    case WindowNumericInput:
        if (key >= '0' && key <= '9') {
            *c->button_parameter = key - '0';
            CALL0(c, numeric_digit);
        }
        return;
    default:
        break;
    }
    general_key(c, window, key);
}

/* VK_DOWN 0x00415AB5 and VK_UP 0x00415BBD (down 1, up 0). */
static void vertical_arrow(const PharaohWindowKeyContext *c, uint32_t down)
{
    const uint8_t window = *c->current_window;
    switch (window) {
    case WindowAdvisors:
        if (*c->advisor == AdvisorTrade) {
            *c->button_parameter = down;
            CALL0(c, trade_advisor_scroll);
        }
        break;
    case WindowBuildingInfo:
        if (storage_orders_info(c)) {
            *c->button_parameter = down;
            if (*c->selection_mode != 0) CALL0(c, storage_orders_scroll);
            else CALL0(c, toggle_orders_view);
        }
        break;
    case WindowFileDialog: case WindowMapFileDialog:
        *c->button_parameter = down;
        CALL0(c, file_list_scroll);
        break;
    case WindowMapSelection:
        *c->button_parameter = down;
        CALL0(c, map_list_scroll);
        break;
    case WindowPlayerSelection:
        *c->button_parameter = down;
        CALL0(c, player_list_scroll);
        break;
    default:
        /* 0x00415B95: the down key moves the text cursor right. */
        if (down != 0) CALL0(c, text_right);
        else CALL0(c, text_left);
        CALL(c, nudge_empire_object, down != 0 ? 4 : 0, *c->control_held != 0 ? 8 : 1);
        break;
    }
    if (down != 0) *c->key_scroll_south = 1;
    else *c->key_scroll_north = 1;
}

/* VK_PRIOR 0x00415CD9 and VK_NEXT 0x00415DFC (next 1, prior 0). */
static void page_key(const PharaohWindowKeyContext *c, uint32_t next)
{
    switch (*c->current_window) {
    case WindowCity:
        *c->button_parameter = next != 0 ? 1 : 2;
        CALL0(c, rotate_city);
        break;
    case WindowFileDialog: case WindowMapFileDialog:
        *c->button_parameter = next;
        for (int32_t i = 0; i < 12; ++i) CALL0(c, file_list_scroll);
        *c->redraw = 1;
        break;
    case WindowMapSelection:
        *c->button_parameter = next;
        for (int32_t i = 0; i < 15; ++i) CALL0(c, map_list_scroll);
        *c->redraw = 1;
        break;
    case WindowPlayerSelection:
        *c->button_parameter = next;
        for (int32_t i = 0; i < 12; ++i) CALL0(c, player_list_scroll);
        *c->redraw = 1;
        break;
    case WindowAdvisors:
        if (*c->advisor != AdvisorTrade) break;
        *c->button_parameter = next;
        for (int32_t i = 0; i < 12; ++i) CALL0(c, trade_advisor_scroll);
        *c->redraw = 1;
        break;
    case WindowBuildingInfo:
        if (!storage_orders_info(c)) break;
        *c->button_parameter = next;
        for (int32_t i = 0; OPS(c)->storage_orders_visible_rows != NULL &&
                i < OPS(c)->storage_orders_visible_rows(OPS(c)->user_data); ++i)
            CALL0(c, storage_orders_scroll);
        *c->redraw = 1;
        break;
    default:
        break;
    }
}

/* VK_F5 0x0041609F: center the window around the client size. */
static void center_window(const PharaohWindowKeyContext *c, HWND window)
{
    RECT rect;
    (void)GetClientRect(window, &rect);
    (void)SetRect(&rect, 0, 0, *c->client_width, *c->client_height);
    const DWORD extended = (DWORD)GetWindowLongA(window, GWL_EXSTYLE);
    const BOOL menu = GetMenu(window) != NULL;
    const DWORD style = (DWORD)GetWindowLongA(window, GWL_STYLE);
    (void)AdjustWindowRectEx(&rect, style, menu, extended);
    (void)SetWindowPos(window, NULL, (*c->desktop_width - *c->screen_width) / 2,
        (*c->desktop_height - *c->screen_height) / 2, rect.right - rect.left,
        rect.bottom - rect.top, SWP_NOZORDER | SWP_NOACTIVATE);
}

/* VK_F7..VK_F9 0x004161B7, 0x0041621B, 0x00416248. */
static void display_mode(const PharaohWindowKeyContext *c, int32_t mode)
{
    *c->display_transition = 1;
    CALL(c, release_graphics, 1);
    CALL(c, configure_display, mode);
    CALL0(c, resize_screen);
    CALL0(c, clear_warnings);
    CALL0(c, begin_graphics);
    *c->display_transition = 0;
    CALL0(c, open_display_confirmation);
    *c->redraw = 1;
}

/* WM_KEYDOWN 0x004158BA; returns 1 when the procedure returns 0. */
static int32_t key_down(const PharaohWindowKeyContext *c, HWND window, uint32_t key)
{
    *c->key_pressed = 1;
    const int32_t debug_keys = *c->cheats_disabled == 0;
    const int32_t city_debug = debug_keys && *c->control_held != 0 &&
        *c->current_window == WindowCity;
    switch (key) {
    case VK_CONTROL: *c->control_held = 1; break;
    case VK_SHIFT: *c->shift_held = 1; break;
    case VK_F12: *c->show_all = *c->show_all == 0; break;
    case 'G': case 'g':
        if (city_debug) {
            *c->debug_god = increment(*c->debug_god);
            if (*c->debug_god > 4) *c->debug_god = 0;
        }
        break;
    case 'H': case 'h':
        if (city_debug) {
            *c->debug_level = increment(*c->debug_level);
            if (*c->debug_level > 3) *c->debug_level = 1;
        }
        break;
    case 'J': case 'j':
        if (city_debug) {
            *c->debug_effect = increment(*c->debug_effect);
            if (*c->debug_effect > 4) *c->debug_effect = 0;
        }
        break;
    case 'K': case 'k':
        if (city_debug && *c->debug_effect != 0)
            CALL(c, god_debug_effect, *c->debug_god, *c->debug_level, *c->debug_effect);
        break;
    case VK_HOME:
        CALL0(c, text_home);
        if (*c->current_window == WindowCity) {
            *c->button_parameter = 0;
            CALL0(c, rotate_city);
        }
        break;
    case VK_END: CALL0(c, text_end); break;
    case VK_RIGHT:
        CALL0(c, text_right);
        CALL(c, nudge_empire_object, 2, *c->control_held != 0 ? 8 : 1);
        *c->key_scroll_east = 1;
        break;
    case VK_LEFT:
        CALL0(c, text_left);
        CALL(c, nudge_empire_object, 6, *c->control_held != 0 ? 8 : 1);
        *c->key_scroll_west = 1;
        break;
    case VK_DOWN: vertical_arrow(c, 1); break;
    case VK_UP: vertical_arrow(c, 0); break;
    case VK_PRIOR: page_key(c, 0); break;
    case VK_NEXT: page_key(c, 1); break;
    case VK_INSERT: CALL0(c, text_insert); break;
    case VK_DELETE:
        if (*c->current_window == WindowNumericInput) CALL0(c, numeric_cancel);
        else CALL0(c, text_delete);
        break;
    case VK_BACK: CALL0(c, text_backspace); break;
    case VK_RETURN:
        if (*c->current_window == WindowNumericInput) CALL0(c, numeric_confirm);
        else CALL0(c, text_delete);
        CALL0(c, text_return);
        break;
    case 'A': case 'a':
        if (!debug_keys) break;
        if (*c->control_held != 0 && *c->current_window == WindowCity)
            *c->allow_all_buildings ^= 1;
        CALL0(c, update_build_menu);
        CALL0(c, update_build_buttons);
        if (*c->control_held != 0 && *c->campaign_loaded != 0 &&
                *c->current_window != WindowNameInput) {
            CALL0(c, unlock_campaign);
            const char *const path = OPS(c)->player_record_path != NULL ?
                OPS(c)->player_record_path(OPS(c)->user_data) : NULL;
            CALL(c, save_campaign_profile, path);
        }
        break;
    case VK_NUMPAD2:
        if (debug_keys) {
            *c->debug_grid_overlay = (int32_t)((uint32_t)*c->debug_grid_overlay - 1u);
            if (*c->debug_grid_overlay < 0) *c->debug_grid_overlay = 27;
        }
        break;
    case VK_NUMPAD3:
        if (*c->current_window == WindowNumericInput && !debug_keys) {
            *c->button_parameter = 3;
            CALL0(c, numeric_digit);
        }
        break;
    case VK_F1: case VK_F2: case VK_F3: case VK_F4:
        if (*c->control_held != 0) CALL(c, set_bookmark, (int32_t)(key - VK_F1));
        else CALL(c, go_to_bookmark, (int32_t)(key - VK_F1));
        break;
    case VK_F5:
        if (*c->fullscreen == 0) center_window(c, window);
        break;
    case VK_F6:
        /* 0x0041614C: switch between window and full screen. */
        *c->display_transition = 1;
        *c->fullscreen = *c->fullscreen == 0;
        CALL(c, release_graphics, 1);
        CALL0(c, begin_graphics);
        *c->display_transition = 0;
        (void)SetActiveWindow(NULL);
        (void)SetActiveWindow((HWND)*c->main_window);
        (void)SetForegroundWindow((HWND)*c->main_window);
        (void)ShowWindow((HWND)*c->main_window, SW_MAXIMIZE);
        *c->redraw = 1;
        break;
    case VK_F7: case VK_F8: case VK_F9: {
        const uint8_t current = *c->current_window;
        if (current == WindowSelectList || current == WindowSelectListAlt ||
                current == WindowNumericInput ||
                (key == VK_F7 && current == WindowEditorEmpireMap))
            break;
        display_mode(c, (int32_t)(key - VK_F6));
        break;
    }
    case VK_ESCAPE: {
        CALL0(c, stop_video);
        CALL(c, select_text, 5, 0);
        CALL(c, select_secondary_text, 5, 1);
        const int32_t answer = OPS(c)->message_box != NULL ?
            OPS(c)->message_box(OPS(c)->user_data, *c->secondary_text,
                *c->current_text, 4) : 0;
        *c->raw_button_bits = 0;
        if (answer == IDYES) {
            *c->quit_requested = 1;
            *c->redraw = 1;
        }
        return 1;
    }
    default:
        break;
    }
    return 0;
}

/* WM_SYSKEYDOWN 0x00415071. */
static void system_key_down(const PharaohWindowKeyContext *c, HWND window, uint32_t key)
{
    switch (key) {
    case 'X': (void)PostMessageA(window, WM_KEYDOWN, VK_ESCAPE, 0); break;
    case 'Z': case 'z': CALL0(c, refresh_flood_editor); break;
    case 'D': case 'd': *c->extra_camera_bounds = *c->extra_camera_bounds == 0; break;
    default: break;
    }
}

intptr_t pharaoh_window_procedure_keyboard(const PharaohWindowKeyContext *c,
    void *window, uint32_t message, uintptr_t wparam, intptr_t lparam)
{
    const HWND handle = (HWND)window;
    const uint32_t key = (uint32_t)wparam;
    if (*c->current_window == WindowKeyboardBlocked)
        return (intptr_t)DefWindowProcA(handle, message, wparam, lparam);
    CALL(c, city_hotkey, message, key);
    switch (message) {
    case WM_KEYDOWN:
        if (key_down(c, handle, key) != 0) return 0;
        break;
    case WM_KEYUP:
        if (key == VK_SHIFT) *c->shift_held = 0;
        else if (key == VK_CONTROL) *c->control_held = 0;
        break;
    case WM_CHAR: character(c, key); break;
    case WM_SYSKEYDOWN: system_key_down(c, handle, key); break;
    default: break;
    }
    return (intptr_t)DefWindowProcA(handle, message, wparam, lparam);
}
