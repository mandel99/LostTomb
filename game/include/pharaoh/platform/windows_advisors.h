#ifndef PHARAOH_PLATFORM_WINDOWS_ADVISORS_H
#define PHARAOH_PLATFORM_WINDOWS_ADVISORS_H

#include <stdint.h>

#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/runtime/camera_scroll.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/scenario/mission_scene.h"

/* Host owner of the advisor window (window 7): open 0x0040A0E0, tab action
   0x0040B4E0, background 0x00520EA0, foreground 0x00521060 and the window 7
   branch of the input dispatcher 0x004D8310. */
typedef struct PharaohWindowsAdvisors PharaohWindowsAdvisors;

PharaohWindowsAdvisors *pharaoh_windows_advisors_create(PharaohWindowsStartupHost *host,
    PharaohMissionScene *scene, PharaohWindowsSimulation *simulation, uint8_t *current_window);
void pharaoh_windows_advisors_destroy(PharaohWindowsAdvisors *advisors);
/* Runtime cells of the world map: the 51 animation slots due this frame
   (0x00605B38, 0x0040F270) that the banners advance through 0x0052F790, and
   the image draw state whose crop is the map view (0x00D3B56C/0x00D3B568
   scroll, 0x00D3B574/0x00D3B570 size) that 0x0053E590 applies to the
   background 0x00F56DB4 in windows 0x14 and 0x15, and the image clip
   (0x00D3B55C/0x00D3B554/0x00D3B558/0x00D3B550) the map narrows to its insets. */
struct PharaohImageDrawState;
struct PharaohSpriteClipState;
void pharaoh_windows_advisors_bind_runtime_cells(PharaohWindowsAdvisors *advisors,
    const uint8_t *animation_due, struct PharaohImageDrawState *image_state,
    struct PharaohSpriteClipState *image_clip);

/* The victory cheat flag 0x00E38DD7 that 0x004EA770 clears. */
void pharaoh_windows_advisors_bind_victory_cheated(PharaohWindowsAdvisors *advisors,
    uint8_t *cheated);

/* Native 0x0040A0E0 for the advisor in the button parameter (D3B198). */
void pharaoh_windows_advisors_open(void *advisors);
/* The open context the advisor hotkeys 0x00416990 pass to 0x0040A0E0, after
   binding the advisor initialize owners; NULL while they are unbound. */
struct PharaohAdvisorOpenContext;
const struct PharaohAdvisorOpenContext *pharaoh_windows_advisors_hotkey_context(
    PharaohWindowsAdvisors *advisors);

/* Windows drawn by the advisor owner: 7, labor priority 0x2A and the request
   dialogs 0x2C salary, 0x2D donate, 0x2E gift. */
int pharaoh_windows_advisors_owns_window(uint8_t window);

/* Window 7 frame: background, foreground and input. Returns 0 when the
   window cannot be drawn (no draw owners yet). The world map (window 0x14)
   scrolls by the edge direction 0x004CF660 of `scroll`. */
int32_t pharaoh_windows_advisors_frame(PharaohWindowsAdvisors *advisors,
    int32_t mouse_x, int32_t mouse_y, const PharaohCameraScrollInput *scroll);

/* The cells the editor sidebar's Kingdom button 0x0040B590 enters the
   empire editor (window 0x15) with; NULL while the world map is unbound. */
struct PharaohEditorCityRouteLiveContext;
const struct PharaohEditorCityRouteLiveContext *pharaoh_windows_advisors_editor_route(
    PharaohWindowsAdvisors *advisors);
/* 0x004264D0 with the callback 0x0051F780 and mode 1 over the advisors'
   popup window, for the editor windows of the city UI. */
void pharaoh_windows_advisors_editor_popup(void *advisors, int32_t message);
/* The owner of the empire file slot load 0x00444270 the empire editor's
   Reset (0x004074C0) runs; NULL leaves it logged. */
void pharaoh_windows_advisors_bind_empire_load(PharaohWindowsAdvisors *advisors,
    void (*load)(void *owner, int32_t slot), void *owner);

#endif
