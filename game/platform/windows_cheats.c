/* Host of the cheat prompt: the window procedure cells and hotkey
   0x0041D110, window 0x55 (0x0041D210/0x0041D310/0x0041D3A0/0x0041D3F0) and
   the cheat record table 0x0057C3C8. */
#include "pharaoh/platform/windows_cheats.h"
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/platform/windows_startup_dispatch.h"
#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/platform/windows_debug_panels.h"
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/runtime/city_warning.h"
#include "pharaoh/runtime/text_input_state.h"
#include "pharaoh/ui/cheat_actions.h"
#include "pharaoh/ui/cheat_lookup.h"
#include "pharaoh/ui/cheat_submit.h"
#include "pharaoh/ui/cheat_window.h"
#include "pharaoh/ui/city_hotkeys.h"
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/ui/generic_button_input.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/ui/window_state_actions.h"

#include <windows.h>
#include <stdio.h>

enum {
    CheatTextField = 7,      /* 0x00540B50 field 7 */
    CheatTextLength = 0x100,
    CheatTextWidth = 0x118,
    SmallFontTag = 634,      /* 0x00F56F84 */
    NormalFontTag = 635,     /* 0x00F56F8C */
    InputFontTag = 637,      /* 0x00F56F9C */
    CheatRecordCount = 34
};

typedef struct WindowsCheats {
    PharaohWindowsStartupHost *host;
    const PharaohWindowsCheatCells *cells;
    uint8_t *window;
    uint8_t cheats_disabled;   /* 0x00578C68 */
    uint8_t cheats_enabled;    /* 0x007027E0 */
    uint8_t side_show;         /* 0x007027E1 */
    int32_t focus;             /* 0x007027E4 */
    uint32_t return_window;    /* 0x007027E8 */
    int32_t ctrl_held;         /* 0x00E92E20 */
    int32_t execution_scratch; /* count cell while no player record is bound */
    char unbound_text[CheatTextLength + 1];
    PharaohGenericButton button; /* 0x0057C560 */
    PharaohGenericButtonInputState button_input;
    PharaohGenericButtonFocusState button_focus;
    const PharaohWindowsCheatCity *city;
    int32_t debug_god;         /* 0x00605A08 */
    int32_t debug_unused;      /* 0x00605A04 */
    int32_t debug_effect;      /* 0x00605A00 */
} WindowsCheats;

static WindowsCheats cheats = { .cheats_disabled = 1 };

static void log_line(const char *text)
{
    pharaoh_windows_diagnostic_log(text);
}

static void unhosted(const char *name)
{
    char line[128];
    (void)snprintf(line, sizeof(line),
        "LostTomb: cheat \"%s\" accepted; its effect has no host owner yet\n", name);
    log_line(line);
}

/* ---- Record callbacks (0x0057C3C8 + 4). The record keeps the native
   void(void) shape, so they read the cells of the running prompt. ---- */
static void cheat_pharaohs_tomb(void) /* 0x0041CFC0 */
{
    const PharaohWindowsCheatCells *const c = cheats.cells;
    if (c == NULL || c->force_win == NULL || c->victory_cheated == NULL) {
        unhosted("Pharaohs Tomb");
        return;
    }
    pharaoh_cheat_pharaohs_tomb(c->force_win, c->victory_cheated);
}

static void cheat_treasure_chest(void) /* 0x0041CFD0 */
{
    const PharaohWindowsCheatCells *const c = cheats.cells;
    if (c == NULL || c->treasury == NULL || c->player_value == NULL) {
        unhosted("Treasure Chest");
        return;
    }
    const PharaohTreasureChestState state = { c->treasury, c->player_value };
    pharaoh_cheat_treasure_chest(&state);
}

static void cheat_side_show(void) /* 0x0041CCF0 */
{
    pharaoh_cheat_side_show(&cheats.side_show);
}

static void cheat_frame_counter(void) /* 0x0051F780, the empty RET */
{
}

