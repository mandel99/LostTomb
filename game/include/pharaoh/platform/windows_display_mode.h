#ifndef PHARAOH_PLATFORM_WINDOWS_DISPLAY_MODE_H
#define PHARAOH_PLATFORM_WINDOWS_DISPLAY_MODE_H

#include <stdint.h>

#include "pharaoh/ui/window_procedure_keys.h"

struct PharaohWindowsStartupHost;
struct PharaohCityViewContext;

/* The display-mode owner of the host: the F5..F9 arms of the native key
   owner 0x004158BA, the session re-creation 0x004D01E0/0x004CFDC0/0x00414BD0/
   0x004D0220 behind them and the confirmation window WindowDisplayConfirm (0x00402DA0,
   0x00402DE0, 0x00402E10, 0x00534540, 0x005345A0). */

/* Binds the window cell 0x00E38DDA the confirmation window switches. */
void pharaoh_windows_display_mode_bind(struct PharaohWindowsStartupHost *host,
    uint8_t *current_window);

/* The running mission's city view and its external-image cell 0x01265170,
   both resized by 0x00414BD0. Releasing drops them when they are still the
   bound mission's. */
void pharaoh_windows_display_mode_bind_mission(
    struct PharaohCityViewContext *city_view, uint8_t **external_pixels);
void pharaoh_windows_display_mode_release_mission(uint8_t **external_pixels);

/* Fills the display operations and cells of a key context. */
void pharaoh_windows_display_mode_bind_keys(struct PharaohWindowsStartupHost *host,
    PharaohWindowKeyOperations *operations, PharaohWindowKeyContext *context);

/* The display change of the movie loop 0x00413690 (0x004D01E0, 0x004CFDC0,
   0x00414BD0, 0x004E2AB0, 0x004D0220, 0x00402DA0): the owners of the F-key
   path, with the host as user data. The loop runs it only while 0x00E38E5C
   is set; the host session stays windowed, so it is bound but not reached. */
struct PharaohVideoLoopOperations;
void pharaoh_windows_display_mode_bind_video(struct PharaohVideoLoopOperations *loop);

/* WM_KEYDOWN VK_F5 and VK_F7..VK_F9 when no mission key table is bound.
   Returns 1 with the procedure's result when the key was handled. */
int32_t pharaoh_windows_display_mode_key(struct PharaohWindowsStartupHost *host,
    void *window, uint32_t key, intptr_t lparam, intptr_t *result);

/* One frame of WindowDisplayConfirm: draw, focus, the OK button and the timeout. */
void pharaoh_windows_display_mode_confirmation_frame(
    struct PharaohWindowsStartupHost *host, int32_t mouse_x, int32_t mouse_y,
    uint8_t left_pressed, uint8_t right_pressed);

#endif
