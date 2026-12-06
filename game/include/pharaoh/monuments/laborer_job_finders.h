#ifndef PHARAOH_MONUMENTS_LABORER_JOB_FINDERS_H
#define PHARAOH_MONUMENTS_LABORER_JOB_FINDERS_H

#include <stdint.h>

#include "pharaoh/monuments/abu_simbel_work.h"
#include "pharaoh/monuments/obelisk_queries.h"
#include "pharaoh/monuments/progress_reports.h"
#include "pharaoh/monuments/pyramid_construction.h"
#include "pharaoh/monuments/pyramid_workers.h"

typedef struct PharaohLaborerJobContext {
    PharaohPyramidSummaryContext *summary;     /* buildings, style, part counts, worker claims */
    PharaohWalkerQueryRecord *walkers;
    const int32_t *ramp_counts;                /* 0x00570070 */
    const PharaohPyramidRampEntry (*ramps)[48]; /* 0x005F3878 */
    const int32_t *mastaba_first_part_by_size, *pyramid_first_part_by_size; /* 0x005F5498, 0x005F3878 */
    const PharaohScenarioPlayerRuntime *players;
    const int32_t *current_player;
    const PharaohAbuSimbelWorkEntry *obelisk_single_entries; /* 0x00586B08, 10 rows, type 0xCF */
    const PharaohAbuSimbelWorkEntry *obelisk_pair_entries;   /* 0x0058FE48, 18 rows */
    PharaohPyramidWorkerSelectionContext *pyramid_selection;
} PharaohLaborerJobContext;

/* Complete typed C translations of Pharaoh.exe entries (native x/y arguments unused). */
int32_t pharaoh_laborer_find_pyramid_ramp_job(PharaohLaborerJobContext *c, int32_t walker_id); /* 0x004F01E0 */
int32_t pharaoh_laborer_find_obelisk_job(PharaohLaborerJobContext *c, int32_t walker_id);      /* 0x004E5C00 */
int32_t pharaoh_laborer_partner_is_working(PharaohLaborerJobContext *c, int32_t walker_id);     /* 0x004A9730 */

#endif
