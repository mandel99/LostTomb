#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "monuments/ImageUpdates.h"
#include "rendering/OverlayIds.h"
#include <stddef.h>

_Static_assert(sizeof(MonumentImagePart)==52 &&
    sizeof(SunTemplePartDefinition)==52 &&
    offsetof(SunTemplePartDefinition,size)==0 &&
    offsetof(MonumentImagePart,size)==8 &&
    offsetof(MonumentImagePart,kind)==12 &&
    offsetof(BuildingRecord,monumentStage)==0x58 &&
    offsetof(BuildingRecord,royalTombChamberKind)==0x68 &&
    offsetof(BuildingRecord,royalTombView)==0x90,
    "native monument image records");

static uint32_t Group(const MonumentImageContext *c,int32_t id)
{return c->surface->groups[id].firstImage;}
static uint32_t TileOrigin(const MonumentImageContext *c,
    const BuildingRecord *b)
{
    return (uint32_t)c->surface->map->origin+
        (uint32_t)(int32_t)b->y*228u+(uint32_t)(int32_t)b->x;
}
static uint32_t TileDelta(const MonumentImageContext *c,uint32_t row,uint32_t column)
{return (uint32_t)c->surface->footprints[row][column].gridOffset;}
static void Square(MonumentImageContext *c,int32_t id,
    const BuildingRecord *b,int32_t size,uint32_t image,uint32_t terrain)
{MapPlaceSurfaceSquare(c->surface,(uint16_t)id,b->x,b->y,size,size,image,terrain);}

/* Complete native004017A0; reused PartHelpers C with an explicit query owner. */
void MonumentUpdateImageParts(MonumentImageContext *c,int32_t id)
{
    uint32_t flags;
    const uint32_t image=c->queryImage(c->queryUserData?c->queryUserData:c->userData,id,&flags);
    const BuildingRecord *const b=&c->surface->buildings[id];
    Square(c,id,b,c->parts[b->subtype].size,image,TerrainFlagBuilding);
}

/* Complete native004E69C0; reused MonumentMap C. */
void LighthouseUpdateMap(MonumentImageContext *c,int32_t id)
{
    uint32_t flags;
    const uint32_t image=c->queryImage(c->queryUserData?c->queryUserData:c->userData,id,&flags);
    MapSurfaceContext *const s=c->surface;
    const BuildingRecord *const b=&s->buildings[id];
    const MonumentImagePart *const part=&c->parts[b->subtype];
    if (part->kind!=1) {Square(c,id,b,part->size,image,TerrainFlagBuilding);return;}
    const uint32_t tile=TileOrigin(c,b),terrain=s->map->terrain[tile];
    s->buildingIds[tile]=(int16_t)id;
    s->map->terrain[tile]=terrain|TerrainFlagMonumentSite;
}

static int32_t LibraryCorner(int32_t part,uint32_t row,uint32_t column)
{
    switch (part) {
    case 13:return column==0 && row>=2;
    case 14:return column>=2 && row>=2;
    case 15:return column==0 && row==0;
    case 16:return column>=2 && row==0;
    default:return 1;
    }
}

/* Complete native0040DCA0; origin is live per cell, stage per row. */
void LibraryUpdateMap(MonumentImageContext *c,int32_t id)
{
    uint32_t flags;
    const uint32_t image=c->queryImage(c->queryUserData?c->queryUserData:c->userData,id,&flags);
    MapSurfaceContext *const s=c->surface;
    const BuildingRecord *const b=&s->buildings[id];
    const int32_t index=b->subtype,root=(int32_t)((uint32_t)id-(uint32_t)index);
    const int32_t size=c->parts[index].size;
    if ((flags&1u)==0) {Square(c,id,b,size,image,TerrainFlagBuilding);return;}
    *s->currentTile=TileOrigin(c,b);
    for (int32_t row=0;row<size;++row) {
        const int32_t stage=s->buildings[root].monumentStage;
        for (int32_t column=0;column<size;++column) {
            const uint32_t tile=*s->currentTile+TileDelta(c,(uint32_t)row,(uint32_t)column);
            if (stage<3) s->map->terrain[tile]|=TerrainFlagMonumentSite;
            else s->map->terrain[tile]=TerrainFlagBuilding;
            s->propertyFlags[tile]&=0xe0;
            s->edgeFlags[tile]|=0x40;
            s->buildingIds[tile]=(int16_t)id;
            if ((flags&2u)!=0 && image==Group(c,ImageGroupLibraryGroundDug) &&
                !LibraryCorner(index,(uint32_t)row,(uint32_t)column)) continue;
            if (image!=0) s->imageIds[tile]=image==Group(c,ImageGroupMonumentGround)?
                image+(s->random[tile]&7u):image;
        }
    }
}

