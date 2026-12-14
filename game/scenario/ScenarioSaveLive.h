#pragma once
#include <stdint.h>
#include "commerce/EmpireQueries.h"
#include "runtime/CrtHeapAlloc.h"
#include "runtime/FileDirectoryReset.h"
#include "runtime/CrtLowio.h"
#include "runtime/LowioWriteLive.h"
#include "core/CompressionIo.h"
#include "scenario/SavedHistory.h"
#include "map/Moisture.h"
#include "map/FertilityRefreshAll.h"
#include "runtime/CityWarning.h"
typedef struct ScenarioWriteChunkLive {
    uint32_t compressed;
    const uint8_t *data;
    uint32_t size,count,unresolved10;
} ScenarioWriteChunkLive;
_Static_assert(sizeof(ScenarioWriteChunkLive)==20,"native chunk record");
typedef struct ScenarioSaveLive {
    uint32_t *version,*chunkCount; /* 0x00E945C0,0x00E945C4 */
    uint8_t *formatName; /* 0x005E17C4 */
    const uint8_t *formatSource; /* 0x005E17CC */
    const uint8_t *currentFilename; /* 0x00E38E74 */
    uint8_t *savedFilename; /* 0x00EA184C */
    EmpireRouteRecord *routes; /* 0x00776FB0,50 */
    const ScenarioWriteChunkLive *fullChunks,*shortChunks; /* 0x005E09A0,0x005E17D8 */
    ScenarioWriteChunkLive *workingChunks; /* 0x00E92E50,300 */
    const uint32_t *imageA,*imageB; /* 0x00F569D4,0x00F565DC */
    uint32_t *imageCopyA,*imageCopyA2,*imageCopyB; /* 0x00784CA4,0x00784CA8,0x00784CAC */
    uint8_t *mapFlag; /* 0x00784CB1 */
    uint32_t *mapCounter; /* 0x00784BBC */
    DynamicQueueSlot *histories;
    SavedHistory *snapshots;
    const HistoryMemory *historyMemory;
    const FileDirectoryResetContext *directory;
    MapSurfaceContext *surface;
    const FertilityRefreshContext *fertility;
    uint32_t *terrain;
    const int32_t *rowCount,*rowXStart,*rowXEnd,*rowStartOffset;
    CrtHeapAllocContext *heap;
    CrtLowioState *lowio;
    const LowioWriteLive *write;
    CompressedChunkState *compression;
    CityWarningContext *warning;
    uint32_t (*openShared)(const char *,uint32_t,uint32_t,uint32_t); /* native 568EC2 adapter */
    /* Existing editor-route owner uses a distinct struct; bind through the live record adapter. */
    void (*bindRoute)(EmpireRouteRecord *); /* 407F90 */
} ScenarioSaveLive;
int32_t ScenarioSaveFullLive(const ScenarioSaveLive *,const char *); /* 004D4E20 */
int32_t ScenarioSaveShortLive(const ScenarioSaveLive *,const char *); /* 004D5520 */
