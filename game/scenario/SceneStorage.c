#include "scenario/SceneStorage.h"

static void GranaryStocks(void *userData)
{
    SceneStorage *c = userData;
    GranarySupplyCalculate(c->granarySupply);
}

static void RepairGranaries(void *userData)
{
    SceneStorage *c = userData;
    RepairGranaryRecords(c->buildings, c->storages);
}

static void LegacyFarms(void *userData)
{
    SceneStorage *c = userData;
    GameFileUpgradeFarmProgress(c->buildings);
}

static void MonumentSlots(void *userData)
{
    SceneStorage *c = userData;
    MonumentRebuildPlayerSlots(c->monuments);
}

void SavedGameBindStorageSteps(
    SavedGameInitializeOperations *ops, SceneStorage *c)
{
    c->initialize->operations = ops;
    c->granarySupply->buildings = c->buildings;
    c->granarySupply->storages = c->storages;
    c->monuments->buildings = c->buildings;
    c->monuments->players = c->initialize->players;
    c->monuments->currentPlayer = c->initialize->currentPlayer;
    c->monuments->highestBuilding = c->granarySupply->highestBuilding;
    c->monuments->goalDefinitionIds = c->assetMonuments->goalDefinitionIds;
    c->monuments->pyramidStyle = c->assetMonuments->pyramidStyle;
    c->monuments->pyramidParts = pyramidPartCounts;
    c->monuments->mastabaParts = mastabaPartCounts;
    ops->step[InitGranaryStocks] =
        (SavedGameStepBinding){c, GranaryStocks};
    ops->step[InitRepairGranaries] =
        (SavedGameStepBinding){c, RepairGranaries};
    ops->step[InitLegacyFarms] =
        (SavedGameStepBinding){c, LegacyFarms};
    ops->step[InitMonumentSlots] =
        (SavedGameStepBinding){c, MonumentSlots};
}