static void mock_attack(int which, const char *name)
{
    const PharaohWindowsCheatCity *const city = cheats.city;
    if (city == NULL || city->mock_attack == NULL || city->mock_attack(city->user_data, which) == 0)
        unhosted(name);
}
static void cheat_mock_attack_1(void) { mock_attack(1, "mockattack1"); } /* 0x00446530 */
static void cheat_mock_attack_2(void) { mock_attack(2, "mockattack2"); } /* 0x004465A0 */

/* 0x0041CA80..0x0041CCB0 over the live city's event operations. */
#define EVENT_CHEAT(function, action, name) \
    static void function(void) \
    { \
        if (cheats.cells != NULL && cheats.cells->events != NULL) action(cheats.cells->events); \
        else unhosted(name); \
    }
EVENT_CHEAT(cheat_life_from_death, pharaoh_cheat_life_from_death, "Life from Death")
EVENT_CHEAT(cheat_bounty, pharaoh_cheat_bounty, "Bounty")
EVENT_CHEAT(cheat_mummys_curse, pharaoh_cheat_mummys_curse, "Mummys Curse")
EVENT_CHEAT(cheat_underworld, pharaoh_cheat_underworld, "Underworld")
EVENT_CHEAT(cheat_pharaohs_glory, pharaoh_cheat_pharaohs_glory, "Pharaohs Glory")
EVENT_CHEAT(cheat_sun_disk, pharaoh_cheat_sun_disk, "Sun Disk")
EVENT_CHEAT(cheat_mesektet, pharaoh_cheat_mesektet, "Mesektet")
EVENT_CHEAT(cheat_bird_of_prey, pharaoh_cheat_bird_of_prey, "Bird of Prey")
EVENT_CHEAT(cheat_supreme_craftsman, pharaoh_cheat_supreme_craftsman, "Supreme Craftsman")
EVENT_CHEAT(cheat_noble_djed, pharaoh_cheat_noble_djed, "Noble Djed")
EVENT_CHEAT(cheat_big_dave, pharaoh_cheat_big_dave, "Big Dave")
EVENT_CHEAT(cheat_grenow, pharaoh_cheat_grenow, "Grenow")
EVENT_CHEAT(cheat_spirit_of_typhon, pharaoh_cheat_spirit_of_typhon, "Spirit of Typhon")
EVENT_CHEAT(cheat_typhonian_relief, pharaoh_cheat_typhonian_relief, "Typhonian Relief")
EVENT_CHEAT(cheat_fury_of_seth, pharaoh_cheat_fury_of_seth, "Fury of Seth")
EVENT_CHEAT(cheat_seth_strikes, pharaoh_cheat_seth_strikes, "Seth Strikes")
EVENT_CHEAT(cheat_cat_nip, pharaoh_cheat_cat_nip, "Cat Nip")
EVENT_CHEAT(cheat_meow, pharaoh_cheat_meow, "Meow")
EVENT_CHEAT(cheat_cat_fight, pharaoh_cheat_cat_fight, "Cat Fight")
EVENT_CHEAT(cheat_kitty_litter, pharaoh_cheat_kitty_litter, "Kitty Litter")
EVENT_CHEAT(cheat_crop_busters, pharaoh_cheat_crop_busters, "Crop Busters")
EVENT_CHEAT(cheat_amphibious_assault, pharaoh_cheat_amphibious_assault, "Amphibious Assault")
EVENT_CHEAT(cheat_hail_to_the_chief, pharaoh_cheat_hail_to_the_chief, "Hail to the Chief")
EVENT_CHEAT(cheat_crimson_tide, pharaoh_cheat_crimson_tide, "Crimson Tide")
EVENT_CHEAT(cheat_jail_break, pharaoh_cheat_jail_break, "Jail Break")
EVENT_CHEAT(cheat_mummys_revenge, pharaoh_cheat_mummys_revenge, "Mummys Revenge")
#undef EVENT_CHEAT
static void cheat_hippo_stomp(void) /* 0x0041CD00 */
{
    const PharaohWindowsCheatCity *const city = cheats.city;
    if (city == NULL || city->hippo_stomp == NULL || city->hippo_stomp(city->user_data) == 0)
        unhosted("Hippo Stomp");
}

