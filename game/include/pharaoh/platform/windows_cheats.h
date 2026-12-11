#ifndef PHARAOH_PLATFORM_WINDOWS_CHEATS_H
#define PHARAOH_PLATFORM_WINDOWS_CHEATS_H

#include <stdint.h>

struct PharaohWindowsStartupHost;
struct PharaohCityWarningContext;

/* The scene cells the cheat prompt and its callbacks write. A NULL cell
   leaves the cheat that needs it unhosted (it is logged, not invented). */
typedef struct PharaohWindowsCheatCells {
    char *text;               /* 0x007027EC, text field 7 (256 characters) */
    uint8_t *force_win;       /* 0x00E38DD8 */
    uint8_t *victory_cheated; /* 0x00E38DD7 */
    int32_t *treasury;        /* current player record +0x0C (0x00EA187C) */
    int32_t *player_value;    /* current player record +0x44A0 (0x00EA5D10) */
    struct PharaohCityWarningContext *warnings; /* 0x004E2970 */
    /* The god, disaster, crime and mummy cheats; NULL leaves them unhosted. */
    const struct PharaohCheatEventOperations *events;
} PharaohWindowsCheatCells;

/* The command-line switch -debug clears the release lock byte 0x00578C68
   (1 in the shipped data, never written by the game), which unlocks the
   cheat records without the allowed flag. Off by default. */
int32_t pharaoh_windows_cheats_debug_requested(const char *command_line);
void pharaoh_windows_cheats_set_debug(int32_t enabled);
/* The Side Show cheat byte 0x007027E1, read by the hippo walker action. */
const uint8_t *pharaoh_windows_cheats_side_show(void);

/* The -debug god-effect cells the city keys cycle; the mission status lines
   0x0051F790 read them. */
typedef struct PharaohWindowsCheatDebugCells {
    const int32_t *effect;   /* 0x00605A00 */
    const int32_t *argument; /* 0x00605A04 */
    const int32_t *god;      /* 0x00605A08 */
} PharaohWindowsCheatDebugCells;
PharaohWindowsCheatDebugCells pharaoh_windows_cheats_debug_cells(void);
/* The Ctrl cell 0x00E92E20; the editor paint 0x00478440 revalidates at
   once while it is set. */
const int32_t *pharaoh_windows_cheats_ctrl_held(void);

/* Window procedure 0x00414CD0 parts: the Ctrl cell 0x00E92E20 (key 0x11
   down/up), the hotkey 0x0041D110 before the message switch (Ctrl+Alt+C in
   the city opens the prompt 0x0041D3D0) and, while window 0x55 is open, the
   keyboard of text field 7. Returns 1 when the message was consumed. */
int32_t pharaoh_windows_cheats_window_message(struct PharaohWindowsStartupHost *host,
    uint8_t *window, uint32_t message, uintptr_t wparam);

/* The city cells of the -debug keys of 0x00414CD0's key switch 0x004158D4:
   Ctrl+G/H/J cycle the god 0x00605A08 (0..4), the unused argument
   0x00605A04 (1..3) and the effect 0x00605A00 (0..4), Ctrl+K runs the god
   effect 0x004C47A0 with them, Ctrl+A toggles 0x00605A0C (every building
   allowed) and refreshes the build menu (0x00404350, 0x004051A0). NULL
   leaves those keys inert, as outside a city. */
typedef struct PharaohWindowsCheatCity {
    void *user_data;
    int32_t *allow_all; /* 0x00605A0C */
    void (*god_effect)(void *user_data, int32_t god, int32_t unused, int32_t forced);
    void (*refresh_build_menu)(void *user_data);
    /* Hippo Stomp 0x0041CD00 at the hovered tile; 0 when unbound. */
    int (*hippo_stomp)(void *user_data);
    /* Ancient Astronauts 0x0041CC80; 0 when unbound. */
    int (*ancient_astronauts)(void *user_data);
    /* mockattack1 0x00446530 (1) and mockattack2 0x004465A0 (2); 0 when unbound. */
    int (*mock_attack)(void *user_data, int which);
} PharaohWindowsCheatCity;
void pharaoh_windows_cheats_bind_city(const PharaohWindowsCheatCity *city);

/* The prompt action 0x0041D3D0 the hotkey runs; diagnostics call it directly. */
void pharaoh_windows_cheats_open(struct PharaohWindowsStartupHost *host, uint8_t *window);

/* Window 0x55: 0x004D71C0 draws no background for it, 0x004D75D0 draws the
   prompt 0x0041D210 and the input dispatch runs 0x0041D310. */
int32_t pharaoh_windows_cheats_frame(struct PharaohWindowsStartupHost *host,
    uint8_t *window, const PharaohWindowsCheatCells *cells);

#endif
