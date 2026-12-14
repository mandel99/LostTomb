#pragma once

#include <stdint.h>

#include "editor/EventList.h"
#include "runtime/CrtEhVector.h"

typedef struct EventManagerInitContext {
    const CrtEhVectorHost *ehHost;     /* 0x00561441 */
    CrtElementCallback constructEvent; /* 0x00448960 */
    CrtElementCallback destroyEvent;   /* 0x0051F780 (no-op) */
    void *elementContext;
} EventManagerInitContext;

/* Complete typed C translation of Pharaoh.exe 0x0044BA20 (thiscall
   constructor): 150 events of 0x7C bytes at +4 get their index in WORD +0,
   count +0 = 0, DWORD +0x48AC = -1, +0x48B0 = 0; the invasion record at
   +0x43D4 is reset with type BYTE 2; BYTEs +0x48B4/+0x48B5 cleared. */
uint8_t *EventManagerConstruct(const EventManagerInitContext *c,
    uint8_t *manager);
