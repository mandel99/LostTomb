#pragma once

#include <stdint.h>

#include "ui/WindowProcedureKeys.h"

struct WindowsStartupHost;
struct CityViewContext;

/* The display-mode owner of the host: the F5..F9 arms of the native key
   owner 0x004158BA, the session re-creation 0x004D01E0/0x004CFDC0/0x00414BD0/
   0x004D0220 behind them and the confirmation window WindowDisplayConfirm (0x00402DA0,
   0x00402DE0, 0x00402E10, 0x00534540, 0x005345A0). */

/* Binds the window cell 0x00E38DDA the confirmation window switches. */
void WindowsDisplayModeBind(struct WindowsStartupHost *host,
    uint8_t *currentWindow);

/* The running mission's city view and its external-image cell 0x01265170,
   both resized by 0x00414BD0. Releasing drops them when they are still the
   bound mission's. */
void WindowsDisplayModeBindMission(
    struct CityViewContext *cityView, uint8_t **externalPixels);
void WindowsDisplayModeReleaseMission(uint8_t **externalPixels);

/* Fills the display operations and cells of a key context. */
void WindowsDisplayModeBindKeys(struct WindowsStartupHost *host,
    WindowKeyOperations *operations, WindowKeyContext *context);

/* The display change of the movie loop 0x00413690 (0x004D01E0, 0x004CFDC0,
   0x00414BD0, 0x004E2AB0, 0x004D0220, 0x00402DA0): the owners of the F-key
   path, with the host as user data. The loop runs it only while 0x00E38E5C
   is set; the host session stays windowed, so it is bound but not reached. */
struct VideoLoopOperations;
void WindowsDisplayModeBindVideo(struct VideoLoopOperations *loop);

/* WM_KEYDOWN VK_F5 and VK_F7..VK_F9 when no mission key table is bound.
   Returns 1 with the procedure's result when the key was handled. */
int32_t WindowsDisplayModeKey(struct WindowsStartupHost *host,
    void *window, uint32_t key, intptr_t lparam, intptr_t *result);

/* One frame of WindowDisplayConfirm: draw, focus, the OK button and the timeout. */
void WindowsDisplayModeConfirmationFrame(
    struct WindowsStartupHost *host, int32_t mouseX, int32_t mouseY,
    uint8_t leftPressed, uint8_t rightPressed);