static void cheat_ancient_astronauts(void) /* 0x0041CC80 */
{
    const PharaohWindowsCheatCity *const city = cheats.city;
    if (city == NULL || city->ancient_astronauts == NULL ||
            city->ancient_astronauts(city->user_data) == 0)
        unhosted("Ancient Astronauts");
}

/* The names of 0x0057C3C8 are stored XOR 3; these are the shipped bytes. */
#define ENCODED(...) (const uint8_t[]){ __VA_ARGS__, 0 }
static const PharaohCheatRecord cheat_records[CheatRecordCount] = {
    { ENCODED(0x53,0x6b,0x62,0x71,0x62,0x6c,0x6b,0x70,0x23,0x57,0x6c,0x6e,0x61), cheat_pharaohs_tomb, 1, {0} },
    { ENCODED(0x57,0x71,0x66,0x62,0x70,0x76,0x71,0x66,0x23,0x40,0x6b,0x66,0x70,0x77), cheat_treasure_chest, 1, {0} },
    { ENCODED(0x50,0x6a,0x67,0x66,0x23,0x50,0x6b,0x6c,0x74), cheat_side_show, 1, {0} },
    { ENCODED(0x4b,0x6a,0x73,0x73,0x6c,0x23,0x50,0x77,0x6c,0x6e,0x73), cheat_hippo_stomp, 1, {0} },
    { ENCODED(0x6e,0x6c,0x60,0x68,0x62,0x77,0x77,0x62,0x60,0x68,0x32), cheat_mock_attack_1, 0, {0} },
    { ENCODED(0x6e,0x6c,0x60,0x68,0x62,0x77,0x77,0x62,0x60,0x68,0x31), cheat_mock_attack_2, 0, {0} },
    { ENCODED(0x65,0x71,0x62,0x6e,0x66,0x60,0x6c,0x76,0x6d,0x77,0x66,0x71), cheat_frame_counter, 0, {0} },
    { ENCODED(0x4f,0x6a,0x65,0x66,0x23,0x65,0x71,0x6c,0x6e,0x23,0x47,0x66,0x62,0x77,0x6b), cheat_life_from_death, 1, {0} },
    { ENCODED(0x41,0x6c,0x76,0x6d,0x77,0x7a), cheat_bounty, 1, {0} },
    { ENCODED(0x4e,0x76,0x6e,0x6e,0x7a,0x70,0x23,0x40,0x76,0x71,0x70,0x66), cheat_mummys_curse, 1, {0} },
    { ENCODED(0x56,0x6d,0x67,0x66,0x71,0x74,0x6c,0x71,0x6f,0x67), cheat_underworld, 1, {0} },
    { ENCODED(0x53,0x6b,0x62,0x71,0x62,0x6c,0x6b,0x70,0x23,0x44,0x6f,0x6c,0x71,0x7a), cheat_pharaohs_glory, 1, {0} },
    { ENCODED(0x50,0x76,0x6d,0x23,0x47,0x6a,0x70,0x68), cheat_sun_disk, 1, {0} },
    { ENCODED(0x4e,0x66,0x70,0x66,0x68,0x77,0x66,0x77), cheat_mesektet, 1, {0} },
    { ENCODED(0x41,0x6a,0x71,0x67,0x23,0x6c,0x65,0x23,0x53,0x71,0x66,0x7a), cheat_bird_of_prey, 1, {0} },
    { ENCODED(0x50,0x76,0x73,0x71,0x66,0x6e,0x66,0x23,0x40,0x71,0x62,0x65,0x77,0x70,0x6e,0x62,0x6d), cheat_supreme_craftsman, 1, {0} },
    { ENCODED(0x4d,0x6c,0x61,0x6f,0x66,0x23,0x47,0x69,0x66,0x67), cheat_noble_djed, 1, {0} },
    { ENCODED(0x41,0x6a,0x64,0x23,0x47,0x62,0x75,0x66), cheat_big_dave, 1, {0} },
    { ENCODED(0x44,0x71,0x66,0x6d,0x6c,0x74), cheat_grenow, 1, {0} },
    { ENCODED(0x50,0x73,0x6a,0x71,0x6a,0x77,0x23,0x6c,0x65,0x23,0x57,0x7a,0x73,0x6b,0x6c,0x6d), cheat_spirit_of_typhon, 1, {0} },
    { ENCODED(0x57,0x7a,0x73,0x6b,0x6c,0x6d,0x6a,0x62,0x6d,0x23,0x51,0x66,0x6f,0x6a,0x66,0x65), cheat_typhonian_relief, 1, {0} },
    { ENCODED(0x45,0x76,0x71,0x7a,0x23,0x6c,0x65,0x23,0x50,0x66,0x77,0x6b), cheat_fury_of_seth, 1, {0} },
    { ENCODED(0x50,0x66,0x77,0x6b,0x23,0x50,0x77,0x71,0x6a,0x68,0x66,0x70), cheat_seth_strikes, 1, {0} },
    { ENCODED(0x40,0x62,0x77,0x23,0x4d,0x6a,0x73), cheat_cat_nip, 1, {0} },
    { ENCODED(0x4e,0x66,0x6c,0x74), cheat_meow, 1, {0} },
    { ENCODED(0x40,0x62,0x77,0x23,0x45,0x6a,0x64,0x6b,0x77), cheat_cat_fight, 1, {0} },
    { ENCODED(0x48,0x6a,0x77,0x77,0x7a,0x23,0x4f,0x6a,0x77,0x77,0x66,0x71), cheat_kitty_litter, 1, {0} },
    { ENCODED(0x40,0x71,0x6c,0x73,0x23,0x41,0x76,0x70,0x77,0x66,0x71,0x70), cheat_crop_busters, 1, {0} },
    { ENCODED(0x42,0x6e,0x73,0x6b,0x6a,0x61,0x6a,0x6c,0x76,0x70,0x23,0x42,0x70,0x70,0x62,0x76,0x6f,0x77), cheat_amphibious_assault, 1, {0} },
    { ENCODED(0x4b,0x62,0x6a,0x6f,0x23,0x77,0x6c,0x23,0x77,0x6b,0x66,0x23,0x40,0x6b,0x6a,0x66,0x65), cheat_hail_to_the_chief, 1, {0} },
    { ENCODED(0x40,0x71,0x6a,0x6e,0x70,0x6c,0x6d,0x23,0x57,0x6a,0x67,0x66), cheat_crimson_tide, 1, {0} },
    { ENCODED(0x42,0x6d,0x60,0x6a,0x66,0x6d,0x77,0x23,0x42,0x70,0x77,0x71,0x6c,0x6d,0x62,0x76,0x77,0x70), cheat_ancient_astronauts, 1, {0} },
    { ENCODED(0x49,0x62,0x6a,0x6f,0x23,0x41,0x71,0x66,0x62,0x68), cheat_jail_break, 1, {0} },
    { ENCODED(0x4e,0x76,0x6e,0x6e,0x7a,0x70,0x23,0x51,0x66,0x75,0x66,0x6d,0x64,0x66), cheat_mummys_revenge, 1, {0} },
};
#undef ENCODED

