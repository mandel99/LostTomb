#pragma once

#include <stdint.h>

typedef struct ResourceAvailableContext {
    void *userData;
    uint32_t (*sells)(void *, int32_t resource);        /* 0x00443A80 any city sells */
    uint32_t (*canGet)(void *, int32_t resource);      /* 0x00443820 our city can get */
    const int16_t *allowWeaponsmith;                   /* 0x00784D32 */
    const int16_t *allowChariotMaker;                   /* 0x00784D34 */
} ResourceAvailableContext;

/* Complete typed C translation of Pharaoh.exe 0x00442870: whether
   `resource` can be obtained by trade or from its raw material (2->9, 9->1,
   10->0x1D, 0xD->0xB, 0xF->0xE, 0x11->0x10, 0x13->0x12, 0x17->0x16,
   0x1C->0x14, 0x21->0x20). 0xC needs 9 and 0xB, 0x22 needs 0x1F and 0xD
   unless sold. AL result. */
uint8_t ResourceAvailable(const ResourceAvailableContext *c, int32_t resource);
