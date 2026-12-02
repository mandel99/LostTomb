/* Native global addresses of the saved scene chunks. */
#include "pharaoh/scenario/saved_scene_native.h"

#include <stddef.h>

#include "pharaoh/scenario/saved_game_schema.h"

const uint32_t pharaoh_saved_scene_native_addresses[PHARAOH_SAVED_SCENE_CHUNKS] = {
    0x00E38EA8u, 0x00E38EA9u, 0x00E38EAAu, 0x00E38EABu, 0x00E945C0u, 0x00E945C4u,
    0x00E92E50u, 0x00B7482Cu, 0x00B67D1Cu, 0x00B4E6FCu, 0x00AF598Cu, 0x00AE8E7Cu,
    0x00B350DCu, 0x00B285CCu, 0x00ADC36Cu, 0x00ACF85Cu, 0x00AC2D4Cu, 0x00AB623Cu,
    0x00A9CC1Cu, 0x009D1B1Cu, 0x009C500Cu, 0x00BCD5F8u, 0x00D04E58u, 0x00C8AD38u,
    0x00BCB9C8u, 0x00BCB9BCu, 0x00BCB9B8u, 0x00BCB9B4u, 0x00EA1870u, 0x00EA186Cu,
    0x00EA182Cu, 0x00EAAC28u, 0x007999D8u, 0x00E94E04u, 0x0078D7CCu, 0x0078D7C4u,
    0x0078D7C0u, 0x0078D7BCu, 0x0078D7C8u, 0x0078D78Cu, 0x0078D79Cu, 0x00D3B384u,
    0x00D3B380u, 0x00BCA2BCu, 0x00BCA2C0u, 0x00605A40u, 0x0078D7A0u, 0x00775910u,
    0x0077590Cu, 0x00784F14u, 0x0077DE00u, 0x0078D6DCu, 0x0078D64Cu, 0x005D2C48u,
    0x00D056E0u, 0x00D056DCu, 0x00D056D8u, 0x00D056D4u, 0x00D056D0u, 0x00D056CCu,
    0x00D056C8u, 0x00D056C4u, 0x00D056C0u, 0x00D056BCu, 0x00D056B8u, 0x00D056B4u,
    0x00D056B0u, 0x00D056ACu, 0x00D056A8u, 0x00D056A4u, 0x00D056A0u, 0x00D0569Cu,
    0x00D05698u, 0x00D05694u, 0x00D05690u, 0x007848D8u, 0x0078D7B8u, 0x00E95228u,
    0x00E951F0u, 0x00E951ECu, 0x00E951E8u, 0x00E951C4u, 0x00E95174u, 0x00E95124u,
    0x0078D804u, 0x0078D800u, 0x00D056FCu, 0x00E38EB0u, 0x00E38EB4u, 0x00E38EB8u,
    0x0077D160u, 0x00E38EBCu, 0x00702900u, 0x0078D790u, 0x0077AF00u, 0x0077AEFCu,
    0x0078DD90u, 0x0078D9A8u, 0x0078E178u, 0x0078D830u, 0x0078D828u, 0x00D0564Cu,
    0x00D05648u, 0x00D05644u, 0x00D05640u, 0x0078D7A8u, 0x0078D7A4u, 0x0078D7ACu,
    0x00D0563Cu, 0x00D05638u, 0x00D05634u, 0x00D05630u, 0x00D0562Cu, 0x007900B8u,
    0x0077646Cu, 0x0077592Cu, 0x00BCB9ACu, 0x0078D7B4u, 0x00EADFDCu, 0x00EADFD8u,
    0x00EADFD4u, 0x00EADFD0u, 0x00BCA318u, 0x00BCA31Cu, 0x00BCA320u, 0x00BCA324u,
    0x00775900u, 0x0078D5C4u, 0x0078D5C0u, 0x00E37078u, 0x00E94DDCu, 0x0078D7B0u,
    0x00BC96C4u, 0x00BC96C0u, 0x00E38EF4u, 0x00A5D4CCu, 0x00785D70u, 0x00EAAF68u,
    0x009784D8u, 0x00D056E4u, 0x009763B8u, 0x007843D8u, 0x0077F748u, 0x00776FB0u,
    0x00A43EACu, 0x00978D88u, 0x005C1140u, 0x00D38360u, 0x00978D9Cu, 0x005C1350u,
    0x00D0568Cu, 0x00D05688u, 0x00D05684u, 0x00D05680u, 0x00D0567Cu, 0x00D05678u,
    0x00D05674u, 0x00D05670u, 0x00D0566Cu, 0x00D05668u, 0x00D05664u, 0x00D05660u,
    0x00D0565Cu, 0x00D05658u, 0x00D05654u, 0x00D05650u, 0x007027B8u, 0x006FDC88u,
    0x00A9010Cu, 0x007027B4u, 0x00A509BCu, 0x005E45B0u, 0x005E46A0u, 0x0078D798u,
    0x00E39080u, 0x006FDCE0u, 0x005C1F80u, 0x005C1488u, 0x005C1E18u, 0x005C2208u,
    0x005C1710u,
};

