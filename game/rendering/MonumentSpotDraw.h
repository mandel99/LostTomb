#pragma once

#include "rendering/MonumentSpotAnimation.h"
#include "building/TypeQueries.h"

typedef struct MonumentSpotDrawOperations {
    void *userData;
    /* 0x0053E590 receiver 0x00F55BB0 */
    void (*drawImage)(void *userData,int32_t image,int32_t x,int32_t y);
} MonumentSpotDrawOperations;

typedef struct MonumentSpotGroupDrawContext {
    const MonumentSpotDrawContext *draw; /* C view of the scripts */
    const MonumentWorkSpotBinding *sphinx;     /* 0x005C2748 */
    const MonumentWorkSpotBinding *sunTemple; /* 0x00596080 */
    const MonumentWorkSpotBinding *library;    /* 0x0059EDE8 */
    const MonumentWorkSpotBinding *abuSimbel; /* 0x005A8140 */
    const MonumentWorkSpotBinding *caesareum;  /* 0x005AD210 */
    const MonumentWorkSpotBinding *lighthouse; /* 0x005B0058 */
    /* Three bindings per royal tomb spot table, in table order. */
    const MonumentWorkSpotBinding *royalTomb; /* 0x005BE508 */
    const BuildingTypeRecord *buildings;       /* 0x007999D8 */
    int32_t (*royalTombSpotTable)(void *userData,int32_t chamberKind);
    const MonumentSpotDrawOperations *operations;
    int32_t *libraryPositionVariant;                /* 0x00704DC0 */
} MonumentSpotGroupDrawContext;

void SphinxDrawWorkSpots(
    MonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*0041FFF0*/
void SunTempleDrawWorkSpots(
    MonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*00420050*/
void LibraryDrawWorkSpots(
    MonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*004206F0*/
void AbuSimbelDrawWorkSpots(
    MonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*00420A30*/
void CaesareumDrawWorkSpots(
    MonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*00420D60*/
void LighthouseDrawWorkSpots(
    MonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*00421060*/
void RoyalTombDrawWorkSpots(
    MonumentSpotGroupDrawContext *,int32_t x,int32_t y,
    int32_t buildingId); /*00421920*/
