#include "assets/ImageGroups.h"
#include "walker/EnemySoldierLive.h"
#include "map/TerrainFlags.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
_Static_assert(offsetof(WalkerRecord,cartOffsetX)==0x6c &&
    offsetof(WalkerRecord,cartImageId)==0x180 &&
    offsetof(WalkerRecord,waitTicks)==0x36,"enemy soldier fields");

enum { SoldierFrames = 12, SoldierFightFacing = 11, CartGroup = 152 };
/* Image runs inside the one-sheet enemy groups: eight directions per frame,
   twelve walking frames, then the fighting frames and the corpse frames. */
enum { SheetFightImages = 12 * 8, SheetCorpseImages = 18 * 8,
    ShortSheetCorpseImages = 13 * 8 };

typedef struct SoldierImages { int32_t walk, death, fight; } SoldierImages;

/* The chariot actions build this signed byte table on their stack. */
static const int8_t cartOffsets[8][2] = {
    {22,-18},{27,-3},{23,17},{0,11},{-21,17},{-25,-1},{-17,-17},{0,-12}};

/* Advances the walk frame and returns the walker before its tick. */
static WalkerRecord *SoldierAdvance(const EnemySoldierLive *c,
    uint8_t routeMode)
{
    WalkerRecord *w = &c->walkers[*c->currentWalker];
    if (++w->animationFrame >= SoldierFrames) w->animationFrame = 0;
    w->cartImageId = 0;
    w->crossCountrySetup.speedMultiplier = routeMode;
    return w;
}

/* Returns the walker before its tick, or NULL once a walker on a blocked tile is removed. */
static WalkerRecord *SoldierPrepare(const EnemySoldierLive *c,
    uint8_t routeMode)
{
    const int32_t id = *c->currentWalker;
    WalkerRecord *w = &c->walkers[id];
    if ((c->terrain[w->gridOffset] & TerrainMaskWaterFloodplain) == TerrainMaskWaterFloodplain) {
        c->removeWalker(c->userData, id);
        return NULL;
    }
    return SoldierAdvance(c, routeMode);
}

static WalkerRecord *SoldierTick(const EnemySoldierLive *c)
{
    c->soldierTick(c->userData);
    return &c->walkers[*c->currentWalker];
}

static int32_t SoldierFacing(const WalkerRecord *w)
{
    if (w->actionState == WalkerActionFighting) return (int8_t)w->attackDirection;
    if ((int8_t)w->direction >= 8) return (int8_t)w->previousDirection;
    return (int8_t)w->direction;
}

/* A formation that fired a volley keeps facing its walking direction. */
static int32_t VolleyFacing(const EnemySoldierLive *c, const WalkerRecord *w,
    int32_t formation)
{
    if (w->actionState != WalkerActionFighting && c->formations[formation].missileFired)
        return (int8_t)w->direction;
    return SoldierFacing(w);
}

static int32_t PublishDirection(const EnemySoldierLive *c, int32_t direction)
{
    direction -= *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    return direction;
}

/* The enemy sets: the first group when open play is set, the second otherwise. */
static SoldierImages EnemyImages(const EnemySoldierLive *c, int32_t first, int32_t second)
{
    const int32_t group = *c->openPlay ? first : second;
    return (SoldierImages){c->imageGroups[group][0], c->imageGroups[group + 1][0],
        c->imageGroups[group + 2][0]};
}

static SoldierImages KingdomImages(const EnemySoldierLive *c, int32_t group)
{
    return (SoldierImages){c->imageGroups[group][0], c->imageGroups[group + 1][0],
        c->imageGroups[group + 2][0]};
}

static int32_t FightImage(uint8_t frame, int32_t direction, int32_t fight)
{
    if (frame < 12) return direction + fight;
    return direction + ((frame - 12) / 2) * 8 + fight;
}

static void SoldierImage(const EnemySoldierLive *c, WalkerRecord *w,
    int32_t direction, SoldierImages images, int volley)
{
    if (w->actionState == WalkerActionFighting)
        w->imageId = FightImage(w->combatDelay, direction, images.fight);
    else if (volley && w->actionState == EnemyActionRegrouping)
        w->imageId = direction + c->missileOffsets[w->combatDelay >> 1] * 8 + images.fight;
    else if (w->actionState == WalkerActionDying)
        w->imageId = images.death + c->corpseOffsets[w->waitTicks / 2];
    else if (w->direction == SoldierFightFacing)
        w->imageId = images.fight + (w->animationFrame >> 1) * 8 + direction;
    else
        w->imageId = images.walk + w->animationFrame * 8 + direction;
}

