#include <stdint.h>
#include "runtime/CityView.h"
#include "building/ConstructionSiteChecks.h"
#include "building/ConstructionBasicWarnings.h"
#include "rendering/SpriteRawBlit.h"
#include "ui/WindowStateActions.h"
#include "simulation/FinanceCalendar.h"
#define PTR(t,a) ((t *)(uintptr_t)(uint32_t)(a))
#define I32(a) (*PTR(const int32_t,a))
typedef struct FixtureCase {uint32_t op;int32_t tool,x,y,size,extra;uint32_t mask;} FixtureCase;
typedef uint8_t (*TerrainRule)(uint32_t);
static const TerrainRule terrain_rules[]={ConstructionTerrainRule00405b40,
 ConstructionTerrainRule00405b60,ConstructionTerrainRule00405b80};
static uint32_t actual_region_rule(uint32_t terrain,void *selector)
{return terrain_rules[(uint32_t)(uintptr_t)selector](terrain);}
typedef void (*BasicWarning)(const ConstructionBasicWarnings *,int32_t);
static const BasicWarning basic_warnings[]={ConstructionWarningWorkers,
 ConstructionWarningGranary,ConstructionWarningBooth,
 ConstructionWarningBandstand,ConstructionWarningPavilion,
 ConstructionWarningFort,ConstructionWarningRecruiter};
/* Insert after FixtureCase/PTR/I32, before fixture_run. Do not initialize
 * native backing data here: the runner seeds both native and C identically.
 * Supported replay domain: preview !=0, rejected-site commit requests,
 * direct SiteValid, and SelectSlot primary/secondary30/31/33.
 * Successful commit is also wired for dry0/road40 terrain, zero transient
 * pointers, no pending pyramid queue, valid even view0..6 and native venue
 * definitions. Allocation failure requires the real warning-disabled gate
 * (E38EC1==0 or E38DDA==0); no font/renderer is substituted. No replacement
 * endpoint or callback is installed. See the companion contract. */
#include "building/EntertainmentConstruction.h"

/* Shared native/C out arguments for op35; watch these eight bytes only,
 * rather than derived C-context storage in20100000+. */
#define ENTERTAINMENT_OUT_X 0x200f0100u
#define ENTERTAINMENT_OUT_Y 0x200f0104u