int32_t pharaoh_windows_cheats_debug_requested(const char *command_line)
{
    const char *p = command_line;
    while (p != NULL && *p != '\0') {
        while (*p == ' ' || *p == '\t') ++p;
        const char *const start = p;
        while (*p != '\0' && *p != ' ' && *p != '\t') ++p;
        const size_t length = (size_t)(p - start);
        if (length == 6 && (start[0] == '-' || start[0] == '/') &&
                CompareStringA(LOCALE_INVARIANT, NORM_IGNORECASE, start + 1, 5,
                    "debug", 5) == CSTR_EQUAL) {
            return 1;
        }
    }
    return 0;
}

const uint8_t *pharaoh_windows_cheats_side_show(void)
{
    return &cheats.side_show;
}

PharaohWindowsCheatDebugCells pharaoh_windows_cheats_debug_cells(void)
{
    return (PharaohWindowsCheatDebugCells){&cheats.debug_effect, &cheats.debug_unused,
        &cheats.debug_god};
}

void pharaoh_windows_cheats_set_debug(int32_t enabled)
{
    cheats.cheats_disabled = enabled != 0 ? 0u : 1u;
    if (enabled != 0) log_line("LostTomb: -debug, cheat lock 0x00578C68 cleared\n");
}

/* ---- Hotkey 0x0041D110 operations ---- */
static int16_t hotkey_key_state(void *data, int32_t key)
{
    (void)data;
    return GetAsyncKeyState(key);
}

