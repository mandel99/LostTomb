#include "map/TerrainFlags.h"
#include "map/RotatedBuildings.h"
#include "building/BuildingTypeIds.h"
#include "map/SurfaceQueries.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "core/OriginalBugFixes.h"

_Static_assert(offsetof(BuildingRecord,venueGridOffset)==0xd0 &&
    offsetof(BuildingRecord,venueOrientation)==0xd4 &&
    offsetof(BuildingRecord,venueHasPlaza)==0xd8,
    "native rotated building inputs");

static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Image(RotatedBuildingContext *c,int32_t group)
{return (int32_t)c->surface->groups[group].firstImage;}
static BuildingRecord *Building(RotatedBuildingContext *c,int32_t id)
{return &c->surface->buildings[id];}

static void Square(RotatedBuildingContext *c,int32_t id,
    BuildingRecord *b,int32_t sprite,uint32_t terrain)
{
    const uint8_t size=b->size;
    MapPlaceSurfaceSquare(c->surface,(uint16_t)id,b->x,b->y,
        size,size,(uint32_t)sprite,terrain);
}

static int32_t RelativeDirection(RotatedBuildingContext *c,
    const BuildingRecord *b)
{
    int32_t d=Sub(b->orientation,*c->surface->orientation/2);
    if (d<0) d=Add(d,4);
    return d;
}

static int32_t SphinxImage(RotatedBuildingContext *c,int32_t subtype)
{
    const int32_t view=*c->surface->orientation;
    const int32_t a=view==0 || view==6?564:566;
    const int32_t b=view==0 || view==6?566:564;
    int32_t result=Image(c,subtype==0 || subtype==3?a:
        subtype==1 || subtype==4?565:b);
    if (view==0 || view==4) result=Add(result,1);
    return result;
}

static void Statue(RotatedBuildingContext *c,int32_t id,
    BuildingRecord *b,int32_t kind)
{
    const uint8_t packed=b->orientation;
    const int32_t variant=packed>>4;
    int32_t d=Sub(Sub(packed&15,*c->surface->orientation/2),1),result;
    if (d<0) d=Add(d,4);
    if (variant<2) result=Add(Image(c,c->properties[kind].imageGroup),variant*4);
    else result=Add(Image(c,b->size==1?747:b->size==2?746:745),variant*4-8);
    Square(c,id,b,Add(result,d),TerrainFlagBuilding);
}

static void WaterBuilding(RotatedBuildingContext *c,int32_t id,
    BuildingRecord *b,int32_t kind)
{
    const int32_t d=RelativeDirection(c,b);
    uint32_t sprite;
    if (kind==DockUp) sprite=(uint32_t)Add(Image(c,524),d);
    else {
        const uint8_t changed=MapSweepHasPassed(*c->surface->sweepCountdown,
            *c->surface->sweepStart,b->x);
        int32_t group;
        switch (kind) {
        case Shipwright:group=changed?723:523;break;
        case FishingWharf:group=changed?727:515;break;
        case TransportWharf:group=changed?725:514;break;
        case WarshipWharf:group=changed?724:525;break;
        case Dock:group=changed?729:546;break;
        default:group=changed?728:520;break;
        }
        sprite=(uint32_t)Add(Image(c,group),d);
    }
    MapBindWaterFootprint(c->waterFootprint,c->surface);
    if (kind==FishingWharf || kind==TransportWharf || kind==FerryLanding)
        MapBuildingTilesAddWaterSize2(c->waterFootprint,(int16_t)id,b->x,b->y,sprite);
    else MapBuildingTilesAddWaterSize3(c->waterFootprint,(int16_t)id,b->x,b->y,sprite);
}

static void Venue(RotatedBuildingContext *c,int32_t id,
    BuildingRecord *b,int32_t kind)
{
    if (kind==Bandstand) {
        const int32_t next=b->nextPartBuildingId;
        if (Building(c,next)->buildingType==Bandstand)
            c->operations->bandstandAdjacent(c->operations->bandstandUserData!=NULL?
                c->operations->bandstandUserData:c->operations->userData,id,b->x,b->y);
    }
    if (BuildingFollowLink(c->surface->buildings,id)==id && b->venueHasPlaza!=0) {
        MapBindVenueTiles(c->venue,c->surface);
        MapAddVenuePlazaTiles(c->venue,b->venueGridOffset,kind,(uint16_t)id);
    }
}

/* Complete native004EE560: scans all3999 non-sentinel records, independently
 * of highestId, and reloads the variant/style after the child. */