uint32_t fixture_entertainment(const FixtureCase *f)
{
    MapTerrainView *map = PTR(MapTerrainView,0x20100000);
    MapSurfaceContext *surface = PTR(MapSurfaceContext,0x20101000);
    BuildingAllocationContext *allocation = PTR(BuildingAllocationContext,0x20102000);
    VenueTileContext *venue = PTR(VenueTileContext,0x20103000);
    ConstructionUndoContext *backup = PTR(ConstructionUndoContext,0x20104000);
    EntertainmentConstructionContext *c = PTR(EntertainmentConstructionContext,0x20105000);
    MapGridGeometry *geometry = PTR(MapGridGeometry,0x20106000);
    MapBuildingUndo *undo = PTR(MapBuildingUndo,0x20107000);
    CityWarningContext *warnings = PTR(CityWarningContext,0x20108000);
    BuildingAllocationDefinition *definitions = PTR(BuildingAllocationDefinition,0x20109000);

    *map = (MapTerrainView){0};
    map->terrain = PTR(uint32_t,0xaf598c);
    map->origin = I32(0xbca2d8);
    map->width = I32(0xbca2d0);
    map->height = I32(0xbca2d4);
    *geometry = (MapGridGeometry){0};
    geometry->width = map->width;geometry->height = map->height;
    geometry->diamond_x_min = I32(0xbca2e8);geometry->diamond_y_min = I32(0xbca2ec);
    geometry->diamond_x_max = I32(0xbca2f0);geometry->diamond_y_max = I32(0xbca2f4);
    geometry->diamond_x_center = I32(0xbca2f8);geometry->diamond_y_center = I32(0xbca2fc);

    *surface = (MapSurfaceContext){0};
    surface->map = map;
    surface->geometry = geometry;
    surface->border_size = PTR(const int32_t,0xbca2dc);
    surface->flood_tiles = PTR(FloodTile *const,0xd05720);
    surface->building_ids = PTR(int16_t,0xb4e6fc);
    surface->buildings = PTR(BuildingTypeRecord,0x7999d8);
    surface->orientation = PTR(int32_t,0xbca2e0);
    surface->building_orientation = PTR(const uint32_t,0xe94e04);
    surface->groups = PTR(const SpriteGroupRecord,0xf55bb0);
    surface->image_ids = PTR(uint32_t,0xb7482c);
    surface->property_flags = PTR(uint8_t,0xb285cc);
    surface->edge_flags = PTR(uint8_t,0xb67d1c);
    surface->row_x_start = PTR(const int32_t,0xbc9f24);
    surface->row_x_end = PTR(const int32_t,0xbc9b94);
    surface->row_start_offset = PTR(const int32_t,0xbc9804);
    surface->current_tile = PTR(uint32_t,0xbc9768);
    surface->random = PTR(const uint8_t,0xacf85c);
    surface->footprints = (const MapTileAreaOffset (*)[6])(uintptr_t)0x5cc8c0;
    surface->placement_failed = PTR(uint32_t,0xbc9734);
    surface->blocked_grid = PTR(const int16_t,0xb350dc);
    surface->pyramid_queue_count = PTR(uint32_t,0xeaaf64);
    surface->pyramid_queue = PTR(uint32_t,0xeaac30);
    surface->pyramid_style = PTR(const uint32_t,0x5e4ef4);
    surface->pyramid_complex_offsets = PTR(const int32_t,0x5f5d08);

    *undo = (MapBuildingUndo){0};
    undo->live = surface->buildings;
    undo->backup = PTR(BuildingTypeRecord,0xba7888);
    undo->ids = PTR(int16_t,0xba746c);
    undo->count = PTR(uint32_t,0xbc95f0);
    undo->available = PTR(uint32_t,0xbc9694);
    surface->undo = undo;

    *warnings = (CityWarningContext){0};
    warnings->enabled = PTR(const uint8_t,0xe38ec1);
    warnings->construction_enabled = PTR(const uint8_t,0xe38dda);
    warnings->editor_active = PTR(const uint32_t,0x605a3c);
    warnings->orientation = PTR(const uint32_t,0xbca2e0);
    warnings->time = PTR(const uint32_t,0xe92e0c);
    warnings->state = PTR(uint32_t,0xf53f34);
    warnings->redraw = PTR(uint32_t,0xe94e20);
    warnings->warnings = PTR(CityWarning,0xe94e28);

    /* Only the context is normalized. Its values come from the actual native
     *20-byte rows, not synthetic definition tables or replacement children. */
    for (uint32_t i=0;i<237;++i) {
        definitions[i].size = *PTR(const uint8_t,0x5d06dc+i*20u);
        definitions[i].native_04 = *PTR(const uint8_t,0x5d06e0+i*20u);
    }

    *allocation = (BuildingAllocationContext){0};
    allocation->surface = surface;
    allocation->current_player = PTR(const uint32_t,0xeaac28);
    allocation->players = PTR(const ScenarioPlayerRuntime,0xea1870);
    allocation->definitions = definitions;
    allocation->water_patterns = (const int32_t (*)[24])(uintptr_t)0x5cc9e0;
    allocation->rotation = PTR(const uint32_t,0xbc9714);
    allocation->next_serial = PTR(uint32_t,0x78d7b4);
    allocation->highest_id = PTR(uint32_t,0x78d790);
    allocation->ferry_state = PTR(uint32_t,0xbca310);
    allocation->first_ferry = PTR(uint32_t,0xbc9800);
    allocation->undo.ready = PTR(const int32_t,0xbc968c);
    allocation->undo.mode = PTR(const int32_t,0xbc9694);
    allocation->undo.count = PTR(const int32_t,0xbc95f0);
    allocation->undo.ids = PTR(const int16_t,0xba746c);
    allocation->warnings = warnings;

    *venue = (VenueTileContext){0};
    venue->cleared = PTR(uint8_t,0xae8e7c);
    *backup = (ConstructionUndoContext){0};
    backup->saved_terrain = PTR(uint32_t,0x9de62c);
    backup->saved_images = PTR(uint32_t,0xa1126c);
    backup->saved_bytes[0] = PTR(uint8_t,0x9d1b1c);
    backup->saved_bytes[1] = PTR(uint8_t,0x9b84fc);
    backup->saved_bytes[2] = PTR(uint8_t,0x9ab9ec);

    *c = (EntertainmentConstructionContext){0};
    c->allocation = allocation;
    c->venue_tiles = venue;
    c->backup = backup;
    c->players = PTR(EntertainmentPlayer,0xea1870);
    c->selection_x = PTR(const uint32_t,0xbca304);
    c->selection_y = PTR(const uint32_t,0xbca308);
    c->occupancy = PTR(uint32_t,0x775614);
    c->bandstand_ranks = PTR(const int32_t,0x5d2960);
    c->pavilion_ranks = PTR(const int32_t,0x5d2984);
    c->patterns_by_size[0] = PTR(const uint8_t,0x5d2924);
    c->patterns_by_size[1] = PTR(const uint8_t,0x5d2928);
    c->patterns_by_size[2] = PTR(const uint8_t,0x5d2934);
    c->patterns_by_size[3] = PTR(const uint8_t,0x5d2944);
    c->placed_count = PTR(uint32_t,0xbc971c);

    switch (f->op) {
    case 30:
        return EntertainmentBuildBooth(c,(uint32_t)f->size,f->x,f->y);
    case 31:
        return EntertainmentBuildBandstand(c,(uint32_t)f->size,f->x,f->y);
    case 32:
        return EntertainmentBuildPavilion(c,(uint32_t)f->size,f->x,f->y);
    case 33:
        return EntertainmentBuildFestivalSquare(c,(uint32_t)f->size,f->x,f->y);
    case 34:
        return EntertainmentSiteValid(c,(EntertainmentKind)f->tool);
    case 35:
        return EntertainmentSelectSlot(c,f->x,f->y,
            PTR(int32_t,ENTERTAINMENT_OUT_X),PTR(int32_t,ENTERTAINMENT_OUT_Y),
            (EntertainmentKind)f->tool,(EntertainmentKind)f->extra);
    default:
        return 0; /* Dispatcher contract: only operations30..35 reach here. */
    }
}

/* Insert after FixtureCase/PTR/I32 and before fixture_run.
 * Dispatch only op37..41 here. The runner initializes native backing data
 * identically; this function writes only derived C contexts and diagnostics.
 * Actual warning post is used. Its real text gates E38EC1/E38DDA must be
 * disabled, as in the existing BasicWarnings cohort. No endpoint substitution.
 * FOOD_SUPPLY_STATUS is C-only diagnostics, excluded from native data watches:
 *0=normal value/void;1=native signed IDIV overflow. On1 ignore returned EAX and
 * compare native divide exception + owned data effects up to that phase. */