static void hotkey_screenshot(void *data, const char *name) /* 0x004CEED0 */
{
    (void)pharaoh_windows_startup_host_capture_frame(data, name);
}

static void hotkey_show_cheat_input(void *data) /* 0x0041D3D0 */
{
    PharaohWindowsStartupHost *const host = data;
    pharaoh_window_cheat_input_show(host->text_input.return_pressed,
        &cheats.return_window, cheats.window);
    host->graphics.redraw_requested = 1;
}

void pharaoh_windows_cheats_open(PharaohWindowsStartupHost *host, uint8_t *window)
{
    if (host == NULL || window == NULL) return;
    cheats.host = host;
    cheats.window = window;
    hotkey_show_cheat_input(host);
}

static void hotkey_unlock_all(void *data) /* 0x0041BAE0 on 0x006FDD08 */
{
    pharaoh_windows_startup_host_unlock_campaign(data);
}

static void hotkey_save_profile(void *data) /* 0x00516A20 + 0x0041B8A0 */
{
    pharaoh_windows_startup_host_save_profile(data);
}

void pharaoh_windows_cheats_bind_city(const PharaohWindowsCheatCity *city)
{
    cheats.city = city;
}

/* The -debug cases of the key switch 0x004158D4 (lock 0x00578C68 clear);
   each ends at 0x0041635D like the native. */
static void debug_key(PharaohWindowsStartupHost *host, uint8_t window, uintptr_t key)
{
    const PharaohWindowsCheatCity *const city = cheats.city;
    const int32_t in_city = cheats.ctrl_held != 0 && window == WindowCity;
    switch (key) {
    case 'G': /* 0x0041590B */
        if (in_city && ++cheats.debug_god > 4) cheats.debug_god = 0;
        break;
    case 'H': /* 0x00415955 */
        if (in_city && ++cheats.debug_unused > 3) cheats.debug_unused = 1;
        break;
    case 'J': /* 0x0041599B */
        if (in_city && ++cheats.debug_effect > 4) cheats.debug_effect = 0;
        break;
    case 'K': /* 0x004159E5 */
        if (in_city && cheats.debug_effect != 0 && city != NULL && city->god_effect != NULL) {
            char line[80];
            snprintf(line, sizeof line, "LostTomb: -debug Ctrl+K god %d effect %d\n",
                (int)cheats.debug_god, (int)cheats.debug_effect);
            log_line(line);
            city->god_effect(city->user_data, cheats.debug_god, cheats.debug_unused,
                cheats.debug_effect);
        }
        break;
    case 'A': /* 0x00415F63 */
        if (in_city && city != NULL && city->allow_all != NULL) {
            *city->allow_all ^= 1;
            log_line(*city->allow_all != 0 ? "LostTomb: -debug Ctrl+A every building allowed\n"
                : "LostTomb: -debug Ctrl+A building limits restored\n");
        }
        if (city != NULL && city->refresh_build_menu != NULL)
            city->refresh_build_menu(city->user_data);
        if (cheats.ctrl_held != 0 && host->settings.player_name[0] != '\0' &&
                window != WindowNameInput) {
            pharaoh_windows_startup_host_unlock_campaign(host);
            pharaoh_windows_startup_host_save_profile(host);
        }
        break;
    case VK_NUMPAD2: /* 0x00415FD8: the debug grid 0x00E38E94, 27 below 0 */
        if (--host->settings.debug_grid_overlay < 0) host->settings.debug_grid_overlay = 0x1b;
        host->graphics.redraw_requested = 1;
        break;
    default:
        break;
    }
}

