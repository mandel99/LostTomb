/* City score for the mission result. */
#include "scenario/CityScore.h"

#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"

#include <stddef.h>
#include "building/BuildingTypeIds.h"

static const BuildingRecord *ScoreBuilding(const CityScoreContext *c, int32_t id)
{
    return c->buildings + id;
}

static const CityRecord *ScorePlayer(const CityScoreContext *c)
{
    return c->players + *c->currentPlayer;
}

static int32_t SlotProgress(const CityScoreContext *c, const CityScoreOperations *o,
    const CityRecord *player, int32_t id, int32_t *progress)
{
    const int32_t type = ScoreBuilding(c, id)->buildingType;

    switch (type) {
    case Pyramid:
        *progress = o->pyramidProgress(o->userData, id);
        return 1;
    case SmallObelisk:
    case LargeObelisk:
        *progress = ScoreBuilding(c, id)->pyramidWorkPhase;
        return 1;
    case Sphinx:
        *progress = player->sphinxStage * 100 / 16;
        return 1;
    case SunTemple: case Mausoleum: case AlexandriaLibrary: case Caesareum: case Lighthouse: case SmallRoyalTomb:
    case AbuSimbel: case MediumRoyalTomb: case LargeRoyalTomb: case GrandRoyalTomb:
        *progress = o->monumentProgress(o->userData, type, id);
        return 1;
    default:
        return 0;
    }
}

/* _ftol 0x0056133C stores ST(0) with FISTP QWORD and returns the low
   dword in EAX. A result outside the signed 64-bit range (the 0/0 and x/0
   terms of a mission won in its first month) is the integer indefinite
   0x8000000000000000, whose low dword is 0; a large in-range result wraps. */
static int32_t NativeFtolLow(double value)
{
    if (!(value > -9223372036854775808.0 && value < 9223372036854775808.0))
        return 0;
    return (int32_t)(uint32_t)(uint64_t)(int64_t)value;
}

int32_t CityScore(const CityScoreContext *c, const CityScoreOperations *o,
    int32_t periods)
{
    const CityRecord *p;
    int32_t bonus = 0, ratings;
    double value;

    for (int32_t slot = 0; slot < 3; ++slot) {
        int32_t progress;
        p = ScorePlayer(c);
        const int32_t id = p->monumentBuildingIds[slot];
        if (id > 0 && SlotProgress(c, o, p, id, &progress) && progress == 100) {
            p = ScorePlayer(c);
            bonus += c->monumentPoints[(size_t)p->monumentDefinitionIds[slot] * 8u];
        }
    }
    p = ScorePlayer(c);
    ratings = p->kingdomRating + p->prosperityRating + p->cultureRating;
    value = (double)ratings * ((double)p->population * 0.002);
    value += (double)bonus * 20.0 * ((double)bonus / ((double)(periods * periods) * 0.00015625));
    value += (double)p->treasury / ((double)periods * (1.0 / 30.0));
    value *= ((double)p->difficulty + 1.0) * (1.0 / 3.0);
    return NativeFtolLow(value) - p->cityScoreBase;
}