#include "population/FoodSupplyQuery.h"
#include "building/ConstructionBasicWarnings.h"
#define FOOD_SUPPLY_STATUS 0x200f0200u

uint32_t fixture_food_supply(const FixtureCase *f)
{
    FoodSupplyQueryContext *query = PTR(FoodSupplyQueryContext,0x20100000);
    OccupancyState *occupancy = PTR(OccupancyState,0x20101000);
    CityWarningContext *warning = PTR(CityWarningContext,0x20102000);
    ConstructionBasicWarnings *basic = PTR(ConstructionBasicWarnings,0x20103000);
    uint32_t value = 0;
    PercentageScaleStatus status = PercentageScaleValue;

    *occupancy = (OccupancyState){0};
    occupancy->grid_origin = (uint32_t)I32(0xbca2d8);
    occupancy->last_origin = (uint32_t)I32(0xbc9768);
    occupancy->offsets = PTR(const OccupancyOffset,0x5cc8c0);
    occupancy->terrain = PTR(const uint32_t,0xaf598c);
    occupancy->objects = PTR(const uint8_t *const,0xd05720);
    /* The real query adapter reads x/y from native264-byte building records
     * immediately before region_has_active_occupant. Its normalized two-WORD
     * occupancy->buildings view is unused; no incorrect native-stride cast. */

    *query = (FoodSupplyQueryContext){0};
    query->buildings = PTR(const BuildingTypeRecord,0x7999d8);
    query->models = PTR(const BuildingModelRecord,0x705ea4);
    query->players = PTR(const FoodSupplyPlayer,0xea1870);
    query->current_player = PTR(const uint32_t,0xeaac28);
    query->first_ratio_price = PTR(const uint32_t,0x78d66c);
    query->second_ratio_price = PTR(const uint32_t,0x78d668);
    query->cities = PTR(const EmpireCityRecord,0x77de00);
    query->trade_amounts = PTR(const EmpireTradeAmounts,0x77646c);
    query->map_origin = PTR(const int32_t,0xbca2d8);
    query->current_tile = PTR(uint32_t,0xbc9768);
    query->soil_values = PTR(const uint8_t,0xa5d4cc);
    query->footprints = (const MapTileAreaOffset (*)[6])(uintptr_t)0x5cc8c0;
    query->occupancy = occupancy;

    *warning = (CityWarningContext){0};
    warning->enabled = PTR(const uint8_t,0xe38ec1);
    warning->construction_enabled = PTR(const uint8_t,0xe38dda);
    warning->editor_active = PTR(const uint32_t,0x605a3c);
    warning->orientation = PTR(const uint32_t,0xbca2e0);
    warning->time = PTR(const uint32_t,0xe92e0c);
    warning->state = PTR(uint32_t,0xf53f34);
    warning->redraw = PTR(uint32_t,0xe94e20);
    warning->warnings = PTR(CityWarning,0xe94e28);
    /* Actual gate early return excludes text/font fields. They are not fake
     * callbacks or resident substitute text objects. */

    *basic = (ConstructionBasicWarnings){0};
    basic->editor_active = warning->editor_active;
    basic->warnings = warning;
    basic->models = query->models;
    basic->players = PTR(const ScenarioPlayerRuntime,0xea1870);
    basic->current_player = PTR(const int32_t,0xeaac28);
    basic->native_mode_784bbc = PTR(const uint32_t,0x784bbc);
    basic->food_supply = query;

    switch (f->op) {
    case 37: {
        const FoodSupplyQueryResult result = CityFoodSupplyQuery(query);
        status = result.status;
        value = (uint32_t)result.value;
        break;
    }
    case 38:
        status = ConstructionWarningFoodSupply(basic,f->tool);
        value = 0; /* Normal native logical result is void, not incidentalEAX. */
        break;
    case 39:
        value = (uint32_t)FoodSupplyFarmCapacity(query,f->tool,(uint8_t)f->size);
        break;
    case 40:
        value = (uint32_t)FoodSupplyAreaQuality(query,f->x,f->y,f->size,f->extra);
        break;
    case 41:
        value = (uint32_t)FoodSupplyFarmQuality(query,f->tool);
        break;
    default:
        break; /* Dispatcher contract restricts this helper to37..41. */
    }
    *PTR(uint32_t,FOOD_SUPPLY_STATUS) = (uint32_t)status;
    return value;
}

#include "military/ConstructionAlert.h"

#include "building/DockAccess.h"

static uint32_t fixture_water(const FixtureCase *f)
{
 const WaterRoutingContext water={
  .routing_tiles=PTR(const uint8_t,0xed4140),.distance=PTR(uint32_t,0xeed760),
  .deferred_visits=PTR(uint8_t,0xeae010),.queue=PTR(uint32_t,0xf203a0),
  .start=PTR(uint32_t,0xeae004),.queue_head=PTR(uint32_t,0xeae00c),
  .queue_tail=PTR(uint32_t,0xeae008),.origin=PTR(const int32_t,0xbca2d8)};
 if(f->op==43)return WaterRoutingBuildDistance(&water,f->x,f->y);
 RoadAccessMap access={0};
 access.terrain=PTR(const uint32_t,0xaf598c);access.routing_distance=PTR(const int32_t,0xeed760);
 access.perimeter_offsets=(const int32_t (*)[24])PTR(const int32_t,0x5cc9e0);access.origin=I32(0xbca2d8);
 const DockAccessContext dock={.water=&water,.access=&access,
  .river_entry_x=PTR(const int16_t,0x784c8c),.river_entry_y=PTR(const int16_t,0x784c8e),
  .buildings=PTR(BuildingTypeRecord,0x7999d8),.highest_building_id=PTR(const int32_t,0x78d790)};
 if(f->op==44)return DockIsConnectedToOpenWater(&dock,f->x,f->y);
 DocksRefreshWaterAccess(&dock);return 0;
}