static void SoldierCart(const EnemySoldierLive *c, WalkerRecord *w,
    int32_t direction)
{
    w->cartImageId = c->imageGroups[CartGroup][0] + w->animationFrame * 8 + direction;
    w->cartOffsetX = cartOffsets[direction][0];
    w->cartOffsetY = cartOffsets[direction][1];
}

void WalkerEnemyArcherActionLive(const EnemySoldierLive *c)
{
    WalkerRecord *w = SoldierPrepare(c, TerrainUsageRoads);
    int32_t direction, formation;
    if (w == NULL) return;
    formation = w->formationIndex;
    w = SoldierTick(c);
    direction = PublishDirection(c, VolleyFacing(c, w, formation));
    SoldierImage(c, w, direction, EnemyImages(c, 100, 253), 1);
}

void WalkerEnemyInfantryActionLive(const EnemySoldierLive *c)
{
    WalkerRecord *w = SoldierPrepare(c, TerrainUsageRoads);
    int32_t direction;
    if (w == NULL) return;
    w = SoldierTick(c);
    direction = PublishDirection(c, SoldierFacing(w));
    SoldierImage(c, w, direction, EnemyImages(c, 103, 257), 0);
}

void WalkerEnemyChariotActionLive(const EnemySoldierLive *c)
{
    WalkerRecord *w = SoldierPrepare(c, TerrainUsageRoads);
    int32_t direction;
    if (w == NULL) return;
    w = SoldierTick(c);
    direction = PublishDirection(c, SoldierFacing(w));
    SoldierImage(c, w, direction, EnemyImages(c, 106, 266), 0);
    SoldierCart(c, w, direction);
}

void WalkerKingdomInfantryActionLive(const EnemySoldierLive *c)
{
    WalkerRecord *w = SoldierPrepare(c, TerrainUsageAttack);
    int32_t direction;
    if (w == NULL) return;
    w = SoldierTick(c);
    if (w->actionState == WalkerActionFighting) {
        c->playSound(c->userData, *c->currentWalker, 12, 2);
        w = &c->walkers[*c->currentWalker];
        direction = (int8_t)w->attackDirection;
    } else {
        direction = SoldierFacing(w);
    }
    direction = PublishDirection(c, direction);
    SoldierImage(c, w, direction, KingdomImages(c, ImageGroupKingdomInfantry), 0);
}

void WalkerKingdomArcherActionLive(const EnemySoldierLive *c)
{
    WalkerRecord *w = SoldierPrepare(c, TerrainUsageAttack);
    int32_t direction, id;
    if (w == NULL) return;
    w = SoldierTick(c);
    id = *c->currentWalker;
    direction = PublishDirection(c, SoldierFacing(w));
    if (w->actionState == WalkerActionFighting) {
        c->playSound(c->userData, id, 11, 2);
        w = &c->walkers[*c->currentWalker];
        w->imageId = FightImage(w->combatDelay, *c->imageDirection, c->imageGroups[ImageGroupKingdomArcherAttack][0]);
        return;
    }
    SoldierImage(c, w, direction, KingdomImages(c, ImageGroupKingdomArcher), 0);
}

void WalkerKingdomChariotActionLive(const EnemySoldierLive *c)
{
    WalkerRecord *w = SoldierPrepare(c, TerrainUsageAttack);
    int32_t direction, id;
    if (w == NULL) return;
    w = SoldierTick(c);
    id = *c->currentWalker;
    direction = PublishDirection(c, SoldierFacing(w));
    if (w->actionState == WalkerActionFighting) {
        c->playSound(c->userData, id, 13, 2);
        w = &c->walkers[*c->currentWalker];
        direction = *c->imageDirection;
        w->imageId = FightImage(w->combatDelay, direction, c->imageGroups[ImageGroupKingdomChariotAttack][0]);
    } else {
        SoldierImage(c, w, direction, KingdomImages(c, ImageGroupKingdomChariot), 0);
    }
    SoldierCart(c, w, direction);
}

