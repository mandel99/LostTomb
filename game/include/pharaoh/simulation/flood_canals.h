#ifndef PHARAOH_SIMULATION_FLOOD_CANALS_H
#define PHARAOH_SIMULATION_FLOOD_CANALS_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/map/water_building_images.h"
#include "pharaoh/rendering/water_lift_image.h"
#include "pharaoh/simulation/flood_build.h"
#include "pharaoh/simulation/flood_settings.h"
#include "pharaoh/ui/city_message_publish.h"

/* Player record fields read by 0x004BD590 (0x00EA1870 + player * 0x49D8). */
typedef struct PharaohFloodPlayer {
    uint8_t reserved_0000[0x24];
    int32_t native_24;                        /* read by 0x00467220 */
    uint8_t reserved_0028[0x4450];
    int16_t osiris_complex_count;
    uint8_t reserved_447a[0x2b2];
    int32_t osiris_complex_building;
    uint8_t reserved_4730[0x2a8];
} PharaohFloodPlayer;
_Static_assert(sizeof(PharaohFloodPlayer) == 0x49d8 &&
    offsetof(PharaohFloodPlayer, native_24) == 0x24 &&
    offsetof(PharaohFloodPlayer, osiris_complex_count) == 0x4478 &&
    offsetof(PharaohFloodPlayer, osiris_complex_building) == 0x472c,
    "native flood player fields");

typedef struct PharaohFloodCanalContext {
    PharaohFloodWorld *world;                 /* Floods object, 0x00D05720 */
    PharaohBuildingTypeRecord *buildings;
    uint32_t *terrain;                        /* 0x00AF598C */
    uint32_t *tile_images;                    /* 0x00B7482C */
    const int16_t *building_ids;              /* 0x00B4E6FC */
    const uint8_t *footprint_flags;           /* 0x00B285CC, bit 0x80 */
    uint8_t *visited;                         /* 0x00AE8E7C */
    const int32_t *canal_image_base;          /* 0x00F56B84 */
    int32_t *queue;                           /* 0x0078C414, 1000 DWORDs */
    int32_t *queue_head, *queue_tail;         /* 0x0078C410/0x0078C40C */
    int32_t *mark_cursor;                     /* 0x00BC9768 */
    const int32_t *neighbor_offsets;          /* 0x005CD678, 4 DWORDs */
    PharaohMapSurfaceContext *surface;        /* 0x00487EC0 */
    PharaohBuildingFootprintMap *footprint_map;
    PharaohWaterLiftImageState *water_lift;
    const PharaohCityMessagePublishContext *messages;
    uint32_t *event54_popup;                  /* 0x00E950DC */
    const int16_t *gods_enabled;              /* 0x007848E2 */
    const PharaohFloodPlayer *players;        /* 0x00EA1870 */
    const uint32_t *current_player;           /* 0x00EAAC28 */
} PharaohFloodCanalContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_canal_flood_fill(PharaohFloodCanalContext *c, int32_t tile);            /* 0x00468590 */
void pharaoh_fill_canal_at(PharaohFloodCanalContext *c, const PharaohFloodTile *t);  /* 0x004BECC0 */
void pharaoh_floods_fill_canals(PharaohFloodCanalContext *c);                        /* 0x004BEB90 */
void FloodManagerFloodPredictionNotification(PharaohFloodCanalContext *c);            /* 0x004BE640 */

#endif
