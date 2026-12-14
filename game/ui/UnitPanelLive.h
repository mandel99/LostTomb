#pragma once

#include "ui/BuildingInfoDrawLive.h"
#include "core/PercentageScale.h"
#include "military/FormationRecord.h"

typedef struct UnitPanelFont {
    const BitmapFont *font;
    const volatile int32_t *id;
} UnitPanelFont;

/* Actual EADCB8 info window,264-byte buildings,388-byte walkers and144-byte
 * formations. Text, layout, image and pixel providers share their native live
 * scratch and the already locked drawing surface. pixels' backing/pitch must
 * match images' surface/pitch; layout.outerPanel's tileX/y alias images.clip drawX/y.
 * No replacement draw hooks. */
typedef struct UnitPanelLiveContext {
    volatile BuildingInfoLiveState *window; /* 0x00EADCB8 */
    const BuildingRecord *buildings; /* 0x007999D8 */
    const WalkerRecord *walkers; /* 0x00BCD5F8 */
    const FormationRecord *formations; /* 0x00BCB9C8 */
    const InfoLayoutDrawContext *layout;
    const UiTextLayoutContext *text;
    const BitmapTextCatalogWrappedNativeContext *wrapped;
    ImageDrawContext *images;
    GraphicsPrimitives *pixels;
    const volatile uint32_t *pixelFormat; /* 0x00E3914C, actual entire DWORD */
    uint32_t *pixelReadScratch; /*0x00605B70*/
    volatile int32_t *textWidth; /*0x00E20778; aliases text.drawing.cursorX*/
    const volatile int32_t *focusPrimary,*focusSecondary; /* 0x007056C8, 0x007056C4 */
    const volatile int32_t *transportButtonBase,*warshipButtonBase; /* 0x00F55CE4, 0x00F55CDC */
    const volatile int32_t *experienceIconBase; /*0x00F5642C*/
    UnitPanelFont normal,title,heading,description; /* F56F8C/FB4/F9C/F94 */
    const volatile int32_t *legionBadgeBase,*legionTypeBase; /* 0x00F56814, 0x00F5680C */
    const volatile int32_t *legionMoraleBase,*legionExperienceBase; /* 0x00F565CC, 0x00F56B1C */
    const volatile int32_t *charioteerButtonBase,*archerButtonBase,*infantryButtonBase; /* 0x00F55CD4, 0x00F55CCC, 0x00F55CC4 */
    const volatile int32_t *mapOrientation; /*0x00BCA2E0, entire DWORD*/
    const volatile int32_t *activeRecruiterCount; /* 0x007058B8, entire DWORD: no-soldiers text selector */
} UnitPanelLiveContext;

/* Native50FC10 returns complete EAX3..8, not a partial-register char.
 * Its real percentage child can raise#DE; status propagates that exception.
 * Native50FC70 returns complete EAX28..30 and reads only walker BYTE154. */
PercentageScaleResult UnitPanelHullText(
    const UnitPanelLiveContext *,int32_t walkerId);
int32_t UnitPanelCrewText(const UnitPanelLiveContext *,int32_t walkerId);

/* Complete4CF090 over the real read/AND/OR pixel providers. The target must
 * have the original native backing; this routine performs no added clipping. */
void UnitPanelGreyRect(const UnitPanelLiveContext *,
    int32_t x,int32_t y,int32_t width,int32_t height,uint32_t shift);

/* Normal return is VALUE. Other status is the actual004CDE60#DE boundary;
 * host bindings must raise it immediately, retaining prior graphics/state. */
PercentageScaleStatus UnitPanelDrawTransport(const UnitPanelLiveContext *); /*0x0050F320*/
PercentageScaleStatus UnitPanelDrawTransportOrders(
    const UnitPanelLiveContext *,int32_t walkerId); /*0x0050F890*/
PercentageScaleStatus UnitPanelDrawWarship(const UnitPanelLiveContext *); /*0x0050FCA0*/
PercentageScaleStatus UnitPanelDrawWarshipOrders(
    const UnitPanelLiveContext *,int32_t walkerId); /*0x0050FE50*/
void UnitPanelDrawLegionForeground(const UnitPanelLiveContext *,
    int32_t formationId); /*0x00510B00*/
PercentageScaleStatus UnitPanelDrawLegion(const UnitPanelLiveContext *,
    int32_t formationId); /*0x005101B0*/

/* The actual row input is already the complete4F96E0 implementation in
 * BuildingInfoLive.c, including modes4/5/6 and the legion return row. Bind
 * its real GenericButton rows to unit_command_ui; do not add another owner.
 * Legion background5101B0 calls the distinct53FA40 mirrored renderer with
 * the same actual F55BB0 image/pixel/clip/state view as ordinary53E590. */