/* Single address registry for runtime adapters. Native addresses stay here;
   simulation and scene code refer to semantic symbols from the header. */
static uint32_t native_symbol_address(PharaohSavedSceneNativeSymbol symbol)
{
    switch(symbol){
    case PHARAOH_SCENE_NATIVE_MENU_COUNTS:return 0x006fdc58u;
    case PHARAOH_SCENE_NATIVE_MENU_FLAGS:return 0x006fdc88u;
    case PHARAOH_SCENE_NATIVE_TUTORIAL_FLAGS:return 0x007027b8u;
    case PHARAOH_SCENE_NATIVE_DAY:return 0x0078d7c4u;
    case PHARAOH_SCENE_NATIVE_TOTAL_DAYS:return 0x0078d7c8u;
    case PHARAOH_SCENE_NATIVE_CURRENT_MONTH:return 0x0078d7c0u;
    case PHARAOH_SCENE_NATIVE_TICK_COUNTER:return 0x0078d7ccu;
    case PHARAOH_SCENE_NATIVE_TUTORIAL_SECOND:return 0x007027beu;
    case PHARAOH_SCENE_NATIVE_TUTORIAL_THIRD:return 0x007027b9u;
    case PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_SECOND:return 0x0078d7a8u;
    case PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_THIRD:return 0x0078d7a0u;
    case PHARAOH_SCENE_NATIVE_SWEEP_COUNTDOWN:return 0x0078d7b0u;
    case PHARAOH_SCENE_NATIVE_SWEEP_TOTAL:return 0x0078d7acu;
    case PHARAOH_SCENE_NATIVE_PYRAMID_COUNTDOWN:return 0x0078d7a4u;
    case PHARAOH_SCENE_NATIVE_OBELISK_STATE:return 0x00775678u;
    case PHARAOH_SCENE_NATIVE_PAVED_REFRESH:return 0x0077567cu;
    case PHARAOH_SCENE_NATIVE_TRADER_NEXT:return 0x0077aefcu;
    case PHARAOH_SCENE_NATIVE_TRADERS:return 0x0077af00u;
    case PHARAOH_SCENE_NATIVE_ROUTE_STATE:return 0x0077de00u;
    case PHARAOH_SCENE_NATIVE_SCENARIO_START_YEAR:return 0x007848d8u;
    case PHARAOH_SCENE_NATIVE_FOOD_EDITOR:return 0x00784bbcu;
    case PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY:return 0x00784cb0u;
    case PHARAOH_SCENE_NATIVE_INTEREST_RATE:return 0x00784ddcu;
    case PHARAOH_SCENE_NATIVE_RESOURCE_FLAGS:return 0x00784e7cu;
    case PHARAOH_SCENE_NATIVE_ROUTING_DIRTY:return 0x0078d588u;
    case PHARAOH_SCENE_NATIVE_REPAIR_ATTEMPTS:return 0x0078d5c0u;
    case PHARAOH_SCENE_NATIVE_REPAIR_FAILURES:return 0x0078d5c4u;
    case PHARAOH_SCENE_NATIVE_YEAR_EXPORTS:return 0x0078d668u;
    case PHARAOH_SCENE_NATIVE_YEAR_IMPORTS:return 0x0078d66cu;
    case PHARAOH_SCENE_NATIVE_HIGHEST_BUILDING:return 0x0078d790u;
    case PHARAOH_SCENE_NATIVE_LOCUST_COUNTDOWN:return 0x0078d79cu;
    case PHARAOH_SCENE_NATIVE_NEXT_BUILDING_SERIAL:return 0x0078d7b4u;
    case PHARAOH_SCENE_NATIVE_CURRENT_YEAR:return 0x0078d7bcu;
    case PHARAOH_SCENE_NATIVE_HOUSE_TICK_SCRATCH:return 0x0078d7e4u;
    case PHARAOH_SCENE_NATIVE_WELL_COUNT:return 0x0078d7f0u;
    case PHARAOH_SCENE_NATIVE_WELL_INDEX:return 0x0078d7f4u;
    case PHARAOH_SCENE_NATIVE_BURNING_COUNT:return 0x0078d7fcu;
    case PHARAOH_SCENE_NATIVE_BURNING_SCRATCH:return 0x0078d800u;
    case PHARAOH_SCENE_NATIVE_BURNING_TOTAL:return 0x0078d804u;
    case PHARAOH_SCENE_NATIVE_FIRE_DIRECTION:return 0x0078d808u;
    case PHARAOH_SCENE_NATIVE_HOUSE_CURSOR:return 0x0078d838u;
    case PHARAOH_SCENE_NATIVE_WELL_LIST:return 0x0078d9a8u;
    case PHARAOH_SCENE_NATIVE_BURNING_LIST:return 0x0078dd90u;
    case PHARAOH_SCENE_NATIVE_STORAGE_SLOTS:return 0x007900c0u;
    case PHARAOH_SCENE_NATIVE_DOCK_QUEUES:return 0x009783a4u;
    case PHARAOH_SCENE_NATIVE_REPAIR_QUEUE:return 0x009783c0u;
    case PHARAOH_SCENE_NATIVE_GROUP_CHILDREN:return 0x009784d8u;
    case PHARAOH_SCENE_NATIVE_IMAGE_REFRESH:return 0x00978d70u;
    case PHARAOH_SCENE_NATIVE_CRIMINAL_TICK:return 0x00978d80u;
    case PHARAOH_SCENE_NATIVE_DESIRABILITY_GRID:return 0x00ac2d4cu;
    case PHARAOH_SCENE_NATIVE_RANDOM_GRID:return 0x00acf85cu;
    case PHARAOH_SCENE_NATIVE_BUILDING_FOOTPRINTS:return 0x00b285ccu;
    case PHARAOH_SCENE_NATIVE_UNDO_CURSOR:return 0x00bc9684u;
    case PHARAOH_SCENE_NATIVE_UNDO_TICKS:return 0x00bc9688u;
    case PHARAOH_SCENE_NATIVE_BUILDING_TOOL:return 0x00bc9690u;
    case PHARAOH_SCENE_NATIVE_PLACEMENT_CURSOR:return 0x00bc9728u;
    case PHARAOH_SCENE_NATIVE_TILES_OUT_OF_RANGE:return 0x00bc9734u;
    case PHARAOH_SCENE_NATIVE_FLOOD_REVALIDATION:return 0x00bca30cu;
    case PHARAOH_SCENE_NATIVE_DOCK_COUNT:return 0x00bcb9b0u;
    case PHARAOH_SCENE_NATIVE_LEGION_COUNT:return 0x00bcb9b4u;
    case PHARAOH_SCENE_NATIVE_LAST_LEGION_ID:return 0x00bcb9b8u;
    case PHARAOH_SCENE_NATIVE_FORMATIONS:return 0x00bcb9c8u;
    case PHARAOH_SCENE_NATIVE_SLOT_WALKERS:return 0x00d04e58u;
    case PHARAOH_SCENE_NATIVE_CELEBRANT_COUNTERS:return 0x00d0569cu;
    case PHARAOH_SCENE_NATIVE_CURRENT_WALKER:return 0x00d056f8u;
    case PHARAOH_SCENE_NATIVE_WALKER_SEQUENCE:return 0x00d056fcu;
    case PHARAOH_SCENE_NATIVE_WALKER_NAME_COUNTERS:return 0x00d05640u;
    case PHARAOH_SCENE_NATIVE_WARNING_MODE:return 0x00e38ea8u;
    case PHARAOH_SCENE_NATIVE_SCENARIO_MODE:return 0x00e38ebcu;
    case PHARAOH_SCENE_NATIVE_RUNTIME_DIFFICULTY:return 0x00e39080u;
    case PHARAOH_SCENE_NATIVE_FIRE_MESSAGE_FLAG:return 0x00e950e0u;
    case PHARAOH_SCENE_NATIVE_LAST_COLLAPSE_TICK:return 0x00e950ecu;
    case PHARAOH_SCENE_NATIVE_LAST_FIRE_TICK:return 0x00e950f0u;
    case PHARAOH_SCENE_NATIVE_FIRE_COUNT:return 0x00e95178u;
    case PHARAOH_SCENE_NATIVE_COLLAPSE_COUNT:return 0x00e9517cu;
    case PHARAOH_SCENE_NATIVE_MESSAGE_NEWEST:return 0x00e951e8u;
    case PHARAOH_SCENE_NATIVE_POPULATION_MILESTONES:return 0x00e951c5u;
    case PHARAOH_SCENE_NATIVE_ALLOWED_LEGIONS:return 0x00784d2au;
    case PHARAOH_SCENE_NATIVE_GOAL_DEFINITIONS:return 0x00784de0u;
    case PHARAOH_SCENE_NATIVE_RIVER_ENTRY:return 0x00784c8cu;
    case PHARAOH_SCENE_NATIVE_VEGETATION_RATES:return 0x00978d88u;
    case PHARAOH_SCENE_NATIVE_ROUTE_SEARCH_COUNT:return 0x00eadfd4u;
    case PHARAOH_SCENE_NATIVE_WATER_LIFT_LIST:return 0x0078e178u;
    case PHARAOH_SCENE_NATIVE_EVENT_MANAGER:return 0x00785d70u;
    case PHARAOH_SCENE_NATIVE_FOOD_UPDATE_EDITOR:return 0x00ea624au;
    case PHARAOH_SCENE_NATIVE_FERRY_QUEUES:return 0x00eaaf68u;
    case PHARAOH_SCENE_NATIVE_NEGATIVE_INFLUENCE:return 0x00eadcd4u;
    default:return 0;
    }
}

