#ifndef PHARAOH_PLATFORM_WINDOWS_ADVISORS_H
#define PHARAOH_PLATFORM_WINDOWS_ADVISORS_H

#include <stdint.h>

#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/scenario/mission_scene.h"

/* Host owner of the advisor window (window 7): open 0x0040A0E0, tab action
   0x0040B4E0, background 0x00520EA0, foreground 0x00521060 and the window 7
   branch of the input dispatcher 0x004D8310. */
typedef struct PharaohWindowsAdvisors PharaohWindowsAdvisors;

PharaohWindowsAdvisors *pharaoh_windows_advisors_create(PharaohWindowsStartupHost *host,
    PharaohMissionScene *scene, PharaohWindowsSimulation *simulation, uint8_t *current_window);
void pharaoh_windows_advisors_destroy(PharaohWindowsAdvisors *advisors);

/* Native 0x0040A0E0 for the advisor in the button parameter (D3B198). */
void pharaoh_windows_advisors_open(void *advisors);

/* Windows drawn by the advisor owner: 7, labor priority 0x2A and the request
   dialogs 0x2C salary, 0x2D donate, 0x2E gift. */
int pharaoh_windows_advisors_owns_window(uint8_t window);

/* Window 7 frame: background, foreground and input. Returns 0 when the
   window cannot be drawn (no draw owners yet). */
int32_t pharaoh_windows_advisors_frame(PharaohWindowsAdvisors *advisors,
    int32_t mouse_x, int32_t mouse_y);

#endif
