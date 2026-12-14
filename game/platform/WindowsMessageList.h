#pragma once

#include <stdint.h>

struct WindowsStartupHost;
struct MissionScene;
struct WindowsSimulation;

/* Window 0x11, the city message list the sidebar Messages button 0x00406020
   opens. One frame of 0x004D6B60 for it: the background 0x004E1870 on a
   redraw request (0x004D71C0), the foreground 0x004E1A50 (0x004D75D0) and
   the input 0x004E1E10 (0x004D8310), over the frozen city. `window` is the
   live window byte 0x00E38DDA. Returns 0 while an owner is missing; the
   reason is logged once. */
int32_t WindowsMessageListFrame(struct WindowsStartupHost *host,
    struct MissionScene *scene,struct WindowsSimulation *simulation,
    uint8_t *window,uint8_t redraw);
