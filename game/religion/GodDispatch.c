/* God effect dispatcher 0x004C47A0, festivals and the pyramid hurry blessing. */
#include "religion/GodEffects.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "building/BuildingTypeIds.h"

#include "core/IntegerClamp.h"
#include "simulation/CultureRatings.h"
#include "walker/RecordQueries.h"
#include "ui/MessageIds.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerStateIds.h"
#include "religion/GodIds.h"
#include "building/BuildingStateIds.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"

enum {
    WalkerSlots = 2000,
    
    NoLimit = 999999,
    CelebrantGroups = 4,
    Gods = 5
};

static BuildingRecord *Records(GodEffectContext *c)
{
    return c->buildings;
}

static CityRecord *City(GodEffectContext *c)
{
    return &c->cities[*c->currentPlayer];
}

static void Post(GodEffectContext *c, int32_t message)
{
    CityMessagePost(c->messages, message, 0, 0, NULL, 0);
}

/* CRT rand() parity and remainders use signed C semantics, as natively. */
static int32_t CrtRand(GodEffectContext *c)
{
    return (int32_t)CrtRandomNext(c->crtRandom);
}

static int Coin(GodEffectContext *c)
{
    return CrtRand(c) % 2 == 0;
}

static void ReligionManagerUpdateDeityMood(CityRecord *p, int32_t god, int32_t delta)
{
    p->godDisplayedMoods[god] = (int8_t)(uint8_t)((uint8_t)p->godDisplayedMoods[god] + (uint8_t)delta);
}

static int32_t PartCount(const GodEffectContext *c, uint8_t variant)
{
    return c->pyramidStyle == 5 ? c->styleFivePartCounts[variant]
                                 : c->regularPartCounts[variant];
}

/* Celebrant counter slots: DWORD index from 0x00D0569C. */
static void SequenceNext(GodEffectContext *c, WalkerRecord *w,
    int32_t slot, int32_t group, int32_t limit)
{
    int32_t *counter = &c->celebrantCounters[slot];

    w->nameId = (int16_t)*counter;
    ++*counter;
    w->nameGroup = group;
    if (*counter > limit) {
        *counter = 0;
    }
}

/* 0x00461B20: spawn one festival celebrant from a building with road access. */
void UniqueBuildingSpawnCelebrant(GodEffectContext *c, int32_t buildingId)
{
    BuildingRecord *b = &c->buildings[buildingId];
    WalkerRecord *w;
    int32_t walkerId;
    uint8_t variant;

    if (MapHasRoadAccess(c->roadAccess, b->x, b->y, b->size) == 0) {
        return;
    }
    walkerId = WalkerCreate(c->walkerCreate, b->player, FestivalPriest,
        *c->roadAccess->resultX, *c->roadAccess->resultY, WalkerDirectionTop);
    b->walkerId = (int16_t)walkerId;
    w = &c->walkers[walkerId];
    w->actionState = FestivalPriestActionCreated;
    w->buildingId = (int16_t)buildingId;
    w->waitTicks = 0;
    switch (b->buildingType) {
    case Bandstand: case Conservatory:
        variant = 0x10;
        break;
    case Booth: case SenetHouse: case JugglerSchool: case Zoo:
        variant = 0x0f;
        break;
    case Pavilion: case DanceSchool:
        variant = 0x11;
        break;
    case ScribalSchool: case Library:
        variant = 0x1d;
        break;
    case TempleOsiris: case TempleRa: case TemplePtah: case TempleSeth: case TempleBast: case TempleComplexOsiris:
    case TempleComplexRa: case TempleComplexPtah: case TempleComplexSeth: case TempleComplexBast: case TempleGod5: case TempleComplexGod5:
        variant = 0x1b;
        break;
    default:
        variant = 0x28;
        break;
    }
    w->resourceId = variant;
    /* Native cases 5 and 0x1E are unreachable from the variants above. */
    switch (variant) {
    case 0x0f: SequenceNext(c, w, 8, 0x107, 0x1f); break;
    case 0x10: SequenceNext(c, w, 7, 0x108, 0x1f); break;
    case 0x11: SequenceNext(c, w, 6, 0x109, 0x0f); break;
    case 0x1b:
        switch (BuildingGroupIndex(Records(c), w->buildingId)) {
        case Osiris: SequenceNext(c, w, 5, 0x10a, 0x0f); break;
        case Ra: SequenceNext(c, w, 4, 0x10b, 0x0f); break;
        case Ptah: SequenceNext(c, w, 3, 0x10c, 0x0f); break;
        case Seth: SequenceNext(c, w, 2, 0x10d, 0x0f); break;
        case Bast: SequenceNext(c, w, 1, 0x10e, 0x0f); break;
        default: break;
        }
        break;
    case 0x1d: SequenceNext(c, w, 0, 0x10f, 0x1f); break;
    default: SequenceNext(c, w, 14, 0x101, 0x1f); break; /* 0x28 */
    }
}

