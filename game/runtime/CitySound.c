#include "runtime/CitySound.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"

void SoundCityInitialize(const CitySoundInitializeContext *c)
{
    static const struct { uint8_t record; int32_t sound; } presets[63] = {
        {1,30},
        {2,34},
        {3,38},
        {4,42},
        {5,46},
        {6,50},
        {7,51},
        {8,52},
        {9,53},
        {10,54},
        {11,55},
        {12,56},
        {13,57},
        {14,58},
        {15,62},
        {16,63},
        {17,64},
        {18,65},
        {19,66},
        {20,67},
        {21,68},
        {22,69},
        {23,70},
        {24,74},
        {25,78},
        {26,79},
        {27,80},
        {28,81},
        {29,82},
        {30,83},
        {31,87},
        {32,89},
        {34,93},
        {35,95},
        {36,97},
        {37,98},
        {38,99},
        {39,100},
        {40,101},
        {41,102},
        {42,106},
        {43,110},
        {44,111},
        {45,112},
        {46,113},
        {47,114},
        {48,115},
        {49,116},
        {50,117},
        {51,118},
        {52,119},
        {53,120},
        {54,121},
        {55,122},
        {56,123},
        {57,124},
        {58,125},
        {59,126},
        {60,127},
        {61,128},
        {62,132},
        {63,133},
        {33,91}
    };
    *c->lastUpdateTick = c->getTick(c->clockUserData);
    memset(c->records, 0, 0x2300);
    const uint32_t tick = *c->lastUpdateTick;
    for (uint32_t i = 1; i < 70; ++i)
        c->records[i][20] = (int32_t)tick;
    for (uint32_t i = 0; i < 63; ++i) {
        int32_t *const record = c->records[presets[i].record];
        record[2] = 200;
        record[9] = 1;
        record[10] = presets[i].sound;
        record[18] = 1;
        record[21] = 30000;
    }
}

_Static_assert(sizeof(CitySoundViewRecord) == 0x80 &&
    offsetof(CitySoundViewRecord, directionBuildings) == 0x0c,
    "native city sound-view record layout");

/* Complete C translation of Pharaoh.exe 0x0041D410. */
void SoundCityMarkBuildingView(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, int32_t direction,
    const int32_t *buildingTypeSoundIds, int32_t soundSuppressed,
    CitySoundViewRecord *soundViews)
{
    const BuildingTypeRecord *building = &buildings[buildingId];
    int32_t soundId;
    if (building->state != BuildingStateInUse) return;
    soundId = buildingTypeSoundIds[building->buildingType];
    if (soundId < 1) return;
    if (building->buildingType == Bandstand || building->buildingType == Booth ||
        building->buildingType == SenetHouse || building->buildingType == Pavilion ||
        building->buildingType == Zoo) {
        if (soundSuppressed > 0 || building->numWorkers < 1) return;
    }
    soundViews[soundId].active = 1;
    ++soundViews[soundId].totalBuildings;
    ++soundViews[soundId].directionBuildings[direction];
}

static int32_t TickDelta(int32_t currentTick, int32_t previousTick)
{
    return (int32_t)((uint32_t)currentTick - (uint32_t)previousTick);
}

/* Complete C translation of Pharaoh.exe 0x0041D560. The native sound leaf
 * 0x0047D350 always returns zero and has no side effects, so only the proven
 * scheduler state changes remain observable. */