/* The text keys of field 7; other keys keep their window procedure path. */
static int32_t cheat_text_key(PharaohTextInputState *input, uint32_t message,
    uintptr_t key)
{
    if (message == WM_CHAR) {
        if (key >= 0x20 && key <= 0xff) pharaoh_keyboard_character(input, (uint8_t)key);
        return 1;
    }
    if (message != WM_KEYDOWN) return 0;
    switch (key) {
    case VK_RETURN: pharaoh_keyboard_return(input); return 1;
    case VK_BACK: pharaoh_keyboard_backspace(input); return 1;
    case VK_DELETE: pharaoh_keyboard_delete(input); return 1;
    case VK_INSERT: pharaoh_keyboard_insert(input); return 1;
    case VK_LEFT: pharaoh_keyboard_left(input); return 1;
    case VK_RIGHT: pharaoh_keyboard_right(input); return 1;
    case VK_HOME: pharaoh_keyboard_home(input); return 1;
    case VK_END: pharaoh_keyboard_end(input); return 1;
    default: return 0;
    }
}

int32_t pharaoh_windows_cheats_window_message(PharaohWindowsStartupHost *host,
    uint8_t *window, uint32_t message, uintptr_t wparam)
{
    if (host == NULL || window == NULL) return 0;
    cheats.host = host;
    cheats.window = window;
    /* 0x004158E1/0x004162D9: VK_CONTROL down and up. */
    if (message == WM_KEYDOWN && wparam == VK_CONTROL) cheats.ctrl_held = 1;
    if (message == WM_KEYUP && wparam == VK_CONTROL) cheats.ctrl_held = 0;
    if (cheats.cheats_disabled == 0 && message == WM_KEYDOWN &&
            pharaoh_windows_debug_panels_key(wparam) != 0) {
        host->graphics.redraw_requested = 1;
        return 1;
    }
    if (cheats.cheats_disabled == 0 && message == WM_KEYDOWN) debug_key(host, *window, wparam);
    if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN) {
        const uint8_t campaign_loaded = 1;
        const PharaohCityHotkeyState state = { window, &cheats.ctrl_held,
            &campaign_loaded };
        const PharaohCityHotkeyOperations operations = { host,
            hotkey_key_state, hotkey_screenshot, hotkey_show_cheat_input,
            hotkey_unlock_all, hotkey_save_profile };
        if (pharaoh_city_hotkey(&state, &operations, (int32_t)message,
                (int32_t)wparam) != 0) {
            return 1;
        }
    }
    if (*window != WindowCheatInput) return 0;
    PharaohTextInputState *const input = &host->text_input;
    if (*input->active_field != CheatTextField ||
            input->text_buffers[CheatTextField] == NULL) {
        return message == WM_CHAR;
    }
    if (cheat_text_key(input, message, wparam) == 0) return 0;
    host->graphics.redraw_requested = 1;
    return 1;
}

/* ---- Prompt operations of 0x0041D310 ---- */
static void prompt_activate(void *data, int32_t field) /* 0x004CC500 */
{
    pharaoh_text_input_activate(&((PharaohWindowsStartupHost *)data)->text_input, field);
}

static int32_t prompt_focus(void *data, int32_t x, int32_t y) /* 0x00426450 */
{
    const PharaohMouseUpdateState *const m =
        &((PharaohWindowsStartupHost *)data)->game_input->mouse;
    return pharaoh_generic_buttons_get_focus(x, y, &cheats.button, 1,
        m->logical_x, m->logical_y, &cheats.button_focus);
}

