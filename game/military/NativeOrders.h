#pragma once

#include "military/LegionOrders.h"
#include "map/AccessRouting.h"
#include "map/NativeLeafQueries.h"
#include "map/WaterRouting.h"
#include "runtime/CityWarning.h"
#include "walker/RecordQueries.h"
#include "core/X87Numeric.h"
#include "military/FormationRecord.h"

/* Shared existing x87 primitives; no separate Native owner/rewrite credit. */
void OrderLineSlopes80(int32_t deltaX,int32_t deltaY,
    Float80 *slope,Float80 *inverse);
uint32_t OrderLineEqualMax80(const Float80 *value);
int32_t OrderLineIntersection80(int32_t origin,int32_t delta,
    const Float80 *ratio);

typedef struct NativeOrderRouteContext {
    RoutingSearchState *search;
    const WaterTargetContext *friendly;
} NativeOrderRouteContext;

typedef struct NativeOrderLineContext {
    const WaterRoutingContext *water;
    const volatile uint32_t *terrain;
} NativeOrderLineContext;

/* Original formation and walker overlays are retained. In these owners,
 * formation BYTE66 is the order mode, BYTE73 is the disabled flag, WORD7E/80
 * are return flags, DWORD84 is the direct/standard walker and DWORD8C is the
 * attack task. Walker DWORD134/13C/140 are reset/target-coordinate overlays.
 * Scalars in search retain the native queue/counter state between real calls.
 * In this combined context, line.water must share search's distance/queue and
 * must point its origin/start/head/tail to search's corresponding scalars.
 * A native binding initializes origin from BCA2D8 and publishes the mutable
 * shared state to EAE004/00C/008 and EADFD4 on return. Origin remains read-only.
 * All terrain/routing arrays require the original sentinel-border backing. */
typedef struct NativeLegionOrderContext {
    FormationRecord *formations;      /* 0x00BCB9C8 */
    WalkerRecord *walkers;          /* 0x00BCD5F8 */
    int16_t *slotWalkers;                      /* 0x00D04E58 */
    NativeOrderRouteContext route;
    NativeOrderLineContext line;
    CityWarningContext *warnings;
    const volatile uint8_t *commandLocked; /* 0x00E38E60 */
    const volatile uint32_t *buttonParameter; /* 0x00D3B198 */
    const volatile uint32_t *currentWalkerId; /* 0x00D056F8 */
    const volatile uint32_t *selectedFormationId; /* 0x00EADCCC */
    volatile uint8_t *redrawUnits, *redrawCity; /* 0x00E38DDA/E38DCA */
} NativeLegionOrderContext;

/* Complete native00518400: full EAX0/1; direct real0051AFF0 dependency. */
uint32_t LegionCitizenRouteNoFerry(
    const NativeOrderRouteContext *context,
    int32_t x,int32_t y,int32_t targetX,int32_t targetY);

/* Complete native0040C180: full signed EAX, wrapping squared distance.
 * Output DWORDs preserve native X-then-Y publication, including aliasing.
 * The current hardware x87 control word is inherited, as in the original. */
int32_t LegionWaterFarthestOnLine(
    const NativeOrderLineContext *context,
    int32_t x,int32_t y,int32_t targetX,int32_t targetY,
    int32_t *resultX,int32_t *resultY);

/* Native004B6400/66E0/6A40 return full EAX0/1. Only the original quiet
 * parameter's low BYTE is observed; command004B6C20 uses its full signed value
 * for the -1 branch and writes its low BYTE to the standard walker. */
uint32_t FormationLegionMoveToNative(
    const NativeLegionOrderContext *context,
    int32_t x,int32_t y,int32_t formationId,uint8_t quiet);
uint32_t FormationLegionAttackNearNative(
    const NativeLegionOrderContext *context,
    int32_t x,int32_t y,int32_t formationId,uint32_t task);
uint32_t FormationLegionReturnToFortNative(
    const NativeLegionOrderContext *context,
    int32_t x,int32_t y,int32_t formationId);
void FormationLegionToStandardNative(
    const NativeLegionOrderContext *context,
    int32_t formationId,int32_t command);
void LegionReturnButtonNative(
    const NativeLegionOrderContext *context); /*00406FB0*/
