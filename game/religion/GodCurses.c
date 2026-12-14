/* God curses and plagues under the god effect dispatcher 0x004C47A0. */
#include "religion/GodEffects.h"
#include "walker/WalkerMotionIds.h"
#include "commerce/ResourceIds.h"

#include "commerce/StorageQueries.h"
#include "core/CrtQsort.h"
#include "core/StaticObjects.h"
#include "scenario/SceneRouting.h"
#include "simulation/Disease.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
#include "walker/WalkerActionIds.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"
#include "military/FormationRecord.h"

enum {
    Records = 4000,
    SoundCollapse = 0x11,
    HouseList = 20
};

static const BuildingRecord *LocalRecords(const GodEffectContext *c)
{
    return c->buildings;
}

static int IsYard(const BuildingRecord *b)
{
    return b->buildingType == StorageYard || b->buildingType == StorageYardUp;
}

/* Destroy, play the collapse sound and refresh routing around the building. */
static void DestroyWithRouting(GodEffectContext *c, int32_t id)
{
    LifecycleContext *l = c->lifecycle;
    const BuildingRecord *b;
    int32_t size;

    *l->messageFlag = 0;
    BuildingDestroyByFire(l, id, 0);
    BuildingDestroyLinkedParts(l, id, 1);
    SoundEffectRequest(l->sound, l->soundOperations, SoundCollapse);
    b = &c->buildings[id];
    size = b->size;
    MapRoutingUpdateCitizenRect(l->routing, b->x - size, b->y - size,
        b->x + size, size + b->y, 1);
    size = b->size;
    MapRoutingUpdateLandNoncitizenRect(l->routing,b->x - size,b->y - size,b->x + size,size + b->y);
}

/* 0x0042FCF0: start a plague in the chosen (or a random occupied) house. */
uint8_t CityStartPlague(GodEffectContext *c, uint8_t force)
{
    int32_t house = CityHealthFindPlagueHouse(LocalRecords(c), *c->highestBuildingId);

    if (force != 0 && house == 0) {
        int32_t seen = 0;
        for (int32_t id = 1; id <= *c->highestBuildingId; ++id) {
            const BuildingRecord *b = &c->buildings[id];
            if (b->state == BuildingStateUnused || b->housePopulation == 0 || b->houseSize == 0) {
                continue;
            }
            ++seen;
            RandomGeneratorAdvance(c->random);
            if ((int32_t)((int64_t)c->random->values->random1_15Bit % (int64_t)seen) == 0) {
                house = id;
            }
        }
    }
    if ((uint8_t)HousePlagueSpawn(c, house) == 0) {
        return 0;
    }
    *c->plagueHouse = house;
    *c->plagueActive = 1;
    return 1;
}

static int32_t SlotCapacity(const GodEffectContext *c, int32_t buildingId, int32_t resource)
{
    const BuildingStorageRecord *storage = (const BuildingStorageRecord *)(const void *)
        (c->storageSlots - offsetof(BuildingStorageRecord, inUse)) +
        c->buildings[buildingId].storageId;
    return storage->acceptAmount[resource];
}

/* 0x004C3950: refill the least-stocked luxury of the poorest stocked yard. */
int32_t SethStorageCurse(GodEffectContext *c)
{
    static const int32_t luxuries[6] = { Gems, Clay, Pottery, Flax, Linen, LuxuryGoods };
    int32_t bestTotal = 10000, bestYard = 0;

    for (int32_t id = 1; id < Records; ++id) {
        const BuildingRecord *b = &c->buildings[id];
        int32_t total = 0;
        if (b->state != BuildingStateInUse || !IsYard(b)) {
            continue;
        }
        for (int32_t i = 0; i < 6; ++i) {
            total += StorageyardResourceAmount(LocalRecords(c), id, luxuries[i]);
        }
        if (total != 0 && total < bestTotal) {
            bestYard = id;
            bestTotal = total;
        }
    }
    if (bestYard != 0 && bestTotal != 0) {
        int32_t lowest = 10000, resource = ResourceNone;
        for (int32_t i = 0; i < 6; ++i) {
            const int32_t amount = StorageyardResourceAmount(LocalRecords(c), bestYard, luxuries[i]);
            if (amount != 0 && amount < lowest) {
                lowest = amount;
                resource = luxuries[i];
            }
        }
        if (resource != ResourceNone) {
            const int32_t missing = SlotCapacity(c, bestYard, resource) - lowest;
            CityUndoStorageDeliver(c->storageDeliver, *c->currentPlayer, bestYard,
                resource, missing < 0 ? 0 : missing);
        }
    }
    return bestYard;
}

/* 0x004C41B0: kill the strongest fortified formation and burn its record id.
   Native reuses the formation's WORD +6 as both formation index and building id. */
