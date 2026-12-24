#pragma once

#include <stdint.h>

#include "commerce/EmpireQueries.h"

typedef struct EmpireValidationOperations {
    void *userData;
    /* Native 0x00443000 tests whether the city sells `resource`. */
    int32_t (*objectIs)(void *, int32_t object, int32_t resource);   /* 0x00443000 */
    uint8_t (*resourceAvailable)(void *, int32_t resource);          /* 0x00442870 AL */
    uint8_t (*requirementsMet)(void *, int32_t row);                 /* 0x0040C8B0 AL */
    void (*warning)(void *, int32_t text);                            /* 0x005344C0 */
} EmpireValidationOperations;

typedef struct EmpireValidationContext {
    EmpireObjectRecord *objects;   /* 0x0077F748 */
    int16_t *allowed;              /* 0x00784CE0, the scenario building permissions */
    int16_t *requirements;         /* 0x00784DE0, 3 rows */
    uint8_t *lastWarning;         /* 0x00E38DDA, 'G' once warned */
    uint8_t *redraw;               /* 0x00E38DCA */
} EmpireValidationContext;

/* Complete typed C translation of Pharaoh.exe 0x00442A40: after editing
   empire object `index`, sorts and de-duplicates its two resource lists and
   withdraws scenario permissions whose resources can no longer be obtained,
   showing the matching warning. */
void EmpireValidateResources(const EmpireValidationContext *c,
    const EmpireValidationOperations *o, int32_t index);
