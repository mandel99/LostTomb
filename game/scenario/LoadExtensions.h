#pragma once
#include "simulation/FloodSettings.h"
#include "map/GridReset.h"
#include "runtime/FileDirectoryReset.h"
#include "scenario/SavedGameStateRead.h"
#include "scenario/SavedGameInitialize.h"
#include "ui/CityUndoLive.h"
#include "runtime/DigitalSoundStream.h"
#include "runtime/CrtLowio.h"
#include "ui/FileSelector.h"
#include "ui/PlayerSelection.h"
#include "runtime/CrtErrorTranslation.h"
typedef struct SaveLoadLive {
    FloodplainSettings *flood;
    const MapGridResetContext *grids;
    const FileDirectoryResetContext *directory;
    uint8_t *loadingComplete; /* 0x00D3B1B8 */
    uint32_t (*openShared)(const char *,uint32_t,uint32_t,uint32_t); /* 568EC2 */
    DigitalSoundDeviceState *sound;
    const DigitalSoundStreamCloseOperations *soundOps;
    int32_t *musicFlag; /* 0x00F55B94 */
    SavedGameReadContext *read;
    CrtLowioState *lowio;
    SavedGameInitializeContext *initialize;
    const CityUndoMaintenanceContext *maintenance;
    const char *inputName; /* 0x00E38E74 */
    char *savedName; /* 0x00EA184C */
    int32_t *difficulty; /* 0x00E39080 */
    const int32_t *difficultyPercent; /* 0x005D1960 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    ScenarioPlayerRuntime *players; /* 0x00EA1870 */
} SaveLoadLive;
int32_t SavedGameLoadFile(const SaveLoadLive *,const char *); /* 004D5100 */
int32_t MissionLoadFile(const SaveLoadLive *,const char *); /* 004D51B0 */
typedef struct SaveDeleteLive {
    CrtErrorState *error;
    FileSelectorState *selector;
    char *familyDirectory; /* 0x00EADEA4 */
    const char *playerName; /* 0x00E38E74, consumed by 0x005169C0 */
    const char *suffix; /* 0x005761C4 */
} SaveDeleteLive;
int32_t SaveDeleteRefresh(const SaveDeleteLive *,const char *); /* 004D4D80 */
void PlayerSelectionOpenBridge(void (*openSelection)(void)); /* 004CB970 */
