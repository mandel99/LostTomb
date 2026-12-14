#include "simulation/FloodSeasonUpdates.h"
#include "core/IntegerClamp.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
_Static_assert(sizeof(FloodplainSettings) == 0x24, "settings stride");
_Static_assert(offsetof(FloodplainSettings, nextQuality) == 0x1c, "quality field");
_Static_assert(offsetof(FloodWorld, lists) == 0x32c64, "native flood lists");
_Static_assert(sizeof(FloodList) == 0x1c, "native list stride");
/* 0x004BD550 */
void FloodplainSettingsBeginSeason(const FloodSeasonContext *c)
{
    FloodplainSettings *s = c->settings;
    const CityRecord *p;
    int32_t duration = s->initialDuration;
    int32_t season = s->initialSeason;
    int32_t quality = s->initialQuality;
    s->duration = duration;
    s->season = season;
    s->nextQuality = quality;
    p = &c->players[*c->currentPlayer];
    s->lastQuality = FloodManagerGetFloodQuality(s, c->buildings,
        p->templeComplexBuildingId, p->templeComplexPlaced);
    FloodManagerComputeNextFloodQuality(s, c->random);
}
/* 0x004BE490: native this += 0x32C40; settings pointer is bound to this subobject. */
void FloodsBeginSeason(const FloodSeasonContext *c)
{
    FloodplainSettingsBeginSeason(c);
}
/* 0x004BED00 */
void FloodManagerDecreaseNextFloodQuality(const FloodSeasonContext *c)
{
    int32_t remainder = (int32_t)CrtRandomNext(c->crtRandom) % 8;
    Int32AddClamped0_100(&c->settings->nextQuality, (-3 - remainder) * 10);
}
/* 0x004BED40 */
void FloodManagerIncreaseNextFloodQuality(const FloodSeasonContext *c)
{
    int32_t remainder = (int32_t)CrtRandomNext(c->crtRandom) % 8;
    Int32AddClamped0_100(&c->settings->nextQuality, (remainder + 3) * 10);
}
/* 0x004BE0D0 */
void FloodListAdvanceRecedePass(FloodList *list,
    const FloodListAdvanceOperations *o)
{
    if (list->recedePasses < 5) {
        ++list->recedePasses;
        o->process(o->userData, list, 0, 1, 1);
    }
}
static void ConstructList(void *context, void *element)
{
    (void)context;
    FloodListConstruct((FloodList *)element);
}
/* 0x004BD2D0 */
FloodWorld *FloodWorldConstruct(const FloodWorldInitContext *c)
{
    FloodplainSettingsSetDefaults(c->settings);
    CrtEhvecCtor(c->vector, c->world->lists, 0x1cu, 30,
        ConstructList, c->destroy, c->elementContext);
    return c->world;
}
/* 0x004BD280 */
FloodWorld *FloodWorldInitializeGlobal(const FloodWorldInitContext *c)
{
    return FloodWorldConstruct(c);
}
