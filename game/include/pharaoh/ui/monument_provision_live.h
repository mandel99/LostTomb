#ifndef PHARAOH_UI_MONUMENT_PROVISION_LIVE_H
#define PHARAOH_UI_MONUMENT_PROVISION_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/monuments/base_progress.h"
#include "pharaoh/monuments/definitions.h"

/* Geometry is the first eight bytes of each native 28-byte record. */
typedef struct PharaohProvisionButtonRecord {
    int16_t rect[4];
    uint8_t input_fields[20];
} PharaohProvisionButtonRecord;
_Static_assert(sizeof(PharaohProvisionButtonRecord)==28,"provision button stride");

typedef struct PharaohMonumentProvisionLive {
    const PharaohWindowGlobals *g;
    const PharaohWindowDrawOperations *draw;
    const int32_t *required; /* 0x00784DE8, 36 DWORDs */
    const int32_t *delivered; /* 0x00784E78, 36 DWORDs; required + 0x90 */
    const int32_t *resource_images; /* 0x00F571FC */
    const int32_t *current_player; /* 0x00EAAC28 */
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int16_t *goal_definitions; /* 0x00784DE0, 3 WORDs */
    const PharaohMonumentDefinition *definitions; /* 0x005D19C8 */
    const PharaohProvisionButtonRecord *buttons; /* 0x005C5798 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    int32_t *text_height; /* 0x00E20774 */
    const char *number_suffix; /* 0x0057C048 */
    const char *percent_suffix; /* 0x005E03FC */
    PharaohPyramidSummaryContext *pyramid;
    PharaohComplexProgressContext *complex;
    PharaohBaseMonumentProgress *library, *caesareum, *lighthouse;
    PharaohBaseMonumentProgress *small_tomb, *medium_tomb, *large_tomb, *grand_tomb;
    /* Bind the existing 004CD290 label renderer to the same scratch width. */
    void (*number_rect)(void *,int32_t value,int32_t prefix,const char *suffix,
        const int16_t *rect,int32_t font,int32_t color,int32_t dx,int32_t dy);
} PharaohMonumentProvisionLive;
void pharaoh_monument_provision_draw_live(const PharaohMonumentProvisionLive *c); /* 0x0052B6D0 */
#endif