/* 0x00461950: distribute `total` celebrants over four building groups. */
void UniqueBuildingSpawnCelebrants(GodEffectContext *c, int32_t total)
{
    int32_t quota[CelebrantGroups] = {0};
    int32_t pending[CelebrantGroups];

    for (int32_t g = 0; g < CelebrantGroups; ++g) {
        const int32_t share = (c->celebrantPercent[g] * total) / 100;
        quota[g] = g == 0 ? share : quota[g] + share;
        pending[g] = 0;
        for (const int32_t *t = c->celebrantTypes[g]; *t != 0; ++t) {
            pending[g] += c->activeBuildingCounts[*t];
        }
        if (g != 3) {
            quota[g + 1] = 0;
        }
        if (quota[g] < pending[g]) {
            pending[g] = quota[g];
        } else if (pending[g] < quota[g] && g != 3) {
            quota[g + 1] = quota[g] - pending[g]; /* overflow to the next group */
        }
    }
    for (int32_t id = 0; id <= *c->highestBuildingId; ++id) {
        const BuildingRecord *b = &c->buildings[id];
        const BuildingRecord *main;
        int done = 1;

        if (b->state != BuildingStateInUse) {
            continue;
        }
        main = &c->buildings[BuildingFollowLink(Records(c), id)];
        if (main->numWorkers == 0 && main->houseSize == 0) {
            continue;
        }
        if (main->houseSize != 0 && main->housePopulation == 0) {
            continue;
        }
        for (int32_t g = 0; g < CelebrantGroups; ++g) {
            if (pending[g] == 0) {
                continue;
            }
            done = 0;
            for (const int32_t *t = c->celebrantTypes[g]; *t != 0; ++t) {
                if (b->buildingType == *t) {
                    --pending[g];
                    UniqueBuildingSpawnCelebrant(c, id);
                }
                if (pending[g] == 0) {
                    break;
                }
            }
        }
        if (done) {
            return;
        }
    }
}

/* 0x004F3AA0: hurry pyramid construction; records the smallest remaining work. */
void MonumentHurryWork(GodEffectContext *c, int32_t months)
{
    int32_t best = NoLimit;

    for (int32_t id = 1; id < *c->highestBuildingId; ++id) {
        const BuildingRecord *b = &c->buildings[id];
        int32_t remaining = NoLimit;

        if (b->state != BuildingStateInUse || b->buildingType != Pyramid) {
            continue;
        }
        for (int32_t walkerId = 1; walkerId < WalkerSlots; ++walkerId) {
            WalkerRecord *w = &c->walkers[walkerId];
            const uint8_t type = w->type;

            if (w->state == WalkerStateUnused) {
                continue;
            }
            if (type == Laborer) {
                if (w->destinationBuildingId < id) {
                    continue;
                }
            } else if (type != StoneMason && type != Carpenter && type != Bricklayer && type != SledPuller) {
                continue;
            }
            if (w->destinationBuildingId < PartCount(c, b->pyramidSizeVariant) + id) {
                w->actionState = WalkerActionDying;
                WalkerDetachFromTile(c->tileChain, walkerId);
            }
        }
        if (b->pyramidWorkPhase < 2) {
            if (PyramidReadyForCompletion(c, id) == 0) {
                remaining = PartCount(c, b->pyramidSizeVariant) * months;
            }
        } else {
            PyramidProgressReport report;
            int32_t limit;

            PyramidBuildProgressReport(c->pyramidSummary, id, &report);
            remaining = (report.prepTotal - report.prepDone) + 1;
            limit = PartCount(c, b->pyramidSizeVariant) * months * 2;
            if (limit < remaining) {
                remaining = limit;
            }
        }
        if (remaining < best) {
            best = remaining;
        }
        id += PartCount(c, b->pyramidSizeVariant) - 1;
    }
    if (*c->highestBuildingId > 1 && best != NoLimit) {
        *c->pyramidHurryFlag = 1;
        *c->pyramidHurryParts = best;
    }
}

