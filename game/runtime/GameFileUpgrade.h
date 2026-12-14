#pragma once

#include <stdint.h>

#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "commerce/EmpireQueries.h"
#include "commerce/StorageQueries.h"
#include "scenario/PlayerRecord.h"

enum {
    UpgradeWalkerRecordCount = 1999,
    UpgradeEventRecordCount = 150,
    UpgradeEmpireCityRecordCount = 61,
    UpgradeEmpireObjectRecordCount = 200,
    UpgradeStorageRecordCount = 200,
    UpgradePlayerRecordCount = 2,
    UpgradeBuildingRecordCount = 4000
};

/* Legacy clear cursor anchored at native walker+2, with388-byte stride. */
typedef struct UpgradeWalkerRecord {
    uint8_t clearedField;
    uint8_t unknown001[0x12f];
    uint16_t resetWord;
    uint8_t unknown132[0x52];
} UpgradeWalkerRecord;

typedef struct UpgradeEventRecord {
    uint8_t resetFields[4];
    uint8_t unknown04[0x78];
} UpgradeEventRecord;

/* An empire city before the resource lists grew from 30 to 36 entries. */
typedef struct LegacyEmpireCityRecord {
    uint8_t inUse, reserved01, kind, nameId, routeId, isOpen;
    uint8_t buys[30];
    uint8_t sells[30];
    int16_t costToOpen, unreadDefault, traderEntryDelay, traderBlocked, mapObject;
    uint8_t isSeaTrade, reserved59;
    int16_t traderWalkers[8];
} LegacyEmpireCityRecord;

/* The 0x62-byte object and 0x6A-byte storage strides are not DWORD multiples:
   the native packs these records on WORD boundaries. */
#pragma pack(push, 2)
/* An empire object before the trade amounts became one level per resource:
   three resource bit masks select level 3, 2 or 1. */
typedef struct LegacyEmpireObjectRecord {
    uint8_t unchangedFields[0x3e]; /* kind .. invasionYears, as today */
    uint8_t reserved3e[2];
    uint32_t tradeHighResources;
    uint32_t tradeMediumResources;
    uint32_t tradeLowResources;
} LegacyEmpireObjectRecord;

/* A storage before 36 resources: 30 states and accept amounts, no get amounts. */
typedef struct LegacyStorageRecord {
    int32_t reserved00;
    int16_t buildingId;
    int16_t reserved06;
    uint8_t inUse;
    uint8_t emptyAll;
    uint8_t resourceState[30];
    uint8_t reserved28[6];
    int16_t acceptAmount[30];
} LegacyStorageRecord;
#pragma pack(pop)

typedef union UpgradeEmpireCityRecord {
    uint8_t bytes[0x6a];
    EmpireCityRecord current;
    LegacyEmpireCityRecord legacy;
} UpgradeEmpireCityRecord;
typedef union UpgradeEmpireObjectRecord {
    uint8_t bytes[0x62];
    EmpireObjectRecord current;
    LegacyEmpireObjectRecord legacy;
} UpgradeEmpireObjectRecord;
typedef union UpgradeStorageRecord {
    uint8_t bytes[0xc4];
    BuildingStorageRecord current;
    LegacyStorageRecord legacy;
} UpgradeStorageRecord;
typedef union UpgradePlayerRecord {
    uint8_t bytes[sizeof(ScenarioPlayerRuntime)];
    ScenarioPlayerRuntime player;
} UpgradePlayerRecord;
typedef union UpgradeBuildingRecord {
    uint8_t bytes[0x108];
    BuildingTypeRecord building;
} UpgradeBuildingRecord;

typedef struct UpgradeFormationRecord {
    uint8_t unknown00[0x84];
    int32_t shipWalkerId;
    uint8_t unknown88[8];
} UpgradeFormationRecord;

_Static_assert(sizeof(UpgradeWalkerRecord) == 0x184,
    "native upgraded walker record size changed");
_Static_assert(sizeof(UpgradeEventRecord) == 0x7c,
    "native upgraded event record size changed");
_Static_assert(sizeof(UpgradeEmpireCityRecord) == 0x6a &&
    sizeof(UpgradeEmpireObjectRecord) == 0x62 &&
    sizeof(UpgradeStorageRecord) == 0xc4 &&
    sizeof(LegacyEmpireCityRecord) == 0x5e &&
    offsetof(LegacyEmpireCityRecord, sells) == 0x24 &&
    offsetof(LegacyEmpireCityRecord, costToOpen) == 0x42 &&
    offsetof(EmpireCityRecord, costToOpen) == 0x4e &&
    offsetof(LegacyEmpireObjectRecord, tradeHighResources) == 0x40 &&
    offsetof(EmpireObjectRecord, tradeAmounts) == 0x3e &&
    offsetof(LegacyStorageRecord, acceptAmount) == 0x2e &&
    sizeof(LegacyStorageRecord) == 0x6a &&
    offsetof(ScenarioPlayerRuntime, legacyResourcesWithdrawn) == 0x2796 &&
    offsetof(ScenarioPlayerRuntime, legacyResourcesStored) == 0x27de &&
    offsetof(ScenarioPlayerRuntime, resourcesWithdrawn) == 0x4860 &&
    offsetof(ScenarioPlayerRuntime, resourcesStored) == 0x48f0 &&
    offsetof(BuildingTypeRecord, statueOrientation) == 0xaa &&
    offsetof(EmpireObjectRecord, cityType) == 0x18 &&
    offsetof(WalkerQueryRecord, shipFormationId092) == 0x92 &&
    offsetof(WalkerQueryRecord, transportState130) == 0x130,
    "native relayout record size changed");
_Static_assert(sizeof(UpgradePlayerRecord) == 0x49d8,
    "native player record size changed");
_Static_assert(sizeof(UpgradeBuildingRecord) == 0x108,
    "native building record size changed");
_Static_assert(sizeof(UpgradeFormationRecord) == 0x90 &&
    offsetof(UpgradeFormationRecord, shipWalkerId) == 0x84,
    "native formation record size changed");

void GameFileUpgradeClearWalkerFields(
    UpgradeWalkerRecord records[UpgradeWalkerRecordCount]);
void GameFileUpgradeEventFields(
    UpgradeEventRecord records[UpgradeEventRecordCount]);
void GameFileRelayoutEmpireCities(
    UpgradeEmpireCityRecord records[UpgradeEmpireCityRecordCount]);
void GameFileUpgradeEmpireObjectFlags(
    UpgradeEmpireObjectRecord records[UpgradeEmpireObjectRecordCount]);
void GameFileRelayoutStorages(
    UpgradeStorageRecord records[UpgradeStorageRecordCount]);
void GameFileUpgradeWidenPlayerCounts(
    UpgradePlayerRecord records[UpgradePlayerRecordCount]);
void GameFileUpgradeEmpireObjectStates(
    UpgradeEmpireObjectRecord records[UpgradeEmpireObjectRecordCount]);
void GameFileUpgradeBuildingOrientation(
    UpgradeBuildingRecord records[UpgradeBuildingRecordCount]);
void GameFileRebuildShipWalkerIds(
    UpgradeFormationRecord formations[50],
    const WalkerQueryRecord walkers[WalkerRecordCount]);
