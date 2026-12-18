#pragma once

#include <stdint.h>

struct WindowsStartupHost;
struct SavedSceneStorage;
struct CityViewContext;
struct MissionScene;

/* Under -debug, with Ctrl held in the city window: the digit keys 1 walker,
   2 city, 3 evolution and 4 building panel toggles. Returns 1 for one of
   those keys. */
int32_t WindowsDebugPanelsKey(uintptr_t key);

/* The city-window panels after the sidebar, in the 0x004D75D0 order: city
   0x00534610, evolution 0x00534DF0, building 0x00535080, walker 0x00536120.
   selectedGrid is the hovered tile cell 0x00BCA2C4 the panels write. */
void WindowsDebugPanelsDraw(struct WindowsStartupHost *host,
    struct MissionScene *scene,
    const struct SavedSceneStorage *saved,
    const struct CityViewContext *view, int32_t *selectedGrid);