static void prompt_warning(void *data, int32_t message) /* 0x004E2970 (m, 0, 0) */
{
    (void)data;
    if (cheats.cells != NULL && cheats.cells->warnings != NULL)
        pharaoh_city_warning_post(cheats.cells->warnings, message);
}

static void prompt_submit(void *data) /* 0x0041D3F0 */
{
    (void)data;
    const PharaohWindowsCheatCells *const c = cheats.cells;
    const PharaohCheatSubmitContext submit = {
        (const uint8_t *)&cheats.return_window, cheats.window,
        c != NULL && c->text != NULL ? c->text : cheats.unbound_text,
        cheats.cheats_enabled, cheats.cheats_disabled,
        cheat_records, CheatRecordCount,
        /* 0x0041D010 counts into the current player record +0x44A0. */
        c != NULL && c->player_value != NULL ? c->player_value : &cheats.execution_scratch
    };
    pharaoh_cheat_submit(&submit);
}

static void prompt_button_off(void *data) /* 0x0041D3A0 */
{
    PharaohWindowsStartupHost *const host = data;
    const PharaohCheatWindowState state = { &host->graphics.ui_origin_x,
        &host->graphics.ui_origin_y, &cheats.focus, &cheats.cheats_enabled,
        NULL, host->text_input.return_pressed, NULL, NULL };
    const PharaohCheatWindowOperations operations = { .user_data = host,
        .warning = prompt_warning, .submit = prompt_submit };
    pharaoh_cheat_window_disable(&state, &operations);
}

static void prompt_button_none(void *data) /* 0x0051F780 */
{
    (void)data;
}

static int32_t prompt_mouse(void *data, int32_t x, int32_t y) /* 0x004261D0 */
{
    PharaohWindowsStartupHost *const host = data;
    const PharaohMouseUpdateState *const m = &host->game_input->mouse;
    cheats.button_input = (PharaohGenericButtonInputState){ .origin_x = x,
        .origin_y = y, .cursor_x = m->logical_x, .cursor_y = m->logical_y,
        .left_down = m->left_button_down, .left_pressed = m->left_button_pressed,
        .left_released = m->left_button_released,
        .right_down = m->right_button_down, .right_pressed = m->right_button_pressed,
        .right_released = m->right_button_released, .action_context = host };
    return pharaoh_generic_buttons_handle_mouse(&cheats.button_input, &cheats.button, 1);
}

/* ---- Prompt drawing 0x0041D210 over the city UI's window leaves. The
   layout-aware leaves 0x004D62F0/0x004D63D0/0x004D65B0 take the UI origin,
   which places them at the plain 0x004CCBB0/0x00536C30/0x00536A30 points. ---- */
typedef struct CheatPromptDraw {
    PharaohWindowsStartupHost *host;
    PharaohWindowDrawOperations window;
} CheatPromptDraw;

static void draw_panel(void *data, int32_t x, int32_t y, int32_t w, int32_t h)
{
    const CheatPromptDraw *const d = data;
    d->window.panel(d->window.user_data, x, y, w, h);
}

static void draw_inner_panel(void *data, int32_t x, int32_t y, int32_t w, int32_t h)
{
    const CheatPromptDraw *const d = data;
    d->window.inner_panel(d->window.user_data, x, y, w, h,
        d->host->graphics.ui_origin_x, d->host->graphics.ui_origin_y);
}

static void draw_border(void *data, int32_t style, int32_t x, int32_t y, int32_t w,
    int32_t h, uint32_t focused)
{
    const CheatPromptDraw *const d = data;
    d->window.border(d->window.user_data, style, x, y, w, h, (int32_t)focused,
        d->host->graphics.ui_origin_x, d->host->graphics.ui_origin_y);
}

static void draw_text(void *data, int32_t group, int32_t entry, int32_t x, int32_t y,
    int32_t font, uint16_t color)
{
    const CheatPromptDraw *const d = data;
    d->window.text(d->window.user_data, group, entry, x, y, font, color,
        d->host->graphics.ui_origin_x, d->host->graphics.ui_origin_y);
}

