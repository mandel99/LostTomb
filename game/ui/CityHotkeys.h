#pragma once

#include <stdint.h>

typedef struct CityHotkeyOperations {
    void *userData;
    int16_t (*asyncKeyState)(void *, int32_t key);    /* GetAsyncKeyState, IAT 0x0056F1E4 */
    void (*screenshot)(void *, const char *name);        /* 0x004CEED0 */
    void (*showCheatInput)(void *);                    /* 0x0041D3D0 */
    void (*unlockAll)(void *);                          /* 0x0041BAE0 on 0x006FDD08 */
    void (*saveProfile)(void *);                        /* 0x00516A20 + 0x0041B8A0 */
} CityHotkeyOperations;

typedef struct CityHotkeyState {
    const uint8_t *currentWindow;       /* 0x00E38DDA */
    const int32_t *cheatsAllowed;       /* 0x00E92E20 */
    const uint8_t *campaignLoaded;      /* 0x00E38E74 */
} CityHotkeyState;

/* Complete typed C translation of Pharaoh.exe 0x0041D110: in the city window
   Alt+1/Alt+2 (WM_SYSKEYDOWN) save screenshots; with cheats allowed, Alt+C
   opens the cheat prompt and Alt+F unlocks every mission (not in window
   WindowNameInput). Returns AL 1 when a cheat key was handled; the upper EAX bytes
   are left from GetAsyncKeyState and the only caller (0x00414DC9) ignores
   the result. */
uint8_t CityHotkey(const CityHotkeyState *s,
    const CityHotkeyOperations *o, int32_t message, int32_t key);
