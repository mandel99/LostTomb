#ifndef PHARAOH_COMMERCE_EXPORT_KEEP_H
#define PHARAOH_COMMERCE_EXPORT_KEEP_H

#include "pharaoh/monuments/progress_reports.h"
#include "pharaoh/scenario/saved_game_initialize.h"
#include "pharaoh/events/event_queries.h"

typedef struct PharaohMonumentResourceDemand {
    PharaohComplexProgressContext *complex;
    PharaohPyramidSummaryContext *pyramid;
    PharaohScenarioPlayerRuntime *players;      /* 0x00EA1870 */
    const int32_t *current_player;              /* 0x00EAAC28 */
    const int16_t *planned_kinds;               /* 0x00784DE0, three WORDs */
} PharaohMonumentResourceDemand;

typedef struct PharaohExportKeepContext {
    PharaohSavedGameInitializeContext *initialize;
    PharaohMonumentResourceDemand *monuments;
    PharaohScenarioEvent *events; /* 0x00785D74 */
    const int32_t *event_count, *highest_building; /* 0x00785D70, 0x0078D790 */
    const uint32_t *produced, *consumed; /* 0x00784DE8, 0x00784E78; 36 DWORDs by resource */
    const uint32_t *categories; /* 0x005D2E8C, six native categories */
    const uint32_t (*population_limits)[6]; /* 0x007758A0, four population bands */
    int32_t *export_keep; /* 0x00775810, 36 DWORDs */
} PharaohExportKeepContext;

int32_t pharaoh_monument_resources_needed(PharaohMonumentResourceDemand *c,
    int32_t resource);
void pharaoh_empire_update_export_keep(PharaohExportKeepContext *c);
void pharaoh_saved_game_bind_export_keep(
    PharaohSavedGameInitializeOperations *ops, PharaohExportKeepContext *c);

#endif
