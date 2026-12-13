#ifndef PHARAOH_PLATFORM_WINDOWS_CITY_KEYS_H
#define PHARAOH_PLATFORM_WINDOWS_CITY_KEYS_H

#include <stdint.h>

struct PharaohWindowsStartupHost;
struct PharaohMissionScene;
struct PharaohWindowsSimulation;
struct PharaohWindowsAdvisors;
struct PharaohWindowsCityConstruction;

/* The mission owners behind the ordinary keys of the window procedure
   0x00414CD0 (pharaoh_window_procedure_keyboard). */
typedef struct PharaohWindowsCityKeyCity {
    struct PharaohMissionScene *scene;
    struct PharaohWindowsSimulation *simulation;
    struct PharaohWindowsAdvisors *advisors;
    uint8_t *current_window;  /* 0x00E38DDA */
    uint8_t *game_paused;     /* 0x00E38E60, read by the tick gate 0x004DDCB0 */
    /* The unit selection cells of the map click; NULL leaves the command
       windows without a selected unit. */
    struct PharaohWindowsCityConstruction *construction;
    /* M freezes the footprint 0x00605A5C the construction reads; H in the
       editor toggles 0x006DE515 the city ground reads (NULL: private). */
    uint8_t *selection_locked;
    uint8_t *alternate_overlay;
} PharaohWindowsCityKeyCity;

/* Binds the running mission (NULL unbinds it). */
void pharaoh_windows_city_keys_bind(struct PharaohWindowsStartupHost *host,
    const PharaohWindowsCityKeyCity *city);

/* The arrow and page keys of the file dialogs, the map selection and the
   player selection scroll the lists of this startup dispatch, through the
   owners its arrow buttons use (0x00402980, 0x0041F460, 0x00516890). */
struct PharaohWindowsStartupDispatch;
void pharaoh_windows_city_keys_bind_lists(struct PharaohWindowsStartupDispatch *dispatch);

/* The left press of the unit command windows 0x1E/0x49/0x1F/0x20 over the
   map cells 0x00BCA2C8/0x00BCA2CC: their target owners 0x0040C440,
   0x0040C570, 0x0040BA40 and 0x0040B830. Inert while a unit owner is unbound. */
void pharaoh_windows_city_keys_unit_target(struct PharaohWindowsStartupHost *host,
    uint8_t window, const int32_t *map_x, const int32_t *map_y);

/* The same unit owners for the legion, transport and warship panels of the
   building information window. Returns 0 while one of them is unbound. */
struct PharaohNativeLegionOrderContext;
struct PharaohFerryMapContext;
struct PharaohUnitCommandUiContext;
int32_t pharaoh_windows_city_keys_unit_commands(struct PharaohWindowsStartupHost *host,
    struct PharaohNativeLegionOrderContext *orders, struct PharaohFerryMapContext *shore,
    struct PharaohUnitCommandUiContext *units);

/* Runs WM_KEYDOWN, WM_KEYUP, WM_CHAR and WM_SYSKEYDOWN through the keyboard
   owner while a mission is bound. Returns 1 and stores the procedure result
   when it handled the message; 0 leaves the message to the host. VK_ESCAPE
   (the host's quit confirmation) and the display keys VK_F5..VK_F9 stay
   with the host. */
int32_t pharaoh_windows_city_keys_message(struct PharaohWindowsStartupHost *host,
    void *window, uint32_t message, uintptr_t wparam, intptr_t lparam,
    intptr_t *result);

/* The unit cells the frame cursor 0x004D6B60 reads in the legion, transport
   and warship command windows; 0 while the unit commands are unbound. */
struct PharaohGameFrameLive;
int32_t pharaoh_windows_city_keys_frame_cursor(struct PharaohGameFrameLive *frame,
    const int32_t *map_x, const int32_t *map_y);
/* The editor's map refresh 0x00406090 (Alt+Z and the last Resets row). */
void pharaoh_windows_city_keys_refresh_editor(struct PharaohWindowsStartupHost *host);
/* The bound city's tomb overlay refresh 0x00547A60, or NULL. */
const struct PharaohCityOverlayRefreshContext *pharaoh_windows_city_keys_tomb_overlay(void);

#endif