/* 0x004EA000: monthly festival countdown; holds the festival when it expires. */
void ReligionManagerFestivalMonthlyUpdate(GodEffectContext *c)
{
    CityRecord *p = City(c);
    int32_t message = 0;

    if (p->festivalWaitA != 0) {
        --p->festivalWaitA;
    }
    if (p->festivalWaitB != 0) {
        --p->festivalWaitB;
    }
    if (p->festivalSize < FestivalCommon) {
        return;
    }
    if (--p->festivalMonthsLeft > 0) {
        return;
    }
    if (p->festivalWaitA < 1) {
        switch (p->festivalSize) {
        case FestivalCommon:
            BuildingAdjustHouseSentiment(Records(c), 6);
            ReligionManagerUpdateDeityMood(p, p->festivalGod, 1);
            break;
        case FestivalLavish:
            BuildingAdjustHouseSentiment(Records(c), 10);
            ReligionManagerUpdateDeityMood(p, p->festivalGod, 2);
            break;
        case FestivalGrand:
            BuildingAdjustHouseSentiment(Records(c), 15);
            ReligionManagerUpdateDeityMood(p, p->festivalGod, 3);
            break;
        case FestivalOfBast:
            BuildingAdjustHouseSentiment(Records(c), 15);
            for (int32_t god = Osiris; god < Gods; ++god) {
                if (god != Bast) {
                    ReligionManagerUpdateDeityMood(p, god, 3);
                }
            }
            break;
        default:
            break;
        }
    } else if (p->festivalWaitB < 1) {
        int32_t delta;
        switch (p->festivalSize) {
        case FestivalCommon: delta = 2; ReligionManagerUpdateDeityMood(p, p->festivalGod, 1); break;
        case FestivalLavish: delta = 3; ReligionManagerUpdateDeityMood(p, p->festivalGod, 2); break;
        case FestivalGrand: delta = 5; ReligionManagerUpdateDeityMood(p, p->festivalGod, 5); break;
        default: delta = 0; break;
        }
        if (delta != 0) {
            BuildingAdjustHouseSentiment(Records(c), (int8_t)delta);
        }
    }
    *c->event54Popup = 1;
    p->monthsSinceFestival = 1;
    p->godMonthsSinceFestival[p->festivalGod] = 0;
    switch (p->festivalSize) {
    case FestivalCommon: message = MessageCommonFestival; break;
    case FestivalLavish: message = MessageLavishFestival; break;
    case FestivalGrand: message = MessageGrandFestival; break;
    default: break;
    }
    if (message != 0) {
        Post(c, message);
    }
    UniqueBuildingSpawnCelebrants(c, p->festivalSize * 10);
    p->festivalSize = FestivalNone;
    p->festivalMonthsLeft = 0;
}

/* Pyramid-hurry message: native passes a 15-WORD block of which only words
   0, 1 and 8 are written; the remaining stack words are unobserved (zero here). */
static void ReligionManagerPostMonumentHurry(GodEffectContext *c, int32_t god, int16_t kind)
{
    static const int16_t godNames[Gods] = {0x254, 0x255, 0x256, 0x257, 0x258};
    int16_t parameters[15] = {0};

    parameters[0] = kind;
    parameters[1] = 0x251;
    parameters[8] = godNames[god];
    *c->event54Popup = 1;
    CityMessagePost(c->messages, MessageTextTemplate, 0, 0, parameters, 0);
}

