#pragma once

#include "rendering/MonumentSpotAnimation.h"

extern const MonumentAnimScript monumentAnimationScripts[
    MonumentAnimationScriptCount];

typedef struct MonumentSceneData {
    MonumentWorkSpotBinding smallObelisk[10], largeObelisk[18];
    MonumentWorkSpotBinding sphinx[22], sunTemple[13];
    MonumentWorkSpotBinding library[27], abuSimbel[56];
    MonumentWorkSpotBinding caesareum[27], lighthouse[15];
    MonumentWorkSpotBinding royalTomb[75];
    MonumentWorkSpotGroup royalGroups[25];
    int32_t libraryPositionVariant;
} MonumentSceneData;

/* Once per fresh scene, before reading saved state. Pointers must name arrays
 * of 10/18/22/13/27/56/27/15/75 live spots, in the field order above.
 * The bindings borrow these arrays; loaded spot state is never reset here. */
void MonumentSceneDataInitialize(MonumentSceneData *data,
    MonumentSpotAnimation *const spots[9]);
void MonumentSceneLibraryPositionsSetVariant(
    int32_t variant, int32_t *activeVariant);
int32_t RoyalTombSpotTable(int32_t chamberKind);
