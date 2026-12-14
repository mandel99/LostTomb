#pragma once
#include <stddef.h>
#include <stdint.h>
#include "core/RecordGeometry.h"
#include "runtime/CrtEhVector.h"
#include "runtime/LifecycleGuardLive.h"

typedef struct PlacementBaseLive {
    uint32_t vtableWord; /* native pointer value, not dereferenced here */
    uint32_t projectionCount, native08;
    ProjectionRecord projection;
    uint32_t names[3]; /* native pointer words */
} PlacementBaseLive;
typedef struct PlacementHousesLive {
    PlacementBaseLive base;
    ProjectionRecord projection[2];
    uint32_t names[10];
} PlacementHousesLive;
_Static_assert(sizeof(PlacementBaseLive)==0x4c, "base size");
_Static_assert(offsetof(PlacementBaseLive,projection)==0xc, "base record");
_Static_assert(offsetof(PlacementBaseLive,names)==0x40, "base names");
_Static_assert(offsetof(PlacementHousesLive,projection)==0x4c, "house records");
_Static_assert(offsetof(PlacementHousesLive,names)==0xb4, "house names");
_Static_assert(sizeof(PlacementHousesLive)==0xdc, "house object size");

typedef struct PlacementConstructLive {
    const CrtEhVectorHost *vector;
    const LifecycleGuardLive *guard;
    uint32_t baseVtable; /* 0x0056F698 */
    uint32_t houseVtable; /* 0x0056F6E8 */
    uint32_t baseNames[3]; /* 0x005E4578, 0x005E456C, 0x005E4560 */
    uint32_t houseNames[10]; /* 0x005E4934 through 0x005E48C8, descending by 12 */
    /* The native rectangle constructor initializes only words 0..3 of a
       52-byte temporary, then copies ALL words. Caller supplies captured
       stack residue for the other nine words, separately for both frames.
       Do not invent zeroes. The two derived copies reuse the same temporary. */
    uint32_t baseStackTail[9];
    uint32_t houseStackTail[9];
} PlacementConstructLive;
PlacementBaseLive *PlacementBaseConstructLive(
    const PlacementConstructLive *c, PlacementBaseLive *object); /* 0x004E5210 */
PlacementHousesLive *PlacementHousesConstructLive(
    const PlacementConstructLive *c, PlacementHousesLive *object); /* 0x004E6400 */
