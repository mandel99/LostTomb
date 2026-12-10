#ifndef PHARAOH_LOAD_EXTENSIONS_H
#define PHARAOH_LOAD_EXTENSIONS_H
#include "pharaoh/simulation/flood_settings.h"
#include "pharaoh/map/grid_reset.h"
#include "pharaoh/runtime/file_directory_reset.h"
#include "pharaoh/scenario/saved_game_state_read.h"
#include "pharaoh/scenario/saved_game_initialize.h"
#include "pharaoh/ui/city_undo_live.h"
#include "pharaoh/runtime/digital_sound_stream.h"
#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/ui/file_selector.h"
#include "pharaoh/ui/player_selection.h"
#include "pharaoh/runtime/crt_error_translation.h"
typedef struct PharaohSaveLoadLive {
    PharaohFloodplainSettings *flood;
    const PharaohMapGridResetContext *grids;
    const PharaohFileDirectoryResetContext *directory;
    uint8_t *loading_complete; /* 0x00D3B1B8 */
    uint32_t (*open_shared)(const char *,uint32_t,uint32_t,uint32_t); /* 568EC2 */
    PharaohDigitalSoundDeviceState *sound;
    const PharaohDigitalSoundStreamCloseOperations *sound_ops;
    int32_t *music_flag; /* 0x00F55B94 */
    PharaohSavedGameReadContext *read;
    PharaohCrtLowioState *lowio;
    PharaohSavedGameInitializeContext *initialize;
    const PharaohCityUndoMaintenanceContext *maintenance;
    const char *input_name; /* 0x00E38E74 */
    char *saved_name; /* 0x00EA184C */
    int32_t *difficulty; /* 0x00E39080 */
    const int32_t *difficulty_percent; /* 0x005D1960 */
    const int32_t *current_player; /* 0x00EAAC28 */
    PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
} PharaohSaveLoadLive;
int32_t pharaoh_saved_game_load_file(const PharaohSaveLoadLive *,const char *); /* 004D5100 */
int32_t pharaoh_mission_load_file(const PharaohSaveLoadLive *,const char *); /* 004D51B0 */
typedef struct PharaohSaveDeleteLive {
    PharaohCrtErrorState *error;
    PharaohFileSelectorState *selector;
    char *family_directory; /* 0x00EADEA4 */
    const char *player_name; /* 0x00E38E74, consumed by 0x005169C0 */
    const char *suffix; /* 0x005761C4 */
} PharaohSaveDeleteLive;
int32_t pharaoh_save_delete_refresh(const PharaohSaveDeleteLive *,const char *); /* 004D4D80 */
void pharaoh_player_selection_open_bridge(void (*open_selection)(void)); /* 004CB970 */
#endif