static void *native_at_address(const PharaohSavedSceneStorage *storage,
    uint32_t address, uint32_t bytes);

void *pharaoh_saved_scene_native_symbol(const PharaohSavedSceneStorage *storage,
    PharaohSavedSceneNativeSymbol symbol,uint32_t bytes)
{
    const uint32_t address=native_symbol_address(symbol);
    return address!=0?native_at_address(storage,address,bytes):NULL;
}

void *pharaoh_saved_scene_native_symbol_element(const PharaohSavedSceneStorage *storage,
    PharaohSavedSceneNativeSymbol symbol,uint32_t element,uint32_t stride,uint32_t bytes)
{
    const uint32_t base=native_symbol_address(symbol);
    if(base==0||(stride!=0&&element>(UINT32_MAX-base)/stride))return NULL;
    return native_at_address(storage,base+element*stride,bytes);
}

static void *native_at_address(const PharaohSavedSceneStorage *storage, uint32_t address,
    uint32_t bytes)
{
    PharaohChunkDescriptor shape[PHARAOH_SAVED_SCENE_CHUNKS];

    pharaoh_saved_game_schema_bind(shape, storage->destinations, NULL, NULL);
    for (uint32_t i = 0; i < PHARAOH_SAVED_SCENE_CHUNKS; ++i) {
        const uint32_t base = pharaoh_saved_scene_native_addresses[i];
        const uint32_t size = (uint32_t)shape[i].element_size * (uint32_t)shape[i].element_count;
        if (storage->destinations[i] != NULL && address >= base && bytes <= size
                && address - base <= size - bytes) {
            return (uint8_t *)storage->destinations[i] + (address - base);
        }
    }
    return NULL;
}
