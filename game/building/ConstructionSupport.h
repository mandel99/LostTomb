#pragma once

#include "commerce/ResourceSupply.h"
#include "commerce/StorageQueries.h"
#include "core/RingQueue.h"
#include "map/SurfaceTiles.h"
#include "monuments/ScenarioSlots.h"
#include "rendering/MonumentSpotAnimation.h"

typedef struct ConstructionSupportContext {
    MapSurfaceContext *surface;
    BuildingStorageRecord *storages; /* 0x007900B8, 200 native 196-byte rows */
    int32_t *highestStorage; /* 0x0078D788 */
    const ResourceAvailabilityContext *resources;
    FerryQueueRecord *ferryQueues; /* 0x00EAAF68, 50 native 224-byte rows; slot 0 reserved */
    const MonumentSlotContext *monuments;
    const MonumentAnimationRegistry *animations;
    const MonumentAnimScript *animationScripts;
    int32_t animationScriptCount;
    CrtRandom *random; /* 0x00604950 */
    const SpriteLibraryLoadContext *libraries;
    const char *const *obeliskScripts; /*ten native script names*/
} ConstructionSupportContext;

/* Resource IDs are native indices0..35. The player view in monuments must be
 * the shared EA1870/49D8 backing store, not copied monument slot state. */
uint32_t ConstructionStorageAllocate(
    ConstructionSupportContext *c,int32_t building); /*0046B100; full EAX*/
uint32_t ConstructionFerryQueueAllocate(
    ConstructionSupportContext *c,uint32_t building); /*0046EFD0; full EAX*/
int32_t ConstructionMonumentRegister(
    ConstructionSupportContext *c,int32_t building); /*004F4F80; -1 or slot0..2*/
uint8_t ConstructionObeliskCreate(
    ConstructionSupportContext *c,int32_t building); /*004E57F0; AL=1, upper EAX unspecified*/
void ConstructionObeliskUpdateImage(
    ConstructionSupportContext *c,int32_t building,int32_t x,int32_t y); /*004E5840*/

struct ConstructionLoadOperations;
/* Attach the five actual C providers; retain the other native children and
 * their common userData. Both records must outlive construction calls. */
void ConstructionBindSupportOperations(
    struct ConstructionLoadOperations *operations,
    ConstructionSupportContext *context);