uint32_t SethDestroyStrongestFort(GodEffectContext *c)
{
    int16_t strongest = 0;
    int32_t target = 0;

    for (int32_t f = 1; f < 50; ++f) {
        const FormationRecord *formation = &c->formations[f];
        if (formation->state == 1 && formation->isLegion != 0 && strongest <= formation->strength) {
            target = formation->buildingId;
            strongest = formation->strength;
        }
    }
    if (target == 0) {
        return 0;
    }
    *c->lifecycle->messageFlag = 0;
    for (int32_t i = 0; i < 16; ++i) {
        const int16_t walker = c->formations[target].memberIds[i];
        if (walker == 0) {
            break;
        }
        c->walkers[walker].state = WalkerStateDead;
    }
    DestroyWithRouting(c, target);
    return 1;
}

static const BuildingRecord *sortBuildings;

static int CompareHouseLevel(const void *left, const void *right)
{
    const int16_t a = sortBuildings[*(const int32_t *)left].subtype;
    const int16_t b = sortBuildings[*(const int32_t *)right].subtype;
    return a < b ? -1 : (a > b);
}

static int IsHouse(const BuildingRecord *b)
{
    return b->buildingType > 9 && b->buildingType < Bandstand;
}

/* 0x004C45E0: destroy twenty houses chosen by house level (native list logic). */
void DestroyBestHouses(GodEffectContext *c)
{
    int32_t list[HouseList];
    int32_t count = 0;
    int32_t insertAt = HouseList - 1;

    for (int32_t id = 1; id < Records && count < HouseList; ++id) {
        if (IsHouse(&c->buildings[id]) && c->buildings[id].state == BuildingStateInUse) {
            list[count++] = id;
        }
    }
    if (count >= HouseList) {
        sortBuildings = c->buildings;
        CrtQsort(list, HouseList, sizeof(list[0]), CompareHouseLevel);
        /* Native resumes at record 21 regardless of where the first twenty were found. */
        for (int32_t id = HouseList + 1; id < Records; ++id) {
            const BuildingRecord *b = &c->buildings[id];
            if (!IsHouse(b) || b->state != BuildingStateInUse ||
                c->buildings[list[HouseList - 1]].subtype >= b->subtype) {
                continue;
            }
            for (int32_t i = 0; i < HouseList; ++i) {
                if (c->buildings[list[i]].subtype < b->subtype) {
                    insertAt = i;
                    break;
                }
            }
            for (int32_t i = HouseList - 1; i > insertAt; --i) {
                list[i] = list[i - 1];
            }
            list[insertAt] = id;
        }
    }
    for (int32_t i = 0; i < count; ++i) {
        DestroyWithRouting(c, list[i]);
    }
}

static void PlayAmbient(GodEffectContext *c, const char *file)
{
    if (DigitalSoundStreamIsPlaying(c->soundDevice, 0, c->soundStreamOperations)) {
        DigitalSoundStreamClose(c->soundDevice, 0, c->soundStreamOperations);
    }
    *c->ambientOverride = 1;
    if (DigitalSoundStreamIsPlaying(c->soundDevice, 2, c->soundStreamOperations)) {
        DigitalSoundStreamClose(c->soundDevice, 2, c->soundStreamOperations);
    }
    (void)DigitalSoundStreamPlay(c->soundDevice, file, 2, 1, c->soundStreamOperations);
    BuildingAdjustHouseSentiment(c->buildings, -15);
}

/* 0x004E6ED0: hail kills walkers by kind-dependent chance. */
void Hailstorm(GodEffectContext *c)
{
    for (int32_t id = 1; id < 2000; ++id) {
        WalkerRecord *w = &c->walkers[id];
        uint32_t roll;
        int32_t chance;
        const uint8_t type = w->type;
        if (w->state == WalkerStateUnused) {
            continue;
        }
        RandomGeneratorAdvance(c->random);
        roll = c->random->values->random1_15Bit % 100u;
        if (w->actionState == AnimalActionIdle) {
            chance = 0x19;
        } else if (type == Archer || type == Infantry || type == Charioteer ||
                   (type > EnemyArcher - 1 && type < KingdomSoldier + 1) || type == BedouinInfantry) {
            chance = 0x32;
        } else if (WalkerTypeIsDangerousAnimal(type) != 0) {
            chance = 0x32;
        } else {
            chance = WalkerTypeIsBoat(type) != 0 ? 0x32 : 0x4b;
        }
        if ((int32_t)roll <= chance) {
            w->actionState = WalkerActionDying;
        }
    }
    PlayAmbient(c, "audio\\ambient\\hailstorm.mp3");
    *c->hailTicks = 0x198;
}

/* 0x004E70B0: frogs at 65 % of the population, best house level first. */
void FrogPlague(GodEffectContext *c, int32_t strength)
{
    MigrationContext *m = c->migration;
    int32_t level = 0, total = 0, affected = 0;

    *c->frogPlagueScratch = strength * 0x330;
    HousePopulationRebuildList(LocalRecords(c), *c->highestBuildingId, m->houseIds,
        m->houseCount);
    *m->houseIndex = 0;
    if (*m->houseCount > 0) {
        *m->houseIndex = *m->houseCount;
        for (int32_t i = 0; i < *m->houseCount; ++i) {
            const BuildingRecord *b = &c->buildings[m->houseIds[i]];
            if (level < b->buildingType) {
                level = b->buildingType;
            }
            total += b->housePopulation;
        }
    }
    if (level > 9) {
        const int32_t target = (total * 0x41) / 100;
        do {
            if (target <= affected) {
                break;
            }
            *m->houseIndex = 0;
            for (int32_t i = 0; i < *m->houseCount; i = *m->houseIndex) {
                const int32_t id = m->houseIds[i];
                *m->houseIndex = i + 1;
                if (c->buildings[id].buildingType == level) {
                    affected += c->buildings[id].housePopulation;
                    if (affected <= target) {
                        FrogTrySpawn(c, id);
                    }
                }
            }
            --level;
        } while (level > 9);
    }
    PlayAmbient(c, "audio\\ambient\\frogs.mp3");
}