/* Complete native00541920; reused SunTemple image controller. */
void SunTempleUpdateMap(MonumentImageContext *c,int32_t id)
{
    uint32_t flags;
    const uint32_t image=c->queryImage(c->queryUserData?c->queryUserData:c->userData,id,&flags);
    MapSurfaceContext *const s=c->surface;
    const BuildingRecord *const b=&s->buildings[id];
    const int32_t size=c->sunParts[b->subtype].size;
    if ((flags&1u)==0) {
        Square(c,id,b,size,image,b->subtype==0?(uint32_t)TerrainFlagBuilding:(uint32_t)(TerrainFlagBuilding|TerrainFlagMonumentSite));return;
    }
    *s->currentTile=TileOrigin(c,b);
    for (int32_t row=0;row<size;++row) {
        for (int32_t column=0;column<size;++column) {
            const uint32_t tile=*s->currentTile+TileDelta(c,(uint32_t)row,(uint32_t)column);
            s->map->terrain[tile]|=TerrainFlagMonumentSite;
            s->buildingIds[tile]=(int16_t)id;
            s->propertyFlags[tile]&=0xe0;
            s->edgeFlags[tile]|=0x40;
            if (((flags&2u)==0 || ((column==0 || column==size-1) &&
                    (row==0 || row==size-1))) && image!=0)
                s->imageIds[tile]=image==Group(c,ImageGroupMonumentGround)?image+(s->random[tile]&7u):image;
        }
    }
}

static const uint8_t tombShapes[8][4][16]={
 {{2,1,7},{2,6,7},{2,0,6},{2,0,1}},
 {{6,0,1,2,6,7,8},{6,1,2,7,8,13,14},{6,6,7,8,12,13,14},{6,0,1,6,7,12,13}},
 {{3,0,1,2},{3,2,8,14},{3,12,13,14},{3,0,6,12}},
 {{3,2,8,14},{3,12,13,14},{3,0,6,12},{3,0,1,2}},
 {{10,3,4,9,10,15,16,21,22,27,28},{10,18,19,20,21,22,24,25,26,27,28},
  {10,0,6,12,18,24,1,7,13,19,25},{10,0,1,2,3,4,6,7,8,9,10}},
 {{15,0,1,2,3,4,6,7,8,9,10,12,13,14,15,16},{15,2,8,14,20,26,3,9,15,21,27,4,10,16,22,28},
  {15,12,13,14,15,16,18,19,20,21,22,24,25,26,27,28},{15,0,6,12,18,24,1,7,13,19,25,2,8,14,20,26}},
 {{2,0,14},{2,12,14},{2,2,14},{2,0,2}},
 {{10,0,1,2,3,4,6,7,8,9,10},{10,3,9,15,21,27,4,10,16,22,28},
  {10,18,19,20,21,22,24,25,26,27,28},{10,0,6,12,18,24,1,7,13,19,25}}
};

/* Complete native005468D0; reused BuildingManagerMonumentBindings C.
 * DWORD58 is the completed overlay for these building kinds. */
