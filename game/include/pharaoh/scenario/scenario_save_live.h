#ifndef PHARAOH_SCENARIO_SAVE_LIVE_H
#define PHARAOH_SCENARIO_SAVE_LIVE_H
#include <stdint.h>
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/file_directory_reset.h"
#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/runtime/lowio_write_live.h"
#include "pharaoh/core/compression_io.h"
#include "pharaoh/scenario/saved_history.h"
#include "pharaoh/map/moisture.h"
#include "pharaoh/map/fertility_refresh_all.h"
#include "pharaoh/runtime/city_warning.h"
typedef struct PharaohScenarioWriteChunkLive {
    uint32_t compressed;
    const uint8_t *data;
    uint32_t size,count,unresolved_10;
} PharaohScenarioWriteChunkLive;
_Static_assert(sizeof(PharaohScenarioWriteChunkLive)==20,"native chunk record");
typedef struct PharaohScenarioSaveLive {
    uint32_t *version,*chunk_count; /* 0x00E945C0,0x00E945C4 */
    uint8_t *format_name; /* 0x005E17C4 */
    const uint8_t *format_source; /* 0x005E17CC */
    const uint8_t *current_filename; /* 0x00E38E74 */
    uint8_t *saved_filename; /* 0x00EA184C */
    PharaohEmpireRouteRecord *routes; /* 0x00776FB0,50 */
    const PharaohScenarioWriteChunkLive *full_chunks,*short_chunks; /* 0x005E09A0,0x005E17D8 */
    PharaohScenarioWriteChunkLive *working_chunks; /* 0x00E92E50,300 */
    const uint32_t *image_a,*image_b; /* 0x00F569D4,0x00F565DC */
    uint32_t *image_copy_a,*image_copy_a2,*image_copy_b; /* 0x00784CA4,0x00784CA8,0x00784CAC */
    uint8_t *map_flag; /* 0x00784CB1 */
    uint32_t *map_counter; /* 0x00784BBC */
    PharaohDynamicQueueSlot *histories;
    PharaohSavedHistory *snapshots;
    const PharaohHistoryMemory *history_memory;
    const PharaohFileDirectoryResetContext *directory;
    PharaohMapSurfaceContext *surface;
    const PharaohFertilityRefreshContext *fertility;
    uint32_t *terrain;
    const int32_t *row_count,*row_x_start,*row_x_end,*row_start_offset;
    PharaohCrtHeapAllocContext *heap;
    PharaohCrtLowioState *lowio;
    const PharaohLowioWriteLive *write;
    PharaohCompressedChunkState *compression;
    PharaohCityWarningContext *warning;
    uint32_t (*open_shared)(const char *,uint32_t,uint32_t,uint32_t); /* native 568EC2 adapter */
    /* Existing editor-route owner uses a distinct struct; bind through the live record adapter. */
    void (*bind_route)(PharaohEmpireRouteRecord *); /* 407F90 */
} PharaohScenarioSaveLive;
int32_t pharaoh_scenario_save_full_live(const PharaohScenarioSaveLive *,const char *); /* 004D4E20 */
int32_t pharaoh_scenario_save_short_live(const PharaohScenarioSaveLive *,const char *); /* 004D5520 */
#endif