#include "map/SurfacePaint.h"

static uint32_t fixture_paint(const FixtureCase *f)
{
 MapTerrainView map={0};map.width=I32(0xbca2d0);map.height=I32(0xbca2d4);map.origin=I32(0xbca2d8);map.terrain=PTR(uint32_t,0xaf598c);
 MapSurfaceContext surface={0};surface.map=&map;
 surface.border_size=PTR(const int32_t,0xbca2dc);surface.orientation=PTR(int32_t,0xbca2e0);
 surface.building_orientation=PTR(const uint32_t,0xe94e04);surface.height_values=PTR(const int8_t,0xac2d4c);
 surface.flood_tiles=PTR(FloodTile *const,0xd05720);surface.building_ids=PTR(int16_t,0xb4e6fc);
 surface.buildings=PTR(BuildingTypeRecord,0x7999d8);surface.groups=PTR(const SpriteGroupRecord,0xf55bb0);
 surface.image_ids=PTR(uint32_t,0xb7482c);surface.property_flags=PTR(uint8_t,0xb285cc);surface.edge_flags=PTR(uint8_t,0xb67d1c);
 surface.row_x_start=PTR(const int32_t,0xbc9f24);surface.row_x_end=PTR(const int32_t,0xbc9b94);surface.row_start_offset=PTR(const int32_t,0xbc9804);
 surface.current_tile=PTR(uint32_t,0xbc9768);surface.random=PTR(const uint8_t,0xacf85c);
 surface.footprints=(const MapTileAreaOffset (*)[6])PTR(const int32_t,0x5cc8c0);
 surface.placement_failed=PTR(uint32_t,0xbc9734);surface.pyramid_queue_count=PTR(uint32_t,0xeaaf64);surface.pyramid_queue=PTR(uint32_t,0xeaac30);
 ConstructionUndoContext backup={0};backup.saved_terrain=PTR(uint32_t,0x9de62c);backup.saved_images=PTR(uint32_t,0xa1126c);
 backup.saved_bytes[0]=PTR(uint8_t,0x9d1b1c);backup.saved_bytes[1]=PTR(uint8_t,0x9b84fc);backup.saved_bytes[2]=PTR(uint8_t,0x9ab9ec);
 ConstructionEntryPoints points;
 for(uint32_t i=0;i<4;++i){points.primary_x[i]=PTR(const int16_t,0x784b64)[i];points.primary_y[i]=PTR(const int16_t,0x784b6c)[i];points.secondary_x[i]=PTR(const int32_t,0x784cc0)[i];points.secondary_y[i]=PTR(const int32_t,0x784cd0)[i];}
 const SurfacePaintContext paint={&surface,&backup,PTR(uint8_t,0xae8e7c),&points,PTR(uint32_t,0xbc971c)};
 if(f->op==46)ConstructionPaintPavedRoads(&paint,f->x,f->y,f->size,f->extra);
 else ConstructionPaintGardens(&paint,f->x,f->y,f->size,f->extra);
 return 0;
}

#include "map/BridgePlacement.h"
static uint32_t fixture_bridge(const FixtureCase *f)
{
 SceneRouting *r=PTR(SceneRouting,0x20100000);
 BridgePlacementContext *c=PTR(BridgePlacementContext,0x20101000);
 *r=(SceneRouting){0};
 r->geometry=PTR(const SavedGameGeometry,0xbca2d0);
 r->terrain=PTR(uint32_t,0xaf598c);
 r->building_ids=PTR(const int16_t,0xb4e6fc);
 r->buildings=PTR(const BuildingTypeRecord,0x7999d8);
 r->tile_direction=PTR(const uint8_t,0xadc36c);
 r->random=PTR(const uint8_t,0xacf85c);
 r->images=PTR(uint32_t,0xb7482c);
 r->edges=PTR(uint8_t,0xb67d1c);
 r->footprints=PTR(uint8_t,0xb285cc);
 r->citizen=PTR(uint8_t,0xee0c50);
 r->noncitizen=PTR(uint8_t,0xec7630);
 r->water=PTR(uint8_t,0xed4140);
 r->flood_tiles=PTR(FloodTile *const,0xd05720);
 r->cleared_building_image=PTR(const uint32_t,0xf56b8c);
 r->flood_image_base=PTR(const uint32_t,0xf56c34);
 r->map_orientation=PTR(const int32_t,0xbca2e0);
 r->city_orientation=PTR(const int32_t,0xe94e04);
 r->buildings_without_id_cleared=PTR(uint32_t,0xf535bc);
 /* Baseline fixture has no active ferry records. For active ferries bind an
  * actual fully-backed FerryContext via FerryBindSceneRouting,
  * never noop callbacks. No fields required by the inactive branch are faked. */
 c->state=PTR(BridgePlacementState,0xbc96f4);
 c->routing=r;c->tile_direction=PTR(uint8_t,0xadc36c);
 MapPlaceBridge(c,f->x,f->y,f->extra);
 return 0; /* Logical native result is void. */
}