void PyramidsUpdateAllImages(RotatedBuildingContext *c)
{
    uint32_t id=1;
    do {
        if (Building(c,(int32_t)id)->state!=0 && Building(c,(int32_t)id)->buildingType==Pyramid) {
            c->operations->pyramid(c->operations->pyramidUserData!=NULL?
                c->operations->pyramidUserData:c->operations->userData,(int32_t)id);
            const uint8_t variant=Building(c,(int32_t)id)->pyramidSizeVariant;
            const int32_t count=*c->pyramidStyle==5?
                c->mastabaPartCounts[variant]:c->pyramidPartCounts[variant];
            id=id-1u+(uint32_t)count;
        }
        ++id;
    } while ((int32_t)id<4000);
}

/* Reused Rotation54 C; complete native0046D840 controller. */
void MapRefreshRotatedBuildingImages(RotatedBuildingContext *c)
{
    const RotatedBuildingOperations *const ops=c->operations;
    for (int32_t id=1;id<=*c->highestId;++id) {
        BuildingRecord *const b=Building(c,id);
        if (b->state==BuildingStateUnused) continue;
        /* Fix of an original game bug: the original also drew a Rubble
         * record again, on a load and on a map rotation, although the
         * collapse had cleared its tiles. */
        if (OriginalBugFixes && b->state==BuildingStateRubble) continue;
        const int32_t kind=b->buildingType;
        if (kind>=ShrineOsiris && kind<=ShrineGod9) {
            Square(c,id,b,Image(c,c->properties[kind].imageGroup),TerrainFlagBuilding);continue;
        }
        if (kind>=SmallStatue && kind<=LargeStatue) {Statue(c,id,b,kind);continue;}
        int32_t result,index=-1;
        switch (kind) {
        case MudGatehouse:case MudGatehouseUp:case BrickGatehouse:case BrickGatehouseUp:case TriumphalArch:break;
        case Gatehouse:case GatehouseUp:ops->gatehouse(ops->gatehouseUserData!=NULL?
            ops->gatehouseUserData:ops->userData,id);break;
        case Sphinx:Square(c,id,b,SphinxImage(c,b->subtype),TerrainFlagBuilding);break;
        case Shipwright:case FishingWharf:case TransportWharf:case WarshipWharf:case Dock:case DockUp:case FerryLanding:
            WaterBuilding(c,id,b,kind);break;
        case WaterLift:
            MapUpdateWaterLiftImage(c->surface,c->waterFootprint,c->waterLift,id);break;
        case Bandstand:case Booth:case Pavilion:case FestivalSquare:Venue(c,id,b,kind);break;
        case TempleComplexOsiris:case TempleComplexRa:case TempleComplexPtah:case TempleComplexSeth:case TempleComplexBast:
            ops->templeComplex(ops->templeComplexUserData!=NULL?
                ops->templeComplexUserData:ops->userData,id,0);break;
        case SunTemple:ops->sunTemple(ops->sunTempleUserData!=NULL?
            ops->sunTempleUserData:ops->userData,id);break;
        case PyramidEntryTile:Square(c,id,b,Image(c,497),TerrainFlagBuilding|TerrainFlagRoad);break;
        case MortuaryTemple:case Causeway:case ValleyTemple:
            result=Add(Image(c,kind==MortuaryTemple?760:kind==Causeway?761:762),
                kind==ValleyTemple?*c->surface->orientation/2:(*c->surface->orientation/2)&1);
            if (result!=0) Square(c,id,b,result,TerrainFlagBuilding);
            break;
        case Mausoleum:ops->mausoleum(ops->mausoleumUserData!=NULL?
            ops->mausoleumUserData:ops->userData,id);break;
        case AlexandriaLibrary:index=RotatedLibrary;break;
        case Caesareum:index=RotatedCaesareum;break;
        case Lighthouse:index=RotatedLighthouse;break;
        case AbuSimbel:index=RotatedAbuSimbel;break;
        case SmallRoyalTomb:index=RotatedSmallTomb;break;
        case MediumRoyalTomb:index=RotatedMediumTomb;break;
        case LargeRoyalTomb:index=RotatedLargeTomb;break;
        case GrandRoyalTomb:index=RotatedGrandTomb;break;
        }
        if (index>=0) ops->monument[index].draw(ops->monument[index].userData,id);
    }
    PyramidsUpdateAllImages(c);
}

static void RefreshRotated(void *context)
{MapRefreshRotatedBuildingImages(context);}
void SavedGameBindRotatedBuildingsStep(
    SavedGameInitializeOperations *ops,RotatedBuildingContext *c)
{
    ops->step[InitRotatedBuildings]=
        (SavedGameStepBinding){c,RefreshRotated};
}