static void ReligionManagerMajorBlessing(GodEffectContext *c, int32_t god)
{
    CityRecord *p = City(c);

    if ((uint32_t)god > Bast) return; /* the native jump tables: ja past the dispatcher */
    switch (god) {
    case Osiris:
        if (!Coin(c)) {
            Post(c, MessageOsirisBlessesYou);
            Int32AddClamped0_100(c->floodQuality, ((CrtRand(c) % 3) * 5 + 10) * 2);
            return;
        }
        Post(c, MessageBlessingFromOsiris);
        p->osirisDoubleFarmYield = 1;
        return;
    case Ra:
        if (!Coin(c)) {
            Post(c, MessageBlessingFromRaReputation);
            CityRatingsChangeKingdom(&p->kingdomRating, 15);
            return;
        }
        Post(c, MessageBlessingFromRaTrade);
        p->raExportsBonusMonths = 12;
        return;
    case Ptah:
        Post(c, SethStorageCurse(c) == 0 ? MessageBlessingFromPtahNoRoom : MessageBlessingFromPtahStorageYard);
        return;
    case Seth:
        Post(c, MessageBlessingFromSeth);
        p->enemiesToLeave = 10;
        return;
    default:
        Post(c, MessageBlessingFromBast);
        BastMajorBlessing(c->bast);
        return;
    }
}

static void ReligionManagerMinorBlessing(GodEffectContext *c, int32_t god)
{
    CityRecord *p = City(c);

    if ((uint32_t)god > Bast) return; /* the native jump tables: ja past the dispatcher */
    switch (god) {
    case Osiris:
        Post(c, MessageSmallBlessingFromOsiris);
        Int32AddClamped0_100(c->floodQuality, (CrtRand(c) % 4) * 5 + 5);
        return;
    case Ra:
        if (!Coin(c)) {
            Post(c, MessageMinorBlessingFromRaReputation);
            CityRatingsChangeKingdom(&p->kingdomRating, 5);
            return;
        }
        Post(c, MessageMinorBlessingFromRaTrade);
        p->raTradeBonusMonths = 12;
        return;
    case Ptah:
        Post(c, MessageMinorBlessingFromPtah);
        (void)PtahMinorBlessing(Records(c), c->buildingCountTotal,
            c->industryActiveCount, c->crtRandom, c->workshopState);
        return;
    case Seth:
        Post(c, MessageMinorBlessingFromSeth);
        p->forceRequestResolution = 10;
        return;
    default:
        Post(c, MessageSmallBlessingFromBast);
        p->festivalSize = FestivalOfBast;
        p->festivalMonthsLeft = 1;
        p->festivalWaitA = 1;
        p->festivalGod = Osiris;
        ReligionManagerFestivalMonthlyUpdate(c);
        p = City(c);
        p->godMonthsSinceFestival[1] = 0;
        p->godMonthsSinceFestival[2] = 0;
        p->godMonthsSinceFestival[3] = 0;
        return;
    }
}

static void ReligionManagerMajorWrath(GodEffectContext *c, int32_t god)
{
    CityRecord *p = City(c);

    if ((uint32_t)god > Bast) return; /* the native jump tables: ja past the dispatcher */
    switch (god) {
    case Osiris:
        if (!Coin(c)) {
            Post(c, MessageWrathOfOsirisLocusts);
            CityLocustsStart(Records(c), c->locustCountdown);
            return;
        }
        Post(c, MessageWrathOfOsirisNoFlood);
        Int32AddClamped0_100(c->floodQuality, (-2 - CrtRand(c) % 3) * 10);
        return;
    case Ra:
        if (CrtRand(c) % 3 == 0) {
            Post(c, MessageWrathOfRaLessTrade);
            p->raTradePenaltyMonths = 12;
            return;
        }
        if (CrtRand(c) % 3 != 1) {
            Post(c, MessageWrathOfRaNoTrade);
            p->raNoTradeMonths = 12;
            return;
        }
        Post(c, MessageWrathOfRaReputation);
        CityRatingsChangeKingdom(&p->kingdomRating, -15);
        return;
    case Ptah:
        if (!Coin(c)) {
            Post(c, MessageWrathOfPtahFrogs);
            FrogPlague(c, 6);
            return;
        }
        Post(c, PtahMajorCurse(c) != 0 ? MessageWrathOfPtahIndustriesDestroyed : MessageWrathOfPtahNoIndustries);
        return;
    case Seth:
        if (!Coin(c)) {
            Post(c, MessageWrathOfSethHailstorm);
            Hailstorm(c);
            return;
        }
        Post(c, MessageWrathOfSethShips);
        WalkerSinkAllShips(c->walkers, Records(c));
        return;
    default:
        Post(c, MessageWrathOfBast);
        DestroyBestHouses(c);
        return;
    }
}