#include "building/HousingConstruction.h"
#include "building/ConstructionCommitSupport.h"
#include "map/WallConstruction.h"
#include "map/ConstructionRouteActions.h"
static uint32_t fixture_housing_routes(const FixtureCase *f)
{
 /* op49+ reaches the default branch after constructing the common contexts;
  * no Native backing state is changed by that context-only phase. */
 (void)fixture_entertainment(f);
 MapSurfaceContext *s=PTR(MapSurfaceContext,0x20101000);
 BuildingAllocationContext *allocation=PTR(BuildingAllocationContext,0x20102000);
 ConstructionUndoContext *backup=PTR(ConstructionUndoContext,0x20104000);
 MapGridGeometry *geometry=PTR(MapGridGeometry,0x20106000);
 CityWarningContext *warnings=PTR(CityWarningContext,0x20108000);
 s->editor_active=PTR(const uint32_t,0x605a3c);s->force_paved_roads=PTR(const uint32_t,0x978d74);
 s->water_context=PTR(MapImageContextRecord,0x5ca658);s->bank_context=PTR(MapImageContextRecord,0x5cac58);
 s->paved_road_context=PTR(MapImageContextRecord,0x5cc378);s->dirt_road_context=PTR(MapImageContextRecord,0x5cc268);
 s->wall_context=PTR(MapImageContextRecord,0x5cb9d8);s->wall_gatehouse_context=PTR(MapImageContextRecord,0x5cbcd8);
 s->channel_context=PTR(MapImageContextRecord,0x5cc678);
 s->height_values=PTR(const int8_t,0xac2d4c);s->canal_water=PTR(uint8_t,0xae8e7c);
 s->scan_x=PTR(int32_t,0xbc9764);s->scan_y=PTR(int32_t,0xbc9760);
 s->adjacent=PTR(uint32_t,0xbc97c0);s->selection=PTR(MapImageSelection,0xbc9740);
 /* Native482650 uses E0 for the outer row and E4 for the column. */
 s->area_x=PTR(int32_t,0xd3b4e4);s->area_y=PTR(int32_t,0xd3b4e0);

 SceneRouting *r=PTR(SceneRouting,0x2010a000);
 *r=(SceneRouting){0};
 r->geometry=PTR(const SavedGameGeometry,0xbca2d0);
 r->terrain=PTR(uint32_t,0xaf598c);
 r->building_ids=PTR(const int16_t,0xb4e6fc);
 r->buildings=PTR(const BuildingTypeRecord,0x7999d8);
 r->tile_direction=PTR(const uint8_t,0xadc36c);
 r->random=PTR(const uint8_t,0xacf85c);
 r->images=PTR(uint32_t,0xb7482c);
 r->edges=PTR(uint8_t,0xb67d1c);
 r->footprints=PTR(uint8_t,0xb285cc);
 r->citizen=PTR(uint8_t,0xee0c50);
 r->noncitizen=PTR(uint8_t,0xec7630);
 r->water=PTR(uint8_t,0xed4140);
 r->flood_tiles=PTR(FloodTile *const,0xd05720);
 r->cleared_building_image=PTR(const uint32_t,0xf56b8c);
 r->flood_image_base=PTR(const uint32_t,0xf56c34);
 r->map_orientation=PTR(const int32_t,0xbca2e0);
 r->city_orientation=PTR(const int32_t,0xe94e04);
 r->buildings_without_id_cleared=PTR(uint32_t,0xf535bc);
 /* Baseline fixture has no active ferry records. For active ferries bind an
  * actual fully-backed FerryContext via FerryBindSceneRouting,
  * never noop callbacks. No fields required by the inactive branch are faked. */

 r->walls=PTR(uint8_t,0xebab20);
 ConstructionEntryPoints points;
 for(uint32_t i=0;i<4;++i){points.primary_x[i]=PTR(const int16_t,0x784b64)[i];points.primary_y[i]=PTR(const int16_t,0x784b6c)[i];points.secondary_x[i]=PTR(const int32_t,0x784cc0)[i];points.secondary_y[i]=PTR(const int32_t,0x784cd0)[i];}
 HousingWarningContext *hw=PTR(HousingWarningContext,0x2010b000);
 *hw=(HousingWarningContext){PTR(const uint32_t,0x605a3c),PTR(const uint32_t,0xe38ebc),PTR(const uint32_t,0xeaac28),PTR(const int8_t,0xe38ea8),PTR(const HousingWarningCity,0xea1870),warnings};

 HouseHealthContext *health=PTR(HouseHealthContext,0x2010c000);
 *health=(HouseHealthContext){0};health->buildings=s->buildings;health->house_models=PTR(const HouseModel,0x70cdcc);
 health->players=allocation->players;health->current_player=allocation->current_player;health->difficulty=PTR(const uint8_t,0x784cb0);
 health->random=(RandomGeneratorContext){PTR(RandomGeneratorValues,0xd3b364),PTR(uint32_t,0xd3b1c8),PTR(int32_t,0xd3b1c4)};
 health->search=(MapRingActorSearchContext){s->map->terrain,PTR(const int16_t,0xb350dc),PTR(const WalkerQueryRecord,0xbcd5f8),s->current_tile,s->map->origin,s->map->width,s->map->height};
 allocation->health=health;allocation->house_models=health->house_models;

 OccupancyState *occupancy=PTR(OccupancyState,0x2010d000);
 *occupancy=(OccupancyState){0};occupancy->grid_origin=(uint32_t)s->map->origin;occupancy->last_origin=*s->current_tile;
 occupancy->offsets=PTR(const OccupancyOffset,0x5cc8c0);occupancy->terrain=s->map->terrain;occupancy->objects=PTR(const uint8_t *const,0xd05720);
 allocation->occupancy=occupancy;
 FoodSupplyQueryContext *food=PTR(FoodSupplyQueryContext,0x2010e000);
 *food=(FoodSupplyQueryContext){0};food->buildings=s->buildings;food->models=PTR(const BuildingModelRecord,0x705ea4);
 food->players=PTR(const FoodSupplyPlayer,0xea1870);food->current_player=allocation->current_player;
 food->first_ratio_price=PTR(const uint32_t,0x78d66c);food->second_ratio_price=PTR(const uint32_t,0x78d668);
 food->cities=PTR(const EmpireCityRecord,0x77de00);food->trade_amounts=PTR(const EmpireTradeAmounts,0x77646c);
 food->map_origin=PTR(const int32_t,0xbca2d8);food->current_tile=s->current_tile;food->soil_values=PTR(const uint8_t,0xa5d4cc);food->footprints=s->footprints;food->occupancy=occupancy;
 ConstructionBasicWarnings basic={0};basic.editor_active=s->editor_active;basic.warnings=warnings;
 basic.current_player=PTR(const int32_t,0xeaac28);basic.players=allocation->players;basic.native_mode_784bbc=PTR(const uint32_t,0x784bbc);basic.food_supply=food;
 const HousingConstructionContext housing={allocation,&basic,hw,r,PTR(const uint32_t,0xf5653c),PTR(uint32_t,0xbc971c),PTR(uint8_t,0xe38dca)};
 const WallTilePlacementContext wall_tiles={s,PTR(uint32_t,0xbc971c),PTR(uint32_t,0xbc9718),PTR(const int32_t,0x705f94),PTR(const int32_t,0x7078e4)};
 const WallConstructionContext walls={&wall_tiles,backup,PTR(uint8_t,0xae8e7c),&points,r,PTR(uint8_t,0xe38dca)};

 ConstructionRouteQueries *q=PTR(ConstructionRouteQueries,0x2010f000);
 *q=(ConstructionRouteQueries){0};q->terrain=s->map->terrain;q->image_ids=PTR(const int32_t,0xb7482c);q->orientation=s->orientation;
 q->building_ids=s->building_ids;q->buildings=s->buildings;q->flood_tiles=s->flood_tiles;q->height_values=s->height_values;q->property_flags=s->property_flags;
 q->distances=PTR(const uint32_t,0xeed760);q->road_flags=s->adjacent;
 q->group_f56b84=PTR(const int32_t,0xf56b84);q->group_f56c34=PTR(const int32_t,0xf56c34);q->group_f56cd4=PTR(const int32_t,0xf56cd4);
 q->group_f5695c=PTR(const int32_t,0xf5695c);q->group_f56c44=PTR(const int32_t,0xf56c44);q->group_f56c94=PTR(const int32_t,0xf56c94);
 const ConstructionRouteContext route={q,PTR(const int32_t,0xbca2d8),PTR(const uint8_t,0xee0c50),PTR(uint32_t,0xeed760),PTR(uint32_t,0xf203a0),PTR(uint8_t,0xeae010),PTR(uint32_t,0xeae004),PTR(uint32_t,0xeae00c),PTR(uint32_t,0xeae008),PTR(uint32_t,0xeadfd4)};
 const LandRouteFillContext fill={&route,geometry,PTR(const int32_t,0xbca2e8),PTR(const int32_t,0xbca2ec)};
 const RouteTilePlacementContext tiles={s,PTR(const int32_t,0xbca2e8),PTR(const int32_t,0xbca2ec),PTR(uint32_t,0xbc971c)};
 const RouteWalkContext walk={&tiles,q,PTR(const int32_t,0xbca2d8),PTR(const uint32_t,0xeed760),PTR(uint32_t,0xeae000),(const int32_t (*)[4])(uintptr_t)0x5f815c,PTR(const int32_t,0x5f80fc),PTR(const RouteCoordinateDelta,0x5f811c)};
 const ConstructionRouteActionsContext actions={&fill,&walk,backup,PTR(uint8_t,0xae8e7c),r,PTR(uint8_t,0xe38dca)};
 switch(f->op){
 case 49:MapUndoReleaseReservations(s->undo,s->buildings);break;
 case 50:HousingMigrationPostMessage(hw,f->tool);break;
 case 51:HousingWarningUnemployment(hw);break;
 case 52:HousingWarningLaborNeed(hw);break;
 case 53:MapSetConstructionWallTile(&wall_tiles,f->x,f->y,(uint32_t)f->tool,f->mask);break;
 case 54:ConstructionPlaceWallStrip(&walls,f->tool,f->x,f->y,f->size,f->extra,f->mask);break;
 case 55:return ConstructionBuildHousingRectangle(&housing,(uint32_t)f->tool,f->x,f->y,f->size,f->extra);
 case 56:MapSetRoadTile(&tiles,f->x,f->y,f->tool);break;
 case 57:MapSetCanalTile(&tiles,f->x,f->y,f->extra,f->tool);break;
 case 58:return MapConstructionCheckedDistances(&fill,f->x,f->y,f->tool);
 case 59:return MapPlaceRoutedBuilding(&walk,f->size,f->extra,f->x,f->y,f->tool);
 case 60:ConstructionPlaceRoadRoute(&actions,f->tool,f->x,f->y,f->size,f->extra);break;
 case 61:ConstructionPlaceCanalRoute(&actions,f->tool,f->x,f->y,f->size,f->extra);break;
 }
 return 0; /* All other entries are logically void. */
}

