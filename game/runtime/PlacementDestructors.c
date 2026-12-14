#include "runtime/PlacementDestructors.h"

#include "monuments/MonumentObjects.h"
#include "runtime/PlatformMeasureSpeed.h"

#include <stddef.h>
#include <stdint.h>

enum {
    PlacementElementSize = 52
};

static void SetVtable(void *object, uint32_t address)
{
    *(uint32_t *) object = address;
}

static void DestroyEmptyElements(void *base, int32_t count)
{
    uintptr_t element = (uintptr_t) base +
        (size_t) PlacementElementSize * (uint32_t) count;

    while (--count >= 0) {
        element -= PlacementElementSize;
        (void) element;
        ActorWalkingNoOperation();
    }
}

/* Complete typed C translation of Pharaoh.exe 0x004E5290. */
void PlacementBaseDestroy(void *object)
{
    SetVtable(object, 0x0056F698u);
    DestroyEmptyElements(&((MonumentObjectHeader *) object)->basePart, 1);
}

/* Complete typed C translation of Pharaoh.exe 0x00545FA0. */
void PlacementExtendedBaseDestroy(void *object)
{
    SetVtable(object, 0x005701A0u);
    PlacementBaseDestroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00401390. */
void PlacementDestroyAbuSimbel(void *object)
{
    SetVtable(object, 0x0056F438u);
    DestroyEmptyElements(((AbuSimbelObject *) object)->parts, 16);
    PlacementBaseDestroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x0040D780. */
void PlacementDestroyLibrary(void *object)
{
    SetVtable(object, 0x0056F48Cu);
    DestroyEmptyElements(((LibraryObject *) object)->parts, 25);
    PlacementBaseDestroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00416F00. */
void PlacementDestroyCaesareum(void *object)
{
    SetVtable(object, 0x0056F4DCu);
    DestroyEmptyElements(((CaesareumObject *) object)->parts, 9);
    PlacementBaseDestroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x004E6530. */
void PlacementDestroyLighthouse(void *object)
{
    SetVtable(object, 0x0056F6E8u);
    DestroyEmptyElements(((LighthouseObject *) object)->parts, 2);
    PlacementBaseDestroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00545630. */
void PlacementDestroySmallRoyalTomb(void *object)
{
    SetVtable(object, 0x00570160u);
    DestroyEmptyElements(((SmallRoyalTombObject *) object)->parts, 167);
    PlacementExtendedBaseDestroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x0054F360. */
void PlacementDestroyGrandRoyalTomb(void *object)
{
    SetVtable(object, 0x005701E8u);
    DestroyEmptyElements(((GrandRoyalTombObject *) object)->parts, 513);
    PlacementExtendedBaseDestroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00555D70. */
void PlacementDestroyLargeRoyalTomb(void *object)
{
    SetVtable(object, 0x00570228u);
    DestroyEmptyElements(((LargeRoyalTombObject *) object)->parts, 437);
    PlacementExtendedBaseDestroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00558AD0. */
void PlacementDestroyMediumRoyalTomb(void *object)
{
    SetVtable(object, 0x00570268u);
    DestroyEmptyElements(((MediumRoyalTombObject *) object)->parts, 158);
    PlacementExtendedBaseDestroy(object);
}
