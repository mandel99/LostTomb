#ifndef PHARAOH_PLATFORM_WINDOWS_DEBUG_PANELS_H
#define PHARAOH_PLATFORM_WINDOWS_DEBUG_PANELS_H

#include <stdint.h>

struct PharaohWindowsStartupHost;
struct PharaohSavedSceneStorage;
struct PharaohCityViewContext;

/* Under -debug: F1 walker, F2 city, F3 evolution and F4 building panel
   toggles. Returns 1 for one of those keys. */
int32_t pharaoh_windows_debug_panels_key(uintptr_t key);

/* The city-window panels after the sidebar, in the 0x004D75D0 order: city
   0x00534610, evolution 0x00534DF0, building 0x00535080, walker 0x00536120.
   selected_grid is the hovered tile cell 0x00BCA2C4 the panels write. */
void pharaoh_windows_debug_panels_draw(struct PharaohWindowsStartupHost *host,
    const struct PharaohSavedSceneStorage *saved,
    const struct PharaohCityViewContext *view, int32_t *selected_grid);

#endif