static void ReligionManagerMinorWrath(GodEffectContext *c, int32_t god)
{
    CityRecord *p = City(c);

    if ((uint32_t)god > Bast) return; /* the native jump tables: ja past the dispatcher */
    switch (god) {
    case Osiris:
        if (!Coin(c)) {
            Post(c, MessageWrathOfOsirisPoorerFlood);
            Int32AddClamped0_100(c->floodQuality, (-1 - CrtRand(c) % 4) * 5);
            return;
        }
        Post(c, MessageOsirisIsUpset);
        p->osirisFloodDestroysFarms = 1;
        return;
    case Ra:
        if (!Coin(c)) {
            Post(c, MessageRaIsUpsetReputation);
            CityRatingsChangeKingdom(&p->kingdomRating, -5);
            return;
        }
        Post(c, MessageRaIsUpsetTrade);
        p->raTradeMinorPenaltyMonths = 12;
        return;
    case Ptah:
        /* Ptah needs a storage yard to curse. */
        if (c->buildingCountTotal[StorageYardUp] + c->buildingCountTotal[StorageYard] != 0) {
            Post(c, MessagePtahIsUpset);
            PtahMinorCurse(c, 1);
            return;
        }
        Post(c, MessageWrathOfPtahNoIndustries);
        return;
    case Seth:
        Post(c, SethDestroyStrongestFort(c) == 0 ? MessageWrathOfSethNoMilitary : MessageSethIsUpset);
        return;
    default:
        Post(c, MessageBastIsUpset);
        (void)CityStartPlague(c, 1);
        return;
    }
}

/* 0x004C47A0: apply a god's blessing or curse. `forced` -1 evaluates the
   god's state; 1..4 force major blessing, minor blessing, major curse,
   minor curse. `forced` is the native third stack argument (ESP+0x3C at
   0x004C47C9); the second is unused. */
void ReligionManagerCheckBlessingWrathTrigger(GodEffectContext *c, int32_t god, int32_t forced)
{
    CityRecord *p;
    int8_t blessing;
    int32_t months;

    if (god >= Gods || c->godsEnabled[god] == 0) {
        return;
    }
    p = City(c);
    blessing = p->godHappyAnkhs[god];
    months = p->godMonthsSinceFestival[god];
    if ((blessing == 50 && months < 15 && forced == -1) || forced == 1) {
        p->godHappyAnkhs[god] = 0;
        *c->event54Popup = 1;
        ReligionManagerUpdateDeityMood(p, god, -30);
        if (PyramidProgressBand(c) != 0 && Coin(c)) {
            ReligionManagerPostMonumentHurry(c, god, 0x252);
            MonumentHurryWork(c, PyramidProgressBand(c) != 2 ? 1 : 2);
            return;
        }
        ReligionManagerMajorBlessing(c, god);
        return;
    }
    if ((blessing >= 20 && months <= 14 && forced == -1) || forced == 2) {
        p->godHappyAnkhs[god] = 0;
        *c->event54Popup = 1;
        ReligionManagerUpdateDeityMood(p, god, -12);
        if (PyramidProgressBand(c) == 2 && Coin(c)) {
            ReligionManagerPostMonumentHurry(c, god, 0x253);
            MonumentHurryWork(c, 1);
            return;
        }
        ReligionManagerMinorBlessing(c, god);
        return;
    }
    if ((p->godWrathBolts[god] == 50 && months > 3 && forced == -1) || forced == 3) {
        p->godWrathBolts[god] = 0;
        ReligionManagerUpdateDeityMood(p, god, 30);
        *c->event54Popup = 1;
        ReligionManagerMajorWrath(c, god);
        return;
    }
    if ((p->godWrathBolts[god] > 19 && months > 3 && forced == -1) || forced == 4) {
        p->godWrathBolts[god] = 0;
        *c->event54Popup = 1;
        ReligionManagerUpdateDeityMood(p, god, 12);
        ReligionManagerMinorWrath(c, god);
    }
}
