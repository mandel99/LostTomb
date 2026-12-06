#ifndef PHARAOH_EDITOR_EMPIRE_RESOURCE_VALIDATION_H
#define PHARAOH_EDITOR_EMPIRE_RESOURCE_VALIDATION_H

#include <stdint.h>

typedef struct PharaohEmpireValidationOperations {
    void *user_data;
    int32_t (*object_is)(void *, int32_t object, int32_t kind);       /* 0x00443000 */
    uint8_t (*resource_available)(void *, int32_t resource);          /* 0x00442870 AL */
    uint8_t (*requirements_met)(void *, int32_t row);                 /* 0x0040C8B0 AL */
    void (*warning)(void *, int32_t text);                            /* 0x005344C0 */
} PharaohEmpireValidationOperations;

typedef struct PharaohEmpireValidationContext {
    uint8_t *objects;              /* 0x0077F748, stride 0x62: sells +0x1E[14], buys +0x34[8] */
    int16_t *allowed;              /* 0x00784CFC, scenario building permissions (WORD) */
    int16_t *requirements;         /* 0x00784DE0, 3 rows */
    uint8_t *last_warning;         /* 0x00E38DDA, 'G' once warned */
    uint8_t *redraw;               /* 0x00E38DCA */
} PharaohEmpireValidationContext;

/* Complete typed C translation of Pharaoh.exe 0x00442A40: after editing
   empire object `index`, sorts and de-duplicates its two resource lists and
   withdraws scenario permissions whose resources can no longer be obtained,
   showing the matching warning. */
void pharaoh_empire_validate_resources(const PharaohEmpireValidationContext *c,
    const PharaohEmpireValidationOperations *o, int32_t index);

#endif