void RoyalTombUpdateMap(MonumentImageContext *c,int32_t id)
{
    MapSurfaceContext *const s=c->surface;
    const BuildingRecord *const b=&s->buildings[id];
    const int32_t root=(int32_t)((uint32_t)id-(uint32_t)(int32_t)b->subtype);
    if (b->subtype==0) *c->idle=c->workersIdle(c->idleUserData?c->idleUserData:c->userData,id);
    const uint32_t size=b->size;
    if (s->buildings[root].monumentStage==1 && *c->cityOverlay!=OverlayHideCliffs) {
        const uint32_t base=TileOrigin(c,b);
        if (b->subtype==*c->lastPart) {
            const uint32_t tile=base+TileDelta(c,0,0);
            s->propertyFlags[tile]&=0xe0;
            const uint32_t image=(s->random[tile]&7u)+Group(c,ImageGroupMonumentGround);
            s->edgeFlags[tile]|=0x40;s->imageIds[tile]=image;return;
        }
        for (uint32_t row=0;row<size;++row) for (uint32_t column=0;column<size;++column) {
            const uint32_t tile=base+TileDelta(c,row,column);
            c->rock->orientation=*s->orientation;
            const uint32_t image=(uint32_t)MapRoyalTombRockVariant(c->rock,tile);
            s->propertyFlags[tile]&=0xe0;
            const uint32_t result=image+Group(c,ImageGroupMonumentRock);
            s->edgeFlags[tile]|=0x40;s->imageIds[tile]=result;
        }
        return;
    }
    uint32_t flags;
    const uint32_t image=c->queryImage(c->queryUserData?c->queryUserData:c->userData,id,&flags);
    if ((flags&1u)!=0) {
        const uint32_t base=TileOrigin(c,b);
        for (uint32_t row=0;row<size;++row) for (uint32_t column=0;column<size;++column) {
            const uint32_t tile=base+TileDelta(c,row,column);
            s->map->terrain[tile]=TerrainFlagBuilding;s->buildingIds[tile]=(int16_t)id;
            s->propertyFlags[tile]&=0xe0;s->edgeFlags[tile]|=0x40;
            if (image!=0) s->imageIds[tile]=image==Group(c,ImageGroupMonumentGround)?image+(s->random[tile]&7u):image;
        }
        return;
    }
    Square(c,id,b,(int32_t)size,image,TerrainFlagMonumentFloor);
    const uint32_t base=TileOrigin(c,b);
    const int32_t shape=b->royalTombChamberKind;
    if (shape==27 || shape==28) {s->map->terrain[base+TileDelta(c,0,0)]=TerrainFlagBuilding;return;}
    int32_t pattern;
    switch (shape) {
    case 1:case 29:pattern=0;break;
    case 2:pattern=1;break;
    case 9:case 10:case 13:case 14:pattern=2;break;
    case 11:pattern=3;break;
    case 19:pattern=4;break;
    case 22:pattern=5;break;
    case 24:pattern=6;break;
    case 26:pattern=7;break;
    default:return;
    }
    const uint32_t view=b->royalTombView;
    if (view>3) return;
    const uint8_t *const row=tombShapes[pattern][view];
    for (uint32_t i=1;i<=row[0];++i) {
        const uint32_t index=row[i];
        s->map->terrain[base+TileDelta(c,index/6,index%6)]=TerrainFlagBuilding;
    }
}

static void DrawParts(void *c,int32_t id){MonumentUpdateImageParts(c,id);}
static void DrawLibrary(void *c,int32_t id){LibraryUpdateMap(c,id);}
static void DrawLighthouse(void *c,int32_t id){LighthouseUpdateMap(c,id);}
static void DrawSun(void *c,int32_t id){SunTempleUpdateMap(c,id);}
static void DrawTomb(void *c,int32_t id){RoyalTombUpdateMap(c,id);}
BuildingImageBinding MonumentImageBinding(
    enum MonumentImageMethod method,MonumentImageContext *context)
{
    static void (*const draw[5])(void *,int32_t)={DrawParts,DrawLibrary,DrawLighthouse,DrawSun,DrawTomb};
    return (BuildingImageBinding){context,draw[method]};
}

void RotatedBindMonumentImages(RotatedBuildingOperations *ops,
    MonumentImageContext *const contexts[RotatedMonumentCount])
{
    static const enum MonumentImageMethod methods[RotatedMonumentCount]={
        ImageLibrary,ImageParts,ImageLighthouse,
        ImageParts,ImageRoyalTomb,ImageRoyalTomb,
        ImageRoyalTomb,ImageRoyalTomb
    };
    for (uint32_t i=0;i<RotatedMonumentCount;++i)
        ops->monument[i]=MonumentImageBinding(methods[i],contexts[i]);
}

void RotatedBindSunTempleImage(RotatedBuildingOperations *ops,
    MonumentImageContext *context)
{
    ops->sunTemple=DrawSun;
    ops->sunTempleUserData=context;
}
