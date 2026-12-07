#ifndef PHARAOH_SCENARIO_MISSION_SCHEMA_H
#define PHARAOH_SCENARIO_MISSION_SCHEMA_H

#include "pharaoh/runtime/chunk_io.h"
#include "pharaoh/simulation/flood_settings.h"
#include "pharaoh/rendering/monument_spot_animation.h"

typedef struct PharaohMissionSchemaContext {
    PharaohChunkDescriptor *saved; /* 0x005E09A0, 181 records */
    PharaohChunkDescriptor *map;   /* 0x005E17D8, 24 records */
    PharaohFloodplainSettings *floodplain_settings; /* 0x00D38360 */
    void *service_visit_grid; /* 0x00978D9C, 51984 elements of 4 bytes */
    PharaohMonumentSpotAnimation *sun_temple_spots; /* 0x005C1350, 13 records */
    /* Native descending order. */
    void *routing_fields[16]; /* 0x00D0568C, 0x00D05688, 0x00D05684, 0x00D05680, 0x00D0567C, 0x00D05678, 0x00D05674, 0x00D05670, 0x00D0566C, 0x00D05668, 0x00D05664, 0x00D05660, 0x00D0565C, 0x00D05658, 0x00D05654, 0x00D05650 */
    /* Destinations 166..180, in native order. */
    void *saved_tail[15]; /* 0x007027B8, 0x006FDC88, 0x00A9010C, 0x007027B4, 0x00A509BC, 0x005E45B0, 0x005E46A0, 0x0078D798, 0x00E39080, 0x006FDCE0, 0x005C1F80, 0x005C1488, 0x005C1E18, 0x005C2208, 0x005C1710 */
    void *map_enemy_table; /* 0x005D2C48, 36 records of 8 bytes */
    void *grass_growth_grid; /* 0x00A509BC, 51984 bytes */
} PharaohMissionSchemaContext;

/* Native CRT entries004D1340 ->004D1350 and004D4A50 ->004D4A60.
 * Supply the static base schemas first. These retain saved147.codec and
 * map21.codec exactly; the original constructors do not overwrite them. */
void pharaoh_saved_game_schema_start(const PharaohMissionSchemaContext *c);
void pharaoh_saved_game_schema_finish(const PharaohMissionSchemaContext *c);
void pharaoh_map_schema_start(const PharaohMissionSchemaContext *c);
void pharaoh_map_schema_finish(const PharaohMissionSchemaContext *c);

#endif
