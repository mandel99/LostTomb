#ifndef PHARAOH_EVENTS_EVENT_MANAGER_INIT_H
#define PHARAOH_EVENTS_EVENT_MANAGER_INIT_H

#include <stdint.h>

#include "pharaoh/editor/event_list.h"
#include "pharaoh/runtime/crt_eh_vector.h"

typedef struct PharaohEventManagerInitContext {
    const PharaohCrtEhVectorHost *eh_host;     /* 0x00561441 */
    PharaohCrtElementCallback construct_event; /* 0x00448960 */
    PharaohCrtElementCallback destroy_event;   /* 0x0051F780 (no-op) */
    void *element_context;
} PharaohEventManagerInitContext;

/* Complete typed C translation of Pharaoh.exe 0x0044BA20 (thiscall
   constructor): 150 events of 0x7C bytes at +4 get their index in WORD +0,
   count +0 = 0, DWORD +0x48AC = -1, +0x48B0 = 0; the invasion record at
   +0x43D4 is reset with type BYTE 2; BYTEs +0x48B4/+0x48B5 cleared. */
uint8_t *pharaoh_event_manager_construct(const PharaohEventManagerInitContext *c,
    uint8_t *manager);

#endif
