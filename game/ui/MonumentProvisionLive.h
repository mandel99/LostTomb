#pragma once
#include "ui/WindowDrawOperations.h"
#include "monuments/BaseProgress.h"
#include "monuments/Definitions.h"
#include "scenario/PlayerRecord.h"

/* Geometry is the first eight bytes of each native 28-byte record. */
typedef struct ProvisionButtonRecord {
    int16_t rect[4];
    uint8_t inputFields[20];
} ProvisionButtonRecord;
_Static_assert(sizeof(ProvisionButtonRecord)==28,"provision button stride");

typedef struct MonumentProvisionLive {
    const WindowGlobals *g;
    const WindowDrawOperations *draw;
    const int32_t *required; /* 0x00784DE8, 36 DWORDs */
    const int32_t *delivered; /* 0x00784E78, 36 DWORDs; required + 0x90 */
    const int32_t *resourceImages; /* 0x00F571FC */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const CityRecord *players; /* 0x00EA1870 */
    const int16_t *goalDefinitions; /* 0x00784DE0, 3 WORDs */
    const MonumentDefinition *definitions; /* 0x005D19C8 */
    const ProvisionButtonRecord *buttons; /* 0x005C5798 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    int32_t *textHeight; /* 0x00E20774 */
    const char *numberSuffix; /* 0x0057C048 */
    const char *percentSuffix; /* 0x005E03FC */
    PyramidSummaryContext *pyramid;
    ComplexProgressContext *complex;
    BaseMonumentProgress *library, *caesareum, *lighthouse;
    BaseMonumentProgress *smallTomb, *mediumTomb, *largeTomb, *grandTomb;
    /* Bind the existing 004CD290 label renderer to the same scratch width. */
    void (*numberRect)(void *,int32_t value,int32_t prefix,const char *suffix,
        const int16_t *rect,int32_t font,int32_t color,int32_t dx,int32_t dy);
} MonumentProvisionLive;
void MonumentProvisionDrawLive(const MonumentProvisionLive *c); /* 0x0052B6D0 */