/* 0x004C3ED0: destroy every building of one random present industry. */
uint32_t PtahMajorCurse(GodEffectContext *c)
{
    int32_t types[6] = { GoldMine, GemstoneMine, ClayPit, Shipwright, Weaver, Jeweler };
    static const int32_t industries[6] = { Gold, Gems, Clay, -1, Linen, LuxuryGoods };
    int32_t count = 0, seen = 0, roll;

    for (int32_t i = 0; i < 6; ++i) {
        if (c->buildingCountTotal[types[i]] >= 1) {
            ++count;
        } else if (industries[i] < 1 || c->industryActiveCount[industries[i]] < 1) {
            types[i] = 0;
        } else {
            ++count;
        }
    }
    if (count == 0) {
        return 0;
    }
    roll = (int32_t)CrtRandomNext(c->crtRandom);
    for (int32_t i = 0; i < 6; ++i) {
        if (types[i] == 0) {
            continue;
        }
        if (seen == roll % count) {
            const int32_t type = types[i];
            LifecycleContext *l = c->lifecycle;
            if (type == -1) {
                return 0;
            }
            for (int32_t id = 1; id < Records; ++id) {
                if (c->buildings[id].state == BuildingStateInUse && c->buildings[id].buildingType == type) {
                    BuildingDestroyByFire(l, id, 0);
                    BuildingDestroyLinkedParts(l, id, 1);
                }
            }
            *l->messageFlag = 0;
            SoundEffectRequest(l->sound, l->soundOperations, SoundCollapse);
            MapRoutingInitializeCitizen(l->routing);
            MapRoutingInitializeNoncitizen(l->routing);
            return 1;
        }
        ++seen;
    }
    return 0;
}

/* 0x004C4020: the fullest storage yard collapses or loses sixteen loads. */
void PtahMinorCurse(GodEffectContext *c, int32_t destroy)
{
    int32_t most = 0, yard = 0;

    for (int32_t id = 1; id < Records; ++id) {
        const BuildingRecord *b = &c->buildings[id];
        int32_t total = 0;
        if (b->state != BuildingStateInUse || !IsYard(b)) {
            continue;
        }
        for (int32_t resource = Grain; resource < 0x24; ++resource) {
            total += StorageyardResourceAmount(LocalRecords(c), id, resource);
        }
        if (most <= total) {
            yard = id;
            most = total;
        }
    }
    if (yard == 0) {
        return;
    }
    if (destroy == 1) {
        DestroyWithRouting(c, yard);
        return;
    }
    if (IsYard(&c->buildings[yard])) {
        StorageRemoveLoads(c, yard, 0x10);
    }
}

/* 0x0045B700: remove loads from the yard's eight rooms and refresh pile images. */
void StorageRemoveLoads(GodEffectContext *c, int32_t buildingId, int32_t loads)
{
    CityRecord *city;
    int32_t room = buildingId;

    if (!IsYard(&c->buildings[buildingId])) {
        return;
    }
    city = &c->cities[*c->currentPlayer];
    for (int32_t i = 0; i < 8; ++i) {
        BuildingRecord *r;
        int32_t resource;
        uint32_t image;
        if (loads < 1) {
            return;
        }
        room = c->buildings[room].nextPartBuildingId;
        if (room <= 0 || c->buildings[room].loadsStored <= 0) {
            continue;
        }
        r = &c->buildings[room];
        resource = r->subtype;
        if (loads < r->loadsStored) {
            r->loadsStored = (int16_t)(r->loadsStored - loads);
            city->storageSpace[resource] += loads;
            city->resourcesStored[resource] -= loads;
            loads = 0;
        } else {
            loads -= r->loadsStored;
            city->storageSpace[resource] += r->loadsStored;
            city->resourcesStored[resource] -= r->loadsStored;
            r->loadsStored = 0;
            r->subtype = 0;
        }
        image = *c->emptyPileImage;
        if (r->loadsStored > 0) {
            image = resource < 0x1f ? *c->pileImageFirst - 4 + (uint32_t)resource * 4
                                    : *c->extendedPileImageFirst - 0x7c + (uint32_t)resource * 4;
            image += NativeReturnZero();
            image += (uint32_t)StorageImageLevel(r->loadsStored);
            city = &c->cities[*c->currentPlayer];
        }
        c->tileImages[r->gridOffset] = image;
    }
}
