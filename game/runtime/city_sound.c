#include "pharaoh/runtime/city_sound.h"
#include "pharaoh/building/building_type_ids.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/building/building_state_ids.h"

void pharaoh_sound_city_initialize(const PharaohCitySoundInitializeContext *c)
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
    *c->last_update_tick = c->get_tick(c->clock_user_data);
    memset(c->records, 0, 0x2300);
    const uint32_t tick = *c->last_update_tick;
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

_Static_assert(sizeof(PharaohCitySoundViewRecord) == 0x80 &&
    offsetof(PharaohCitySoundViewRecord, direction_buildings) == 0x0c,
    "native city sound-view record layout");

/* Complete C translation of Pharaoh.exe 0x0041D410. */
void pharaoh_sound_city_mark_building_view(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, int32_t direction,
    const int32_t *building_type_sound_ids, int32_t sound_suppressed,
    PharaohCitySoundViewRecord *sound_views)
{
    const PharaohBuildingTypeRecord *building = &buildings[building_id];
    int32_t sound_id;
    if (building->state != BuildingStateInUse) return;
    sound_id = building_type_sound_ids[building->building_type];
    if (sound_id < 1) return;
    if (building->building_type == BuildingBandstand || building->building_type == BuildingBooth ||
        building->building_type == BuildingSenetHouse || building->building_type == BuildingPavilion ||
        building->building_type == BuildingZoo) {
        if (sound_suppressed > 0 || building->num_workers < 1) return;
    }
    sound_views[sound_id].active = 1;
    ++sound_views[sound_id].total_buildings;
    ++sound_views[sound_id].direction_buildings[direction];
}

static int32_t tick_delta(int32_t current_tick, int32_t previous_tick)
{
    return (int32_t)((uint32_t)current_tick - (uint32_t)previous_tick);
}

/* Complete C translation of Pharaoh.exe 0x0041D560. The native sound leaf
 * 0x0047D350 always returns zero and has no side effects, so only the proven
 * scheduler state changes remain observable. */
void pharaoh_sound_city_play(int32_t records[70][32], int32_t current_tick,
    int32_t *last_play_tick, int32_t *last_sound_id)
{
    int32_t selected = 0;
    int32_t longest_elapsed = 0;

    for (int32_t i = 1; i < 70; ++i) {
        records[i][22] = 0;
        if (records[i][0] < 1) {
            records[i][1] = 0;
            for (int32_t field = 3; field <= 7; ++field)
                records[i][field] = 0;
        } else {
            records[i][0] = 0;
            if (records[i][2] <= records[i][1] &&
                records[i][21] <= tick_delta(current_tick, records[i][20]))
                records[i][22] = 1;
        }
    }
    if (tick_delta(current_tick, *last_play_tick) <= 1999) return;
    for (int32_t i = 1; i < 70; ++i) {
        const int32_t elapsed = tick_delta(current_tick, records[i][20]);
        if (records[i][22] > 0 && elapsed > longest_elapsed) {
            selected = i;
            longest_elapsed = elapsed;
        }
    }
    if (selected == 0) return;
    for (int32_t attempt = 0; attempt < 8; ++attempt) {
        if (++records[selected][8] >= records[selected][9])
            records[selected][8] = 0;
        *last_sound_id = records[selected][10 + records[selected][8]];
    }
    *last_play_tick = current_tick;
    records[selected][20] = current_tick;
    records[selected][1] = 0;
    for (int32_t field = 3; field <= 7; ++field)
        records[selected][field] = 0;
    ++records[selected][19];
}

/* Complete full-EAX leaf translation of Pharaoh.exe 0x0053B830. */
int32_t pharaoh_sound_city_building_ambient_category(int32_t building_type)
{
    switch (building_type) {
        case BuildingMudWall: case BuildingHouseCrudeHut: case BuildingHouseSturdyHut: case BuildingHouseMeagerShanty: case BuildingHouseCommonShanty:
        case BuildingHouseRoughCottage: case BuildingHouseOrdinaryCottage: case BuildingHouseModestHomestead: case BuildingHouseSpaciousHomestead: case BuildingHouseModestApartment:
        case BuildingHouseSpaciousApartment: case BuildingHouseCommonResidence: case BuildingHouseSpaciousResidence: case BuildingHouseElegantResidence: case BuildingHouseFancyResidence:
        case BuildingHouseCommonManor: case BuildingHouseSpaciousManor: case BuildingHouseElegantManor: case BuildingHouseStatelyManor: case BuildingHouseModestEstate:
        case BuildingHousePalatialEstate: case BuildingBandstand: case BuildingBooth: case BuildingSenetHouse: case BuildingPavilion:
        case BuildingConservatory: case BuildingDanceSchool: case BuildingJugglerSchool: case BuildingBullfightSchool: case BuildingPlaza:
        case BuildingGardens: case BuildingFortCharioteers: case BuildingSmallStatue: case BuildingMediumStatue: case BuildingLargeStatue:
        case BuildingFortArchers: case BuildingFortInfantry: case BuildingMortuary: case BuildingDentist: case BuildingScribalSchool:
        case BuildingLibrary: case BuildingPoliceStation: case BuildingMudGatehouse: case BuildingMudTower: case BuildingBazaar:
        case BuildingPersonalMansion: case BuildingFamilyMansion: case BuildingDynastyMansion: case BuildingArchitectPost: case BuildingWaterLift:
        case BuildingWell: case BuildingMilitaryAcademy: case BuildingRecruiter: case BuildingIrrigation: case BuildingShrineOsiris:
        case BuildingShrineRa: case BuildingShrinePtah: case BuildingShrineSeth: case BuildingShrineBast: case BuildingShrineGod5:
        case BuildingTempleGod5: case BuildingTempleGod6: case BuildingTempleGod7: case BuildingTempleGod8: case BuildingTempleGod9:
        case BuildingTempleComplexGod5: case BuildingTempleComplexGod6: case BuildingTempleComplexGod7: case BuildingTempleComplexGod8: case BuildingTempleComplexGod9:
        case BuildingFirehouse: case BuildingBrickWall: case BuildingWall: case BuildingBrickGatehouse: case BuildingGatehouse:
        case BuildingBrickTower: case BuildingTower: case BuildingCourthouse: case BuildingPhysician: case BuildingZoo:
            return 1;
        case BuildingGranary: case BuildingStorageYard: case BuildingStorageRoom: case BuildingShipwright: case BuildingDock:
        case BuildingFishingWharf: case BuildingStoneQuarry: case BuildingLimestoneQuarry: case BuildingWoodCutter: case BuildingClayPit:
        case BuildingBrewery: case BuildingWeaver: case BuildingWeaponsmith: case BuildingJeweler: case BuildingPotter:
        case BuildingHuntingLodge: case BuildingFerryLanding: case BuildingGoldMine: case BuildingGemstoneMine: case BuildingCarpentersGuild:
        case BuildingBricklayersGuild: case BuildingStonemasonsGuild: case BuildingTransportWharf: case BuildingWarshipWharf: case BuildingBrickworks:
        case BuildingChariotMaker: case BuildingCopperMine: case BuildingSandstoneQuarry: case BuildingArtisansGuild:
            return 2;
        case BuildingTaxCollector: case BuildingTaxCollectorUp: case BuildingFlaxFarm: case BuildingGrainFarm:
        case BuildingLettuceFarm: case BuildingPomegranatesFarm: case BuildingHennaFarm:
            return 3;
        case BuildingPyramid: case BuildingSphinx:
            return 4;
        default:
            return 0;
    }
}
