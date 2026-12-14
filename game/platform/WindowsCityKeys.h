#pragma once

#include <stdint.h>

struct WindowsStartupHost;
struct MissionScene;
struct WindowsSimulation;
struct WindowsAdvisors;
struct WindowsCityConstruction;

/* The mission owners behind the ordinary keys of the window procedure
   0x00414CD0 (WindowProcedureKeyboard). */
typedef struct WindowsCityKeyCity {
    struct MissionScene *scene;
    struct WindowsSimulation *simulation;
    struct WindowsAdvisors *advisors;
    uint8_t *currentWindow;  /* 0x00E38DDA */
    uint8_t *gamePaused;     /* 0x00E38E60, read by the tick gate 0x004DDCB0 */
    /* The unit selection cells of the map click; NULL leaves the command
       windows without a selected unit. */
    struct WindowsCityConstruction *construction;
    /* M freezes the footprint 0x00605A5C the construction reads; H in the
       editor toggles 0x006DE515 the city ground reads (NULL: private). */
    uint8_t *selectionLocked;
    uint8_t *alternateOverlay;
} WindowsCityKeyCity;

/* Binds the running mission (NULL unbinds it). */
void WindowsCityKeysBind(struct WindowsStartupHost *host,
    const WindowsCityKeyCity *city);

/* The arrow and page keys of the file dialogs, the map selection and the
   player selection scroll the lists of this startup dispatch, through the
   owners its arrow buttons use (0x00402980, 0x0041F460, 0x00516890). */
struct WindowsStartupDispatch;
void WindowsCityKeysBindLists(struct WindowsStartupDispatch *dispatch);

/* The left press of the unit command windows 0x1E/0x49/0x1F/0x20 over the
   map cells 0x00BCA2C8/0x00BCA2CC: their target owners 0x0040C440,
   0x0040C570, 0x0040BA40 and 0x0040B830. Inert while a unit owner is unbound. */
void WindowsCityKeysUnitTarget(struct WindowsStartupHost *host,
    uint8_t window, const int32_t *mapX, const int32_t *mapY);

/* The same unit owners for the legion, transport and warship panels of the
   building information window. Returns 0 while one of them is unbound. */
struct NativeLegionOrderContext;
struct FerryMapContext;
struct UnitCommandUiContext;
int32_t WindowsCityKeysUnitCommands(struct WindowsStartupHost *host,
    struct NativeLegionOrderContext *orders, struct FerryMapContext *shore,
    struct UnitCommandUiContext *units);

/* Runs WM_KEYDOWN, WM_KEYUP, WM_CHAR and WM_SYSKEYDOWN through the keyboard
   owner while a mission is bound. Returns 1 and stores the procedure result
   when it handled the message; 0 leaves the message to the host. VK_ESCAPE
   (the host's quit confirmation) and the display keys VK_F5..VK_F9 stay
   with the host. */
int32_t WindowsCityKeysMessage(struct WindowsStartupHost *host,
    void *window, uint32_t message, uintptr_t wparam, intptr_t lparam,
    intptr_t *result);

/* The unit cells the frame cursor 0x004D6B60 reads in the legion, transport
   and warship command windows; 0 while the unit commands are unbound. */
struct GameFrameLiveState;
int32_t WindowsCityKeysFrameCursor(struct GameFrameLiveState *frame,
    const int32_t *mapX, const int32_t *mapY);
/* The editor's map refresh 0x00406090 (Alt+Z and the last Resets row). */
void WindowsCityKeysRefreshEditor(struct WindowsStartupHost *host);
/* The bound city's tomb overlay refresh 0x00547A60, or NULL. */
const struct CityOverlayRefreshContext *WindowsCityKeysTombOverlay(void);
