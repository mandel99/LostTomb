#include "scenario/LoadExtensions.h"
#include "runtime/ExitAndFormatWrappers.h"
#include "core/MemoryStrings.h"
#include "core/PercentageAdjust.h"
#include <stddef.h>
_Static_assert(offsetof(ScenarioPlayerRuntime,treasury)==0xc,"player treasury");
_Static_assert(sizeof(ScenarioPlayerRuntime)==0x49d8,"player stride");
static int32_t LoadFile(const SaveLoadLive *c,const char *path,int mission)
{
    int32_t difficulty=mission?*c->difficulty:0;
    FloodplainSettingsSetDefaults(c->flood);
    MapGridsClearAll(c->grids);
    FileDirectoryReset(c->directory);
    *c->loadingComplete=0;
    int32_t fd=(int32_t)CrtOpenDefaultSharing(c->openShared,path,0x8000,0);
    if(fd==-1) return 1;
    DigitalSoundStreamClose(c->sound,2,c->soundOps);
    *c->musicFlag=0;
    SavedGameStateRead(c->read,fd);
    CrtCloseDescriptor(c->lowio,(uint32_t)fd);
    if(mission) {
        int32_t player=*c->currentPlayer, pct=c->difficultyPercent[difficulty];
        *c->difficulty=difficulty;
        int32_t value=AdjustByPercentage(c->players[player].treasury,pct);
        player=*c->currentPlayer;
        *c->loadingComplete=1;
        c->players[player].treasury=value;
    } else *c->loadingComplete=1;
    SavedGameInitialize(c->initialize);
    CityUndoStorageResetLinks(c->maintenance);
    CityUndoFerryResetLinks(c->maintenance);
    CityUndoRepairResetLinks(c->maintenance);
    StringCopy(c->savedName,c->inputName);
    return 0;
}
int32_t SavedGameLoadFile(const SaveLoadLive *c,const char *path) { return LoadFile(c,path,0); }
int32_t MissionLoadFile(const SaveLoadLive *c,const char *path) { return LoadFile(c,path,1); }
int32_t SaveDeleteRefresh(const SaveDeleteLive *c,const char *path)
{
    char local[260];
    if(CrtDeleteFile(c->error,path)==-1) return 1;
    StringCopy(local,PlayerDirectoryPath(c->familyDirectory,c->playerName));
    StringAppend(local,c->suffix);
    FileSelectorInitialize(c->selector,0);
    return 0;
}
void PlayerSelectionOpenBridge(void (*openSelection)(void)) { openSelection(); }
