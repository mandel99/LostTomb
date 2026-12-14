#pragma once

#include "military/NativeOrders.h"
#include "map/FerryRouting.h"
#include "ui/TransportCursor.h"
#include "core/PercentageScale.h"

/* All mutable game records are borrowed actual saved-scene pools. Cursor
 * coordinates/IDs/flags retain their native DWORD/BYTE widths. The tile walker
 * grid must view orders->walkers at its real388-byte stride, not a copied list.
 * The routing aliases documented by NativeOrders.h also apply here. */
typedef struct UnitCommandUiContext {
    const NativeLegionOrderContext *orders;
    const BuildingTypeRecord *buildings;
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const ShipwrightOrderRecord *shipwrightOrders;
    FerryMapContext *shore;
    const TransportCursorGrid *tileWalkers;
    const volatile int32_t *cursorX,*cursorY,*gridStart; /* 0x00BCA2C8/CC/D8 */
    const volatile uint32_t *cursorEnabled; /* 0x00BCA2C4 */
    const volatile uint32_t *panelWarshipId; /* 0x00EADCC4 */
    volatile uint32_t *selectedWarshipId,*selectedTransportId; /* 0x00D05704/00 */
    volatile uint32_t *warshipActive,*transportActive; /* 0x00D0570C/08 */
    volatile uint32_t *activeFormationId; /* 0x00BCB9C0 */
    volatile uint32_t *buttonParameter; /* 0x00D3B198, aliases orders' pointer */
    volatile uint32_t *ordersOpen; /* 0x00EADCC0 */
    const volatile uint32_t *panelMode; /* 0x00EADD50 */
    const volatile uint32_t *cursorImage,*embarkImage,*landImage; /* 0x00E390DC/C8/C4 */
} UnitCommandUiContext;

typedef struct UnitDirectionResult {
    PercentageScaleStatus status;
    uint8_t direction;
} UnitDirectionResult;

/* Actual-layout adapter for the existing single00406720 shared algorithm.
 * It is an ABI/layout reuse, not a second Native owner or a copied game state. */
void UnitLegionOrderButton(const UnitCommandUiContext *context);

/* Real bridge to existing004A45D0 C and its actual004806C0 shore query.
 * It is also suitable as the canonical transport-button assign callback. */
void UnitAssignDock(void *context,int32_t walkerId);

/* Native00406C90/00406DE0/0040BA40 normally return VALUE. An overflow status
 * denotes the original x86#DE at the real004CDE60 child. The host must raise
 * that exception and stop this action; prior native stores already occurred. */
PercentageScaleStatus UnitWarshipButton(const UnitCommandUiContext *context);
PercentageScaleStatus UnitWarshipReturnButton(const UnitCommandUiContext *context);
PercentageScaleStatus UnitTransportTargetInput(const UnitCommandUiContext *context);

void UnitLegionExit(const UnitCommandUiContext *context); /*004071C0*/
void UnitWarshipTargetInput(const UnitCommandUiContext *context); /*0040B830*/
void UnitLegionTargetInput(const UnitCommandUiContext *context); /*0040C440*/
void UnitLegionFortInput(const UnitCommandUiContext *context); /*0040C570*/
void UnitWarshipReturnToDock(const UnitCommandUiContext *context,
    int32_t walkerId); /*004BC670*/

/* Native0051CD80's observed contract is AL (the real caller stores BYTE17).
 * Do not expose unobserved partial-register upper bits as a logical result. */
UnitDirectionResult UnitTargetDirection(
    int32_t x,int32_t y,int32_t targetX,int32_t targetY);

/* Complete0040BDA0: signed wrapped squared distance in EAX and DWORD outputs.
 * The native X/Y publication and subsequent X reload preserve output aliases. */
int32_t UnitLandFarthestOnLine(const NativeOrderLineContext *context,
    int32_t x,int32_t y,int32_t targetX,int32_t targetY,
    int32_t *resultX,int32_t *resultY);