__declspec(dllexport) uint32_t __cdecl fixture_run(const FixtureCase *f)
{
 if(f->op>=49&&f->op<=61)return fixture_housing_routes(f);
 if(f->op>=37&&f->op<=41)return fixture_food_supply(f);
 if(f->op>=43&&f->op<=45)return fixture_water(f);
 if(f->op==46||f->op==47)return fixture_paint(f);
 if(f->op==48)return fixture_bridge(f);
 if(f->op==42){
  const ConstructionAlertContext alert={PTR(ConstructionAlertFormation,0xbcb9c8),PTR(uint32_t,0xd3b4fc),PTR(uint32_t,0xd3b4f8)};
  ConstructionAlertFormations(&alert,f->x,f->y);return 0;
 }
 if(f->op>=30&&f->op<=35)return fixture_entertainment(f);
 if(f->op==29){
  CityViewState v={0};
  CityProjectionLookup *p=PTR(CityProjectionLookup,0x70e40c);
  v.viewport=&p->viewport;v.camera_x=PTR(int32_t,0x70e478);v.camera_y=PTR(int32_t,0x70e474);
  MinimapCalculateProjectionOrigin(&v,p,f->x,f->y,PTR(int32_t,0x70e3dc),PTR(int32_t,0x70e3d8));return 0;
 }
 if(f->op==36){
  MapTerrainView region={0};region.terrain=PTR(uint32_t,0xaf598c);
  region.origin=I32(0xbca2d8);region.width=I32(0xbca2d0);region.height=I32(0xbca2d4);
  return MapRegionTerrainCountReached(&region,f->x,f->y,f->size,f->extra,
   (uint32_t)f->tool,I32(0x200f0018),PTR(int32_t,0xd3b4e4),PTR(int32_t,0xd3b4e0));
 }
 MapGridGeometry geo;
 MapTerrainView map;
 MonumentPlacementContext placement;
 MapSurfaceContext surface;
 ConstructionEntryPoints points;
 TempleComplexSiteContext temple;
 MausoleumProjectionContext projection;
 ComplexProgressContext progress;
 EventCalendarView calendar;
 CityWarningContext warning;
 ConstructionMilitaryWarnings military;
 int32_t ids[13];const int16_t *targets[13];
 geo.width=I32(0xbca2d0);geo.height=I32(0xbca2d4);
 geo.diamond_x_min=I32(0xbca2e8);geo.diamond_y_min=I32(0xbca2ec);
 geo.diamond_x_max=I32(0xbca2f0);geo.diamond_y_max=I32(0xbca2f4);
 geo.diamond_x_center=I32(0xbca2f8);geo.diamond_y_center=I32(0xbca2fc);
 map.terrain=PTR(uint32_t,0xaf598c);map.origin=I32(0xbca2d8);map.width=geo.width;map.height=geo.height;
 placement.geometry=&geo;placement.terrain=map.terrain;placement.origin=PTR(const int32_t,0xbca2d8);
 placement.world_x=PTR(const int32_t,0xbca2e8);placement.world_y=PTR(const int32_t,0xbca2ec);
 placement.current_tile=PTR(uint32_t,0xbc9768);placement.footprints=(const MapTileAreaOffset (*)[6])(uintptr_t)0x5cc8c0;
 for(int32_t i=0;i<4;++i){
  points.primary_x[i]=PTR(const int16_t,0x784b64)[i];points.primary_y[i]=PTR(const int16_t,0x784b6c)[i];
  points.secondary_x[i]=PTR(const int32_t,0x784cc0)[i];points.secondary_y[i]=PTR(const int32_t,0x784cd0)[i];
 }
 if(f->op==0){
  surface.map=&map;surface.geometry=&geo;surface.current_tile=placement.current_tile;
  surface.footprints=placement.footprints;surface.blocked_grid=PTR(const int16_t,0xb350dc);
  surface.image_ids=PTR(uint32_t,0xb7482c);surface.flood_tiles=PTR(FloodTile *const,0xd05720);
  return GatehouseSiteFits(&surface,PTR(const GatehouseImagePart,0x5df810),f->x,f->y,f->size);
 }
 if(f->op==1){
  temple.map=&map;temple.walker_ids=PTR(const int16_t,0xb350dc);temple.entry_points=&points;
  temple.orientation=PTR(const int32_t,0xbca2e0);temple.construction_orientation=PTR(const int32_t,0xbc9714);
  return (uint32_t)TempleComplexCanPlace(&temple,f->x,f->y);
 }
 if(f->op==2){
  projection.initial_parts=PTR(const MausoleumPartDescriptor,0x5e2ad8);
  projection.projected_parts=(MausoleumPartDescriptor *)0;projection.projection_scale_x=0;projection.projection_scale_y=0;
  return MausoleumCanPlace(&placement,&projection,PTR(const int32_t,0xbca2e0),(uint32_t)f->extra);
 }
 if(f->op==3)return SunTempleCanPlace(&placement,PTR(const MonumentImagePart,0x601dd8),(uint32_t)f->extra);
 if(f->op==4){
  progress.buildings=PTR(BuildingTypeRecord,0x7999d8);progress.walkers=PTR(const WalkerQueryRecord,0xbcd5f8);
  progress.sun_temple_parts=PTR(const ComplexPartDefinition,0x601de4);
  progress.mausoleum_parts=(const ComplexPartDefinition *)0;
  for(int32_t i=0;i<13;++i){ids[i]=I32(0x596084+16*i);targets[i]=PTR(const int16_t,I32(0x596088+16*i));}
  progress.reference_ids=ids;progress.reference_targets=targets;
  return SunTempleHasCompleted(&progress);
 }
 if(f->op>=18&&f->op<=20)return terrain_rules[f->op-18]((uint32_t)f->tool);
 if(f->op==21){GraphicsAndBytes(PTR(uint32_t,0x20000000u+(uint32_t)f->y),f->x,(uint8_t)f->tool);return 0;}
 if(f->op==22)return (uint32_t)CityBuildingsHasTreasury(PTR(const BuildingTypeRecord,0x7999d8),I32(0x78d790));
 if(f->op==23)return (uint32_t)pharaoh_building_type_is_0046fde0_group(f->tool);
 if(f->op==24)return (uint32_t)MapRegionMatchesPredicate(&map,f->x,f->y,f->size,f->extra,
     actual_region_rule,(void *)(uintptr_t)(uint32_t)f->tool,PTR(int32_t,0xd3b4e4),PTR(int32_t,0xd3b4e0));
 if(f->op==25){GameUndoFinishBuild((uint32_t)I32(0xbc9728),PTR(uint32_t,0xbc9684),PTR(int32_t,0xbc9688),PTR(int32_t,0xbc968c),PTR(uint8_t,0xe38dca));return 0;}
 if(f->op==26)return (uint32_t)WalkerEnemyNearBuildingSite(PTR(const WalkerQueryRecord,0xbcd5f8),f->x,f->y,f->size,f->extra);
 if(f->op==27){
  uint32_t base=0xea1870u+(uint32_t)f->tool*0x49d8u;
  uint8_t active=*PTR(const uint8_t,base+2);int32_t editor=I32(0x605a3c);
  FinanceLedger ledger;ledger.treasury=I32(base+12);ledger.construction_current_year=(uint32_t)I32(base+0x2c8c);
  pharaoh_finance_process_construction(&ledger,active,editor,f->x);
  if(active==1&&editor!=1){*PTR(int32_t,base+12)=ledger.treasury;*PTR(uint32_t,base+0x2c8c)=ledger.construction_current_year;}
  return 0;
 }
 if(f->op==28)return (uint32_t)BuildingStoresTreasuryFunds(PTR(const BuildingTypeRecord,0x7999d8),f->x);
 calendar.scenario_start_year=PTR(const int16_t,0x7848d8);calendar.current_year=PTR(const int32_t,0x78d7bc);calendar.current_month=PTR(const int32_t,0x78d7c0);
 if(f->op==6)return ConstructionAreaHasEntryPoint(&points,f->x,f->y,f->size,f->extra);
 if(f->op==7){
  const ScenarioEvent *previous=f->x<0?(const ScenarioEvent *)0:&PTR(ScenarioEvent,0x785d74)[f->x];
  return (uint32_t)(uintptr_t)ScenarioInvasionNext(PTR(ScenarioEvent,0x785d74),I32(0x785d70),previous,f->y!=0,PTR(uint8_t,0x78a634),PTR(int32_t,0x5d9a40));
 }
 if(f->op==8)return EventIsFutureResult(&PTR(ScenarioEvent,0x785d74)[f->x],&calendar);
 if(f->op==9)return EventIsRunning(&PTR(ScenarioEvent,0x785d74)[f->x],&calendar);
 if(f->op!=5&&(f->op<10||f->op>17)){__debugbreak();return 0;}
 warning.enabled=PTR(const uint8_t,0xe38ec1);warning.construction_enabled=PTR(const uint8_t,0xe38dda);
 warning.editor_active=PTR(const uint32_t,0x605a3c);warning.orientation=PTR(const uint32_t,0xbca2e0);
 warning.time=PTR(const uint32_t,0xe92e0c);warning.state=PTR(uint32_t,0xf53f34);warning.redraw=PTR(uint32_t,0xe94e20);
 warning.warnings=PTR(CityWarning,0xe94e28);warning.selection=(TextSelection *)0;
 warning.font=(const BitmapFont *)0;warning.glyph_map=(const uint8_t *)0;warning.current_glyph=(uint32_t *)0;
 if(f->op>=10&&f->op<=17){
  ConstructionBasicWarnings basic;
  basic.editor_active=warning.editor_active;basic.warnings=&warning;basic.map=&map;
  basic.models=PTR(const BuildingModelRecord,0x705ea4);basic.players=PTR(const ScenarioPlayerRuntime,0xea1870);
  basic.current_player=PTR(const int32_t,0xeaac28);basic.granary_count=PTR(const int32_t,0x705854);
  basic.booth_count=PTR(const int32_t,0x7057cc);basic.bandstand_count=PTR(const int32_t,0x7057c4);
  basic.pavilion_count=PTR(const int32_t,0x7057c8);basic.fort_count=PTR(const int32_t,0x7058b8);
  if(f->op==17)ConstructionWarningWell(&basic,f->tool,f->x,f->y);
  else basic_warnings[f->op-10](&basic,f->tool);
  return 0;
 }
 military.editor_active=warning.editor_active;military.invasion_warning_shown=PTR(const uint32_t,0xbcb9b4);
 military.events=PTR(ScenarioEvent,0x785d74);military.event_count=PTR(const int32_t,0x785d70);
 military.current_player=PTR(const int32_t,0xeaac28);military.invasion_search_flag=PTR(uint8_t,0x78a634);
 military.current_event_index=PTR(int32_t,0x5d9a40);military.calendar=&calendar;
 military.players=PTR(const ScenarioPlayerRuntime,0xea1870);military.warnings=&warning;
 ConstructionWarningMilitary(&military,f->tool);return 0;
}
