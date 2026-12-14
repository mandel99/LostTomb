#include "rendering/MonumentSpotDraw.h"
#include "rendering/MonumentSceneData.h"
#include "monuments/Stages.h"
#include <string.h>

static int32_t AddI32(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}

static void DrawGroup(MonumentSpotGroupDrawContext *c,
    const MonumentWorkSpotBinding *bindings,int32_t count,
    int32_t originX,int32_t originY)
{
    for(int32_t i=0;i<count;++i) {
        int32_t x,y,image;
        MonumentSpotGetDrawInfo(c->draw,bindings[i].spot,
            &x,&y,&image);
        if(image!=0)c->operations->drawImage(c->operations->userData,image,
            AddI32(originX,x),AddI32(originY,y));
    }
}

/* Complete 22-entry one-callee C translation of Pharaoh.exe 0x0041FFF0. */
void SphinxDrawWorkSpots(MonumentSpotGroupDrawContext *c,
    int32_t x,int32_t y)
{DrawGroup(c,c->sphinx,22,x,y);}
/* Complete 13-entry one-callee C translation of Pharaoh.exe 0x00420050. */
void SunTempleDrawWorkSpots(MonumentSpotGroupDrawContext *c,
    int32_t x,int32_t y)
{DrawGroup(c,c->sunTemple,13,x,y);}
/* Complete 27-entry translation of Pharaoh.exe 0x004206F0. */
void LibraryDrawWorkSpots(MonumentSpotGroupDrawContext *c,
    int32_t x,int32_t y)
{
    const int32_t variant=(c->draw->mapOrientation/2)&1;
    if(variant!=LibrarySpotTableVariant(
            *c->libraryPositionVariant)) {
        MonumentSceneLibraryPositionsSetVariant(
            variant,c->libraryPositionVariant);
    }
    DrawGroup(c,c->library,27,x,y);
}
/* Complete 56-entry one-callee C translation of Pharaoh.exe 0x00420A30. */
void AbuSimbelDrawWorkSpots(MonumentSpotGroupDrawContext *c,
    int32_t x,int32_t y)
{DrawGroup(c,c->abuSimbel,56,x,y);}
/* Complete 27-entry one-callee C translation of Pharaoh.exe 0x00420D60. */
void CaesareumDrawWorkSpots(MonumentSpotGroupDrawContext *c,
    int32_t x,int32_t y)
{DrawGroup(c,c->caesareum,27,x,y);}
/* Complete 15-entry one-callee C translation of Pharaoh.exe 0x00421060. */
void LighthouseDrawWorkSpots(MonumentSpotGroupDrawContext *c,
    int32_t x,int32_t y)
{DrawGroup(c,c->lighthouse,15,x,y);}

/* Complete three-entry typed C translation of Pharaoh.exe 0x00421920. */
void RoyalTombDrawWorkSpots(MonumentSpotGroupDrawContext *c,
    int32_t x,int32_t y,int32_t buildingId)
{
    const BuildingTypeRecord *const b=&c->buildings[buildingId];
    const int32_t table=c->royalTombSpotTable(c->operations->userData,
        b->royalTombChamberKind);
    if(table<0)return;
    const MonumentWorkSpotBinding *const bindings=
        &c->royalTomb[table*3];
    for(int32_t i=0;i<3;++i) {
        int32_t stage,dx,dy,image;
        memcpy(&stage,bindings[i].reserved00,sizeof(stage));
        if(b->royalTombProgress!=stage)continue;
        MonumentSpotGetDrawInfoForDirection(c->draw,
            bindings[i].spot,&dx,&dy,&image,(int32_t)b->royalTombView);
        if(image!=0)c->operations->drawImage(c->operations->userData,image,
            AddI32(x,dx),AddI32(y,dy));
    }
}
