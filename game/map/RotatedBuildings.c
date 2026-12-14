#include "map/RotatedBuildings.h"
#include "building/BuildingTypeIds.h"
#include "map/SurfaceQueries.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(BuildingImageProperty)==20 &&
    offsetof(BuildingImageProperty,imageGroup)==8 &&
    offsetof(BuildingTypeRecord,venueGridOffset)==0xd0 &&
    offsetof(BuildingTypeRecord,venueOrientation)==0xd4 &&
    offsetof(BuildingTypeRecord,venueHasPlaza)==0xd8,
    "native rotated building inputs");

static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Image(RotatedBuildingContext *c,int32_t group)
{return (int32_t)c->surface->groups[group].firstImage;}
static BuildingTypeRecord *Building(RotatedBuildingContext *c,int32_t id)
{return &c->surface->buildings[id];}

static void Square(RotatedBuildingContext *c,int32_t id,
    BuildingTypeRecord *b,int32_t sprite,uint32_t terrain)
{
    const uint8_t size=b->size;
    MapPlaceSurfaceSquare(c->surface,(uint16_t)id,b->x,b->y,
        size,size,(uint32_t)sprite,terrain);
}

static int32_t RelativeDirection(RotatedBuildingContext *c,
    const BuildingTypeRecord *b)
{
    int32_t d=Sub(b->reservedAa[0],*c->surface->orientation/2);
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
    BuildingTypeRecord *b,int32_t kind)
{
    const uint8_t packed=b->reservedAa[0];
    const int32_t variant=packed>>4;
    int32_t d=Sub(Sub(packed&15,*c->surface->orientation/2),1),result;
    if (d<0) d=Add(d,4);
    if (variant<2) result=Add(Image(c,c->properties[kind].imageGroup),variant*4);
    else result=Add(Image(c,b->size==1?747:b->size==2?746:745),variant*4-8);
    Square(c,id,b,Add(result,d),8);
}

static void WaterBuilding(RotatedBuildingContext *c,int32_t id,
    BuildingTypeRecord *b,int32_t kind)
{
    const int32_t d=RelativeDirection(c,b);
    uint32_t sprite;
    if (kind==DockUp) sprite=(uint32_t)Add(Image(c,524),d);
    else {
        const uint8_t changed=MapSweepHasPassed(*c->surface->sweepCountdown,
            *c->surface->sweepStart,b->x);
        int32_t group;
        switch (kind) {
        case 74:group=changed?723:523;break;
        case 76:group=changed?727:515;break;
        case 181:group=changed?725:514;break;
        case 182:group=changed?724:525;break;
        case 75:group=changed?729:546;break;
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
    BuildingTypeRecord *b,int32_t kind)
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
        BuildingTypeRecord *const b=Building(c,id);
        if (b->state==BuildingStateUnused) continue;
        const int32_t kind=b->buildingType;
        if (kind>=140 && kind<=149) {
            Square(c,id,b,Image(c,c->properties[kind].imageGroup),8);continue;
        }
        if (kind>=41 && kind<=43) {Statue(c,id,b,kind);continue;}
        int32_t result,index=-1;
        switch (kind) {
        case 58:case 200:case 170:case 201:case 56:break;
        case 171:case 202:ops->gatehouse(ops->gatehouseUserData!=NULL?
            ops->gatehouseUserData:ops->userData,id);break;
        case 210:Square(c,id,b,SphinxImage(c,b->subtype),8);break;
        case 74:case 76:case 181:case 182:case 75:case 192:case 136:
            WaterBuilding(c,id,b,kind);break;
        case 90:
            MapUpdateWaterLiftImage(c->surface,c->waterFootprint,c->waterLift,id);break;
        case 30:case 31:case 33:case 209:Venue(c,id,b,kind);break;
        case 65:case 66:case 67:case 68:case 69:
            ops->templeComplex(ops->templeComplexUserData!=NULL?
                ops->templeComplexUserData:ops->userData,id,0);break;
        case 213:ops->sunTemple(ops->sunTempleUserData!=NULL?
            ops->sunTempleUserData:ops->userData,id);break;
        case 215:Square(c,id,b,Image(c,497),0x48);break;
        case 218:case 219:case 220:
            result=Add(Image(c,kind==MortuaryTemple?760:kind==Causeway?761:762),
                kind==ValleyTemple?*c->surface->orientation/2:(*c->surface->orientation/2)&1);
            if (result!=0) Square(c,id,b,result,8);
            break;
        case 222:ops->mausoleum(ops->mausoleumUserData!=NULL?
            ops->mausoleumUserData:ops->userData,id);break;
        case 225:index=RotatedLibrary;break;
        case 227:index=RotatedCaesareum;break;
        case 228:index=RotatedLighthouse;break;
        case 230:index=RotatedAbuSimbel;break;
        case 229:index=RotatedSmallTomb;break;
        case 234:index=RotatedMediumTomb;break;
        case 235:index=RotatedLargeTomb;break;
        case 236:index=RotatedGrandTomb;break;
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