/* Types 46-53 draw from one sheet: walking first, then fighting and corpses. */
static void SheetArcherImage(const EnemySoldierLive *c, WalkerRecord *w,
    int32_t direction, int32_t sheet)
{
    if (w->direction == SoldierFightFacing)
        w->imageId = direction + w->animationFrame * 8 + sheet;
    else if (w->actionState == WalkerActionFighting)
        w->imageId = direction + sheet;
    else if (w->actionState == EnemyActionRegrouping)
        w->imageId = direction + c->missileOffsets[w->combatDelay >> 1] * 8 + SheetFightImages + sheet;
    else if (w->actionState == WalkerActionDying)
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + sheet + SheetCorpseImages;
    else
        w->imageId = direction + w->animationFrame * 8 + sheet;
}

static void SheetArcherAction(const EnemySoldierLive *c, WalkerRecord *w)
{
    int32_t direction, formation;
    formation = w->formationIndex;
    w = SoldierTick(c);
    direction = PublishDirection(c, VolleyFacing(c, w, formation));
    SheetArcherImage(c, w, direction, c->imageGroups[ImageGroupInfantryWalkAlternate][0]);
}

void WalkerEnemySkirmisherActionLive(const EnemySoldierLive *c)
{
    SheetArcherAction(c, SoldierAdvance(c, TerrainUsageRoads));
}

void WalkerEnemyHeavyArcherActionLive(const EnemySoldierLive *c)
{
    WalkerRecord *w;
    int32_t direction, sheet;
    (void)SoldierAdvance(c, TerrainUsageRoads);
    w = SoldierTick(c);
    direction = PublishDirection(c, SoldierFacing(w));
    sheet = c->imageGroups[ImageGroupInfantryWalkAlternate][0];
    if (w->direction != SoldierFightFacing && w->actionState == WalkerActionDying)
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + sheet + ShortSheetCorpseImages;
    else
        w->imageId = direction + w->animationFrame * 8 + sheet;
}

void WalkerEnemyHeavyInfantryActionLive(const EnemySoldierLive *c)
{
    WalkerRecord *w;
    int32_t direction, sheet;
    (void)SoldierAdvance(c, TerrainUsagePreferRoads);
    w = SoldierTick(c);
    direction = PublishDirection(c, SoldierFacing(w));
    sheet = c->imageGroups[ImageGroupChariotWalkAlternate][0];
    if (w->direction == SoldierFightFacing || w->actionState == WalkerActionFighting)
        w->imageId = direction + (w->animationFrame >> 1) * 8 + SheetFightImages + sheet;
    else if (w->actionState == WalkerActionDying)
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + sheet + SheetCorpseImages;
    else
        w->imageId = direction + w->animationFrame * 8 + sheet;
}

/* Types 49, 50, 51 and 53 only publish their facing; their image stays. */
static void FacingOnly(const EnemySoldierLive *c, uint8_t routeMode)
{
    (void)SoldierAdvance(c, routeMode);
    (void)PublishDirection(c, SoldierFacing(SoldierTick(c)));
}

void WalkerBarbarianInfantryActionLive(const EnemySoldierLive *c) { FacingOnly(c, TerrainUsageAttack); }

void WalkerBarbarianChariotActionLive(const EnemySoldierLive *c) { FacingOnly(c, TerrainUsageRoads); }

void WalkerBarbarianArcherActionLive(const EnemySoldierLive *c)
{
    WalkerRecord *w = SoldierAdvance(c, TerrainUsageAttack);
    const int32_t formation = w->formationIndex;
    w = SoldierTick(c);
    (void)PublishDirection(c, VolleyFacing(c, w, formation));
}

void WalkerBarbarianHeavyArcherActionLive(const EnemySoldierLive *c)
{
    WalkerRecord *w = SoldierPrepare(c, TerrainUsagePreferRoads);
    if (w != NULL) SheetArcherAction(c, w);
}

void WalkerEnemyEliteInfantryActionLive(const EnemySoldierLive *c)
{
    if (SoldierPrepare(c, TerrainUsageRoads) == NULL) return;
    (void)PublishDirection(c, SoldierFacing(SoldierTick(c)));
}