void SoundCityPlay(int32_t records[70][32], int32_t currentTick,
    int32_t *lastPlayTick, int32_t *lastSoundId)
{
    int32_t selected = 0;
    int32_t longestElapsed = 0;

    for (int32_t i = 1; i < 70; ++i) {
        records[i][22] = 0;
        if (records[i][0] < 1) {
            records[i][1] = 0;
            for (int32_t field = 3; field <= 7; ++field)
                records[i][field] = 0;
        } else {
            records[i][0] = 0;
            if (records[i][2] <= records[i][1] &&
                records[i][21] <= TickDelta(currentTick, records[i][20]))
                records[i][22] = 1;
        }
    }
    if (TickDelta(currentTick, *lastPlayTick) <= 1999) return;
    for (int32_t i = 1; i < 70; ++i) {
        const int32_t elapsed = TickDelta(currentTick, records[i][20]);
        if (records[i][22] > 0 && elapsed > longestElapsed) {
            selected = i;
            longestElapsed = elapsed;
        }
    }
    if (selected == 0) return;
    for (int32_t attempt = 0; attempt < 8; ++attempt) {
        if (++records[selected][8] >= records[selected][9])
            records[selected][8] = 0;
        *lastSoundId = records[selected][10 + records[selected][8]];
    }
    *lastPlayTick = currentTick;
    records[selected][20] = currentTick;
    records[selected][1] = 0;
    for (int32_t field = 3; field <= 7; ++field)
        records[selected][field] = 0;
    ++records[selected][19];
}

/* Complete full-EAX leaf translation of Pharaoh.exe 0x0053B830. */
int32_t SoundCityBuildingAmbientCategory(int32_t buildingType)
{
    switch (buildingType) {
        case MudWall: case HouseCrudeHut: case HouseSturdyHut: case HouseMeagerShanty: case HouseCommonShanty:
        case HouseRoughCottage: case HouseOrdinaryCottage: case HouseModestHomestead: case HouseSpaciousHomestead: case HouseModestApartment:
        case HouseSpaciousApartment: case HouseCommonResidence: case HouseSpaciousResidence: case HouseElegantResidence: case HouseFancyResidence:
        case HouseCommonManor: case HouseSpaciousManor: case HouseElegantManor: case HouseStatelyManor: case HouseModestEstate:
        case HousePalatialEstate: case Bandstand: case Booth: case SenetHouse: case Pavilion:
        case Conservatory: case DanceSchool: case JugglerSchool: case BullfightSchool: case Plaza:
        case Gardens: case FortCharioteers: case SmallStatue: case MediumStatue: case LargeStatue:
        case FortArchers: case FortInfantry: case Mortuary: case Dentist: case ScribalSchool:
        case Library: case PoliceStation: case MudGatehouse: case MudTower: case Bazaar:
        case PersonalMansion: case FamilyMansion: case DynastyMansion: case ArchitectPost: case WaterLift:
        case Well: case MilitaryAcademy: case Recruiter: case Irrigation: case ShrineOsiris:
        case ShrineRa: case ShrinePtah: case ShrineSeth: case ShrineBast: case ShrineGod5:
        case TempleGod5: case TempleGod6: case TempleGod7: case TempleGod8: case TempleGod9:
        case TempleComplexGod5: case TempleComplexGod6: case TempleComplexGod7: case TempleComplexGod8: case TempleComplexGod9:
        case Firehouse: case BrickWall: case Wall: case BrickGatehouse: case Gatehouse:
        case BrickTower: case Tower: case Courthouse: case Physician: case Zoo:
            return 1;
        case Granary: case StorageYard: case StorageRoom: case Shipwright: case Dock:
        case FishingWharf: case StoneQuarry: case LimestoneQuarry: case WoodCutter: case ClayPit:
        case Brewery: case Weaver: case Weaponsmith: case Jeweler: case Potter:
        case HuntingLodge: case FerryLanding: case GoldMine: case GemstoneMine: case CarpentersGuild:
        case BricklayersGuild: case StonemasonsGuild: case TransportWharf: case WarshipWharf: case Brickworks:
        case ChariotMaker: case CopperMine: case SandstoneQuarry: case ArtisansGuild:
            return 2;
        case TaxCollector: case TaxCollectorUp: case FlaxFarm: case GrainFarm:
        case LettuceFarm: case PomegranatesFarm: case HennaFarm:
            return 3;
        case Pyramid: case Sphinx:
            return 4;
        default:
            return 0;
    }
}
