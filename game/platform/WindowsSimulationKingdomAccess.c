#include "platform/WindowsSimulationKingdomAccess.h"

#include "building/TypeQueries.h"
#include "monuments/MausoleumProjection.h"
#include "monuments/RoyalTombQueries.h"
#include "monuments/Stages.h"
#include "monuments/SunTempleParts.h"
#include "scenario/SceneMonumentImages.h"

static BuildingRecord *AccessBuildings(void *data)
{
    return WindowsSimulationKingdomBuildings(data);
}

static uint8_t AccessSunTemple(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00542F40 */
{
    return SunTempleAccessTile(AccessBuildings(data), id,
        (const SunTemplePartDefinition *)(const void *)&sunTempleParts[0].kind,
        x, y);
}

static uint8_t AccessLibrary(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x0040EB90 */
{
    const SceneMonumentImages *images =
        WindowsSimulationKingdomMonumentImages(data);
    if (images == NULL) return 0;
    return LibraryWorkTile(AccessBuildings(data),
        (const LibraryEntranceDefinition *)(const void *)
            &images->libraryObject.parts[0].preservedWord2, id, x, y);
}

static uint8_t AccessEntrance(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00401AF0 */
{
    return AbuSimbelEntranceTile(AccessBuildings(data), id, x, y);
}

static uint8_t AccessCaesareum(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00417490 */
{
    const int32_t *orientation = WindowsSimulationKingdomOrientation(data);
    if (orientation == NULL) return 0;
    return CaesareumWorkTile(AccessBuildings(data), *orientation, id, x, y);
}

static uint8_t AccessLighthouse(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x004E6AE0 */
{
    return LighthouseWorkTile(AccessBuildings(data), id, x, y);
}

static uint8_t AccessMausoleum(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x004E0C50 */
{
    return MausoleumGetWorkTile(AccessBuildings(data), id, x, y);
}

static uint8_t AccessSmallTomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00545A30 */
{
    return (uint8_t)SmallRoyalTombGetAccessTile(
        AccessBuildings(data), id, x, y);
}

static uint8_t AccessMediumTomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00558F00 */
{
    return (uint8_t)MediumRoyalTombGetAccessTile(
        AccessBuildings(data), id, x, y);
}

static uint8_t AccessLargeTomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00556230 */
{
    return (uint8_t)LargeRoyalTombGetAccessTile(
        AccessBuildings(data), id, x, y);
}

static uint8_t AccessGrandTomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x0054F8A0 */
{
    return (uint8_t)GrandRoyalTombGetAccessTile(
        AccessBuildings(data), id, x, y);
}

void WindowsSimulationBindKingdomAccessPositions(
    WindowsSimulation *simulation, BuildingAccessOperations *operations)
{
    operations->userData = simulation;
    operations->sunTemplePosition = AccessSunTemple;
    operations->libraryPosition = AccessLibrary;
    operations->entrancePosition = AccessEntrance;
    operations->caesareumPosition = AccessCaesareum;
    operations->lighthousePosition = AccessLighthouse;
    operations->mausoleumPosition = AccessMausoleum;
    operations->smallTombPosition = AccessSmallTomb;
    operations->mediumTombPosition = AccessMediumTomb;
    operations->largeTombPosition = AccessLargeTomb;
    operations->grandTombPosition = AccessGrandTomb;
}