/* 0x004CC540 over the host text input, as the saved list resets it. */
static void draw_cursor_reset(void *data)
{
    const CheatPromptDraw *const d = data;
    pharaoh_text_cursor_reset(&d->host->text_input);
}

static void draw_raw_text(void *data, const char *text, int32_t x, int32_t y,
    int32_t font, uint16_t color)
{
    const CheatPromptDraw *const d = data;
    d->window.string(d->window.user_data, (const uint8_t *)text, x, y, font, color);
}

static void draw_caret(void *data, int32_t x, int32_t y, int32_t color)
{
    const CheatPromptDraw *const d = data;
    pharaoh_windows_startup_host_draw_text_caret(d->host, x, y, (uint16_t)color);
}

static const PharaohCheatWindowOperations prompt_operations = {
    .input_activate = prompt_activate, .buttons_focus = prompt_focus,
    .buttons_mouse = prompt_mouse, .warning = prompt_warning,
    .submit = prompt_submit
};

int32_t pharaoh_windows_cheats_frame(PharaohWindowsStartupHost *host,
    uint8_t *window, const PharaohWindowsCheatCells *cells)
{
    if (host == NULL || window == NULL || *window != WindowCheatInput ||
            host->game_input == NULL) {
        return 0;
    }
    cheats.host = host;
    cheats.window = window;
    cheats.cells = cells;
    char *const text = cells != NULL && cells->text != NULL ? cells->text : cheats.unbound_text;
    if (host->text_input.text_buffers[CheatTextField] != text) {
        /* 0x00540B50: field 7 is the 256-character buffer 0x007027EC,
           280 pixels wide, punctuation allowed, small font 0x00F56F84. */
        pharaoh_text_input_field_initialize(&host->text_input, CheatTextField,
            text, CheatTextLength, CheatTextWidth, 0,
            host->sprite_tags[SmallFontTag].image_index);
    }
    /* 0x0057C560: one 150 x 30 button, left 0x0041D3A0, right 0x0051F780,
       trigger 1 with parameters 1 and 0. */
    cheats.button = (PharaohGenericButton){ .bounds = { 0, 0, 0x96, 0x1e },
        .left_action = prompt_button_off, .right_action = prompt_button_none,
        .trigger = 1, .primary_parameter = 1, .secondary_parameter = 0 };
    const PharaohCheatWindowState state = { &host->graphics.ui_origin_x,
        &host->graphics.ui_origin_y, &cheats.focus, &cheats.cheats_enabled, text,
        host->text_input.return_pressed,
        (const int32_t *)(const void *)&host->sprite_tags[NormalFontTag].image_index,
        (const int32_t *)(const void *)&host->sprite_tags[InputFontTag].image_index };
    CheatPromptDraw draw = { host, { 0 } };
    if (pharaoh_windows_city_ui_bind_window_draw(host, &draw.window) != 0 &&
            draw.window.panel != NULL && draw.window.inner_panel != NULL &&
            draw.window.border != NULL && draw.window.text != NULL &&
            draw.window.string != NULL) {
        const PharaohCheatWindowOperations drawing = { .user_data = &draw,
            .panel = draw_panel, .inner_panel = draw_inner_panel,
            .border = draw_border, .text = draw_text,
            .cursor_reset = draw_cursor_reset, .raw_text = draw_raw_text,
            .cursor = draw_caret };
        pharaoh_cheat_window_draw(&state, &drawing); /* 0x0041D210 */
    }
    PharaohCheatWindowOperations operations = prompt_operations;
    operations.user_data = host;
    pharaoh_cheat_window_handle_input(&state, &operations); /* 0x0041D310 */
    if (*window != WindowCheatInput) host->graphics.redraw_requested = 1;
    cheats.cells = NULL;
    return 1;
}

const int32_t *pharaoh_windows_cheats_ctrl_held(void)
{
    return &cheats.ctrl_held;
}
