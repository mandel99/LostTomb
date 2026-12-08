#ifndef PHARAOH_MONUMENTS_SPHINX_WORK_H
#define PHARAOH_MONUMENTS_SPHINX_WORK_H

#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/building/sphinx_queries.h"
#include "pharaoh/rendering/monument_spot_animation.h"
#include "pharaoh/walker/record_queries.h"

#include <stdint.h>


typedef struct PharaohSphinxWorkEntry {
    int32_t stage;
    int32_t walker_type;
    PharaohMonumentSpotAnimation *spot;
    int32_t reserved;
} PharaohSphinxWorkEntry;

typedef struct PharaohSphinxWorkContext {
    PharaohSphinxWorkEntry *entries; /* 0x005C2748 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *stage; /* current player record 0x00EA1870 + 0x433A */
    const PharaohMonumentAnimScript *scripts; /* 0x005BE9B8 */
    int32_t script_count;
    PharaohCrtRandom *random; /* 0x00604950 */
    const PharaohSpriteLibraryLoadContext *sprite_libraries;
    const char *const (*stage_library_names)[3];
    const char *fixed_library_name;
} PharaohSphinxWorkContext;

void pharaoh_sphinx_advance_stage(PharaohSphinxWorkContext *context);
void pharaoh_sphinx_check_stage_done(PharaohSphinxWorkContext *context);
void pharaoh_sphinx_walker_work_tick(PharaohSphinxWorkContext *context,
    int32_t walker_id, uint8_t next_action);

#endif
