#ifndef PHARAOH_COMMERCE_RESOURCE_AVAILABILITY_H
#define PHARAOH_COMMERCE_RESOURCE_AVAILABILITY_H

#include <stdint.h>

typedef struct PharaohResourceAvailabilityContext {
    void *user_data;
    uint32_t (*sells)(void *, int32_t resource);        /* 0x00443A80 any city sells */
    uint32_t (*can_get)(void *, int32_t resource);      /* 0x00443820 our city can get */
    const int16_t *allow_resource_0a;                   /* 0x00784D32 */
    const int16_t *allow_resource_1c;                   /* 0x00784D34 */
} PharaohResourceAvailabilityContext;

/* Complete typed C translation of Pharaoh.exe 0x00442870: whether
   `resource` can be obtained by trade or from its raw material (2->9, 9->1,
   10->0x1D, 0xD->0xB, 0xF->0xE, 0x11->0x10, 0x13->0x12, 0x17->0x16,
   0x1C->0x14, 0x21->0x20). 0xC needs 9 and 0xB, 0x22 needs 0x1F and 0xD
   unless sold. AL result. */
uint8_t pharaoh_resource_available(const PharaohResourceAvailabilityContext *c, int32_t resource);

#endif
