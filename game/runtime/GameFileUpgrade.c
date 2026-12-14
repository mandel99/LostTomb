#include "runtime/GameFileUpgrade.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"

#include <string.h>
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
#include "commerce/EmpireQueries.h"
#include "commerce/ResourceIds.h"

/* Complete C translation of Pharaoh.exe 0x004D32D0. */
void GameFileUpgradeClearWalkerFields(
    UpgradeWalkerRecord records[UpgradeWalkerRecordCount])
{
    for (int32_t index = 0; index < UpgradeWalkerRecordCount;
         ++index) {
        records[index].clearedField = 0;
        records[index].resetWord = UINT16_C(0xffff);
    }
}

/* Complete C translation of Pharaoh.exe 0x004D3D80. */
void GameFileUpgradeEventFields(
    UpgradeEventRecord records[UpgradeEventRecordCount])
{
    for (int32_t index = 0; index < UpgradeEventRecordCount;
         ++index) {
        records[index].resetFields[0] = 6;
        records[index].resetFields[1] = 6;
        records[index].resetFields[2] = 6;
        records[index].resetFields[3] = 6;
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D18F0. */
void GameFileRelayoutEmpireCities(
    UpgradeEmpireCityRecord records[UpgradeEmpireCityRecordCount])
{
    for (int32_t index = 0; index < UpgradeEmpireCityRecordCount;
         ++index) {
        const LegacyEmpireCityRecord old = records[index].legacy;
        EmpireCityRecord *city = &records[index].current;
        memset(city, 0, sizeof *city);
        city->inUse = old.inUse;
        city->reserved01 = old.reserved01;
        city->kind = old.kind;
        city->nameId = old.nameId;
        city->routeId = old.routeId;
        city->isOpen = old.isOpen;
        for (int32_t resource = ResourceNone; resource < Sandstone; ++resource) {
            city->buys[resource] = old.buys[resource];
            city->sells[resource] = old.sells[resource];
        }
        city->costToOpen = old.costToOpen;
        city->unreadDefault = old.unreadDefault;
        city->traderEntryDelay = old.traderEntryDelay;
        city->traderBlocked = old.traderBlocked;
        city->mapObject = old.mapObject;
        city->isSeaTrade = old.isSeaTrade;
        city->reserved59 = old.reserved59;
        memcpy(city->traderWalkers, old.traderWalkers, sizeof city->traderWalkers);
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D19E0. */
void GameFileUpgradeEmpireObjectFlags(
    UpgradeEmpireObjectRecord records[UpgradeEmpireObjectRecordCount])
{
    for (int32_t index = 0; index < UpgradeEmpireObjectRecordCount;
         ++index) {
        const LegacyEmpireObjectRecord old = records[index].legacy;
        EmpireObjectRecord *object = &records[index].current;
        const uint32_t high = old.tradeHighResources;
        const uint32_t medium = old.tradeMediumResources;
        const uint32_t low = old.tradeLowResources;
        memcpy(object, old.unchangedFields, sizeof old.unchangedFields);
        for (uint32_t bit = 0; bit < 32; ++bit) {
            const uint32_t mask = UINT32_C(1) << bit;
            object->tradeAmounts[bit] = (high & mask) != 0u ? 3u :
                (medium & mask) != 0u ? 2u : (low & mask) != 0u ? 1u : 0u;
        }
        for (uint32_t resource = Henna; resource < 36; ++resource)
            object->tradeAmounts[resource] = 2;
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D3200. */
void GameFileRelayoutStorages(
    UpgradeStorageRecord records[UpgradeStorageRecordCount])
{
    for (int32_t index = 0; index < UpgradeStorageRecordCount;
         ++index) {
        const LegacyStorageRecord old = records[index].legacy;
        BuildingStorageRecord *storage = &records[index].current;
        memset(storage, 0, sizeof *storage);
        storage->reserved00 = old.reserved00;
        storage->buildingId = old.buildingId;
        storage->reserved06 = old.reserved06;
        storage->inUse = old.inUse;
        storage->emptyAll = old.emptyAll;
        for (int32_t resource = ResourceNone; resource < Sandstone; ++resource) {
            storage->resourceState[resource] = old.resourceState[resource];
            storage->acceptAmount[resource] = old.acceptAmount[resource];
        }
        memcpy(storage->reserved2e, old.reserved28, sizeof storage->reserved2e);
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D18B0. */
void GameFileUpgradeWidenPlayerCounts(
    UpgradePlayerRecord records[UpgradePlayerRecordCount])
{
    for (int32_t player = 0; player < UpgradePlayerRecordCount;
         ++player) {
        ScenarioPlayerRuntime *record = &records[player].player;
        for (int32_t index = 0; index < 30; ++index) {
            record->resourcesWithdrawn[index] =
                (uint32_t)(int32_t)record->legacyResourcesWithdrawn[index];
            record->resourcesStored[index] =
                (uint32_t)(int32_t)record->legacyResourcesStored[index];
        }
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D17E0. */
void GameFileUpgradeEmpireObjectStates(
    UpgradeEmpireObjectRecord records[UpgradeEmpireObjectRecordCount])
{
    for (int32_t index = 0; index < UpgradeEmpireObjectRecordCount;
         ++index) {
        EmpireObjectRecord *record = &records[index].current;
        if (record->inUse == 0 || record->kind != EmpireObjectCity) continue;
        switch (record->cityType) {
        case EmpireCityOurs: case EmpireCityEgyptianTrade: case EmpireCityForeignTrade: record->cityType = EmpireCityEgyptian; break;
        case EmpireCityPharaohTrade: record->cityType = EmpireCityOurs; break;
        case EmpireCityPharaoh: record->cityType = EmpireCityPharaohTrade; break;
        case EmpireCityEgyptian: case EmpireCityForeign: record->cityType = EmpireCityForeign; break;
        default: break;
        }
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D4180. */
void GameFileUpgradeBuildingOrientation(
    UpgradeBuildingRecord records[UpgradeBuildingRecordCount])
{
    /* Possible native bug: EDX is cleared once before the loop (004D4181),
     * so a flagged statue also marks later unflagged statues. Preserve it. */
    uint8_t persistentFlag = 0;
    for (int32_t id = 1; id < UpgradeBuildingRecordCount; ++id) {
        BuildingTypeRecord *record = &records[id].building;
        int16_t type;
        uint32_t value;
        if (record->state != BuildingStateInUse) continue;
        type = record->buildingType;
        if (type != SmallStatue && type != MediumStatue && type != LargeStatue) continue;
        value = record->statueOrientation;
        if ((value & 0x40u) != 0u) {
            persistentFlag = 1;
            value -= 0x40u;
        }
        ++value;
        if (value == 4u) value = 0;
        record->statueOrientation = (uint8_t)((persistentFlag << 4) + value);
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D3D00. */
void GameFileRebuildShipWalkerIds(
    UpgradeFormationRecord formations[50],
    const WalkerQueryRecord walkers[WalkerRecordCount])
{
    for (int32_t formation = 0; formation < 50; ++formation) {
        const int32_t walkerId = formations[formation].shipWalkerId;
        const uint8_t type = walkers[walkerId].type;
        if (type != Transport && type != EnemyTransport && type != EgyptianTransport)
            formations[formation].shipWalkerId = 0;
    }
    for (int32_t walkerId = 1; walkerId < WalkerRecordCount;
         ++walkerId) {
        const WalkerQueryRecord *walker = &walkers[walkerId];
        if (walker->type == Transport && walker->state == WalkerStateAlive &&
            walker->actionState != WalkerActionDying && walker->transportState130 != 0) {
            formations[walker->shipFormationId092].shipWalkerId = walkerId;
        }
    }
}
