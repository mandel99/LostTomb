#pragma once

#include <stdint.h>
#include "commerce/StorageQueries.h"
#include "building/ModelTypes.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"

typedef struct IndustryDeliveryOperations {
    void *userData;
    uint32_t (*resourceBlocked)(void *, int32_t building);                     /* 0x00459240 */
    int32_t (*nearest)(void *, uint32_t walker, const int32_t *tiles, int32_t count); /* 0x004B28F0 */
    int32_t (*roadAccess)(void *, int32_t x, int32_t y, int32_t size);         /* 0x00480180 */
} IndustryDeliveryOperations;

typedef struct IndustryDeliveryContext {
    BuildingRecord *buildings;                  /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding;     /* 0x0078D790 */
    const CityRecord *players;              /* 0x00EA1870 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
    const int32_t *mapGridStart;       /* 0x00BCA2D8 */
    int32_t *candidateCount;            /* 0x0096E6B0 */
    int32_t *candidateTiles;            /* 0x0096E6B4 */
    int32_t *candidateBuildings;        /* 0x00972534 */
    int32_t *roadX, *roadY;            /* 0x00D3B4E4/0x00D3B4E0 */
    const int32_t *workshopCount;       /* 0x007058B8 */
    const int32_t *monumentSites;       /* 0x00BCB9B4 */
} IndustryDeliveryContext;

/* Complete typed C translations of Pharaoh.exe entries. Raw goods map to
   the material type the workshop or monument stores (WORD +0x12 / +0xCE). */
int32_t IndustryMaterialType(int32_t resource);
int32_t IndustryMaterialResource(int32_t type);
int32_t IndustryCapacity(int32_t buildingType);
int IndustryAcceptsGoods(int32_t buildingType);
/* 0x0045EAB0: the least stocked, least booked accepting building in
   `network`, nearest to the walker among ties; the delivery is booked. */
int32_t IndustryDeliveryDestination(const IndustryDeliveryContext *c,
    const IndustryDeliveryOperations *o, uint32_t walker, int32_t resource,
    uint32_t network);
/* 0x0045F7B0: the player's current monument site (+0x44AC) for resources
   10 and 28 when it has room and road access in `network`. */
int32_t IndustryMonumentDestination(const IndustryDeliveryContext *c,
    const IndustryDeliveryOperations *o, uint32_t unusedWalker, uint32_t unused,
    int32_t resource, uint32_t network);

typedef struct YardDispatchOperations {
    void *userData;
    int32_t (*storageAmount)(void *, int32_t building, int32_t resource);      /* 0x0045D510 */
    uint32_t (*resourceBlocked)(void *, int32_t building);                     /* 0x00459240 */
} YardDispatchOperations;

typedef struct YardDispatchContext {
    const BuildingRecord *buildings;            /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding;     /* 0x0078D790 */
    const BuildingStorageRecord *storages; /* 0x007900B8 */
    const BuildingModelRecord *buildingModels; /* 0x00705EA4 */
    const CityRecord *players;              /* 0x00EA1870 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
    const uint8_t *roadNetworks;        /* 0x00A76AEC, per tile */
    const int32_t *mapGridStart;       /* 0x00BCA2D8 */
    const int32_t *workshopCount;       /* 0x007058B8 */
    const int32_t *monumentSites;       /* 0x00BCB9B4 */
    int32_t *gatherResource;            /* 0x0078D58C */
} YardDispatchContext;

/* Complete typed C translation of Pharaoh.exe 0x0045BF00: what a storage
   yard staffed at least 50 % does next. With `gather`, the first resource
   it is set to get (policy 2) below its limit goes to 0x0078D58C (EAX 0).
   Otherwise EAX is a held resource to deliver: stone/limestone (0x1C, 10)
   to the monument site, raw material to a workshop on the same road
   network with demand (+0x3D04) and room, or one set to empty (policy 3);
   -1 when nothing applies. */
int32_t StorageYardDispatch(const YardDispatchContext *c,
    const YardDispatchOperations *o, int32_t yard, int32_t gather);
