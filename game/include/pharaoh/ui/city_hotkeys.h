#ifndef PHARAOH_UI_CITY_HOTKEYS_H
#define PHARAOH_UI_CITY_HOTKEYS_H

#include <stdint.h>

typedef struct PharaohCityHotkeyOperations {
    void *user_data;
    int16_t (*async_key_state)(void *, int32_t key);    /* GetAsyncKeyState, IAT 0x0056F1E4 */
    void (*screenshot)(void *, const char *name);        /* 0x004CEED0 */
    void (*show_cheat_input)(void *);                    /* 0x0041D3D0 */
    void (*unlock_all)(void *);                          /* 0x0041BAE0 on 0x006FDD08 */
    void (*save_profile)(void *);                        /* 0x00516A20 + 0x0041B8A0 */
} PharaohCityHotkeyOperations;

typedef struct PharaohCityHotkeyState {
    const uint8_t *current_window;       /* 0x00E38DDA */
    const int32_t *cheats_allowed;       /* 0x00E92E20 */
    const uint8_t *campaign_loaded;      /* 0x00E38E74 */
} PharaohCityHotkeyState;

/* Complete typed C translation of Pharaoh.exe 0x0041D110: in the city window
   Alt+1/Alt+2 (WM_SYSKEYDOWN) save screenshots; with cheats allowed, Alt+C
   opens the cheat prompt and Alt+F unlocks every mission (not in window
   WindowNameInput). Returns AL 1 when a cheat key was handled; the upper EAX bytes
   are left from GetAsyncKeyState and the only caller (0x00414DC9) ignores
   the result. */
uint8_t pharaoh_city_hotkey(const PharaohCityHotkeyState *s,
    const PharaohCityHotkeyOperations *o, int32_t message, int32_t key);

#endif
