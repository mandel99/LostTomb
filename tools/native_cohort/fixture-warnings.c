#include <stdint.h>
#include "building/ConstructionResourceWarnings.h"
#include "building/ConstructionCommitSupport.h"
#define PTR(t,a) ((t *)(uintptr_t)(uint32_t)(a))
#define I32(a) (*PTR(const int32_t,a))
typedef struct FixtureCase {uint32_t operation;int32_t tool,x,y,size,extra;} FixtureCase;
typedef void (*Warning)(const ConstructionResourceWarnings *,int32_t);
static const Warning entries[]={
 ConstructionWarningBrewery,
 ConstructionWarningWeaver,
 ConstructionWarningJeweler,
 ConstructionWarningPotter,
 ConstructionWarningPapyrus,
 ConstructionWarningPaint,
 ConstructionWarningCattle,
 ConstructionWarningCarpenters,
 ConstructionWarningSandstone,
 ConstructionWarningBricks,
 ConstructionWarningLamps,
 ConstructionWarningSenet,
 ConstructionWarningZoo,
 ConstructionWarningPapyrusUsers,
 ConstructionWarningMortuary,
 ConstructionWarningArtisans,
 ConstructionWarningPyramid,
 ConstructionWarningPtolemaic,
 ConstructionWarningVenueSchools,
};
__declspec(dllexport) uint32_t __cdecl fixture_run(const FixtureCase *f)
{
 CityWarningContext w={0};
 EmpireSupplyContext supply;
 ConstructionResourceWarnings c;
 MapTerrainView map;
 RoadAccessContext road;
 ConstructionAccessWarnings a;
 MapSurfaceContext surface={0};
 MapBuildingUndo undo;
 uint32_t answer=0;
 w.enabled=PTR(const uint8_t,0xe38ec1);w.construction_enabled=PTR(const uint8_t,0xe38dda);
 w.editor_active=PTR(const uint32_t,0x605a3c);w.orientation=PTR(const uint32_t,0xbca2e0);
 w.time=PTR(const uint32_t,0xe92e0c);w.state=PTR(uint32_t,0xf53f34);
 w.redraw=PTR(uint32_t,0xe94e20);w.warnings=PTR(CityWarning,0xe94e28);
 supply.cities=PTR(const EmpireCityRecord,0x77de00);
 supply.route_limits=PTR(const EmpireTradeAmounts,0x77646c);
 supply.allowed_buildings=PTR(const int16_t,0x784ce0);
 supply.players=PTR(ScenarioPlayerRuntime,0xea1870);
 supply.current_player=PTR(const int32_t,0xeaac28);
 c.editor_active=w.editor_active;c.industry_active=PTR(const int32_t,0x78d64c);
 c.industry_total=PTR(const int32_t,0x78d6dc);c.building_totals=PTR(const int32_t,0x705af0);
 c.supply=&supply;c.objects=PTR(const EmpireObjectRecord,0x77f748);
 c.warnings=&w;c.definitions=PTR(const MonumentDefinition,0x5d19c8);
 c.goal_definition_ids=PTR(const int16_t,0x784de0);
 if(f->operation<19){entries[f->operation](&c,f->tool);return 0;}
 map.terrain=PTR(uint32_t,0xaf598c);map.origin=I32(0xbca2d8);
 map.width=I32(0xbca2d0);map.height=I32(0xbca2d4);
 road.grid_start=map.origin;road.terrain=map.terrain;road.building_ids=PTR(const int16_t,0xb4e6fc);
 road.buildings=PTR(const BuildingTypeRecord,0x7999d8);road.regions=PTR(const uint8_t,0xa76aec);
 road.ranks=PTR(const RoadNetworkRank,0xea5f1c+0x49d8u*(uint32_t)*supply.current_player);
 road.ring_offsets=PTR(const int32_t,0x5cc9e0);road.ring_xy=PTR(const int32_t,0x5cce98);
 road.result_x=I32(0xd3b4e4);road.result_y=I32(0xd3b4e0);
 a.editor_active=w.editor_active;a.warning_shown=w.redraw;a.problem_messages=PTR(const int32_t,0xe950d4);
 a.warnings=&w;a.roads=&road;a.map=&map;a.patterns=(const int32_t (*)[24])(uintptr_t)0x5cc9e0;
 undo.live=road.buildings;undo.backup=PTR(BuildingTypeRecord,0xba7888);
 undo.ids=PTR(int16_t,0xba746c);undo.count=PTR(uint32_t,0xbc95f0);undo.available=PTR(uint32_t,0xbc9694);
 switch(f->operation){
 case 19:ConstructionWarningRoadAccess(&a,f->tool,f->x,f->y,f->size);break;
 case 20:ConstructionWarningTower(&a,f->tool,f->x,f->y,f->size);break;
 case 21:surface.map=&map;surface.row_x_start=PTR(const int32_t,0xbc9f24);
 surface.row_x_end=PTR(const int32_t,0xbc9b94);surface.row_start_offset=PTR(const int32_t,0xbc9804);
 surface.building_ids=PTR(int16_t,0xb4e6fc);surface.image_ids=PTR(uint32_t,0xb7482c);
 MapRestoreFreeTileImages(&surface,PTR(const uint32_t,0xa1126c));break;
 case 22:ConstructionFerryLandingPlaced(PTR(uint32_t,0xbca310),PTR(const int32_t,0xbc9800),&w,&undo);break;
 case 23:answer=EmpireOurCitySellsResource(c.objects,(uint32_t)f->tool);break;
 case 24:answer=EmpireObjectCitySellsResource(c.objects,f->x,(uint32_t)f->tool);break;
 case 25:answer=(uint32_t)MapPatternHasMask4000(map.terrain,map.origin,f->x,f->y,a.patterns,f->size);break;
 default:__debugbreak();break;
 }
 *PTR(int32_t,0xd3b4e4)=road.result_x;*PTR(int32_t,0xd3b4e0)=road.result_y;
 return answer;
}
