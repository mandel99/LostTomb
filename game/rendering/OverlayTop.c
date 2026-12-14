#include "rendering/OverlayTop.h"
#include "rendering/OverlayIds.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "rendering/UpperSpriteDraw.h"
#include "runtime/PlatformMeasureSpeed.h"
#include "commerce/ResourceIds.h"
static int32_t WrapAdd(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t WrapSub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int16_t AnimationFrames(OverlayTopContext *c,int32_t image){return SpriteImageRecord(c->top->draw->images,*c->top->draw->imageCount,image)->animationFrames;}
static void DrawImageTop(OverlayTopContext *c,int32_t image,int32_t x,int32_t y){ImageDrawContext *d=c->top->draw;const UpperSpriteDrawContext top={d->images,d->imagePixels,*d->imageCount,d->clip,d->surfacePixels,d->pitchBytes,*d->tint,&d->state->source.pixels};(void)ImageDrawIsometricTop(&top,image,x,y);}
static int32_t FootprintOffset(OverlayTopContext *c,int32_t size,int32_t *dx,int32_t *dy){
 const CityGroundScan *s=c->top->ground->scan;
 if((uint32_t)size>5u)return 0;
 if(size==0){*dx=0;*dy=0;return 1;}
 if(size<5){*dx=(int32_t)(s->tileX[4-size]+(uint32_t)size);*dy=(int32_t)s->tileY[4-size];return 1;}
 *dx=(int32_t)(s->tileX[0]+s->tileX[3]+5u);*dy=(int32_t)(s->tileY[0]+s->tileY[3]);return 1;
}
static void DrawStorageRoof(OverlayTopContext *c,int32_t image,int32_t x,int32_t y){(void)ImageDraw(c->top->draw,image,WrapAdd(x,-4),WrapAdd(y,-42));}
enum OverlayTopWalk {
    TopRowsBefore = 8,
    TopRowsExtra = 18,
    TopColsBefore = 4,
    TopColsExtra = 6,
    TopHalfTilesAbove = 9,
    TopTileGapX = 2,
    TopNoHighlight = 9999,
};

enum OverlayTopTile {
    TopSizeMask = 0xF,
    TombGroundRaisedFirst = 48,
    TombGroundRaisedEnd = 72,
    TombGroundRaise = 150,
    VenueTopTerrain = 0x40u | 0x20u,
};

static int32_t RowStartX(OverlayTopContext *c,int32_t odd)
{
 uint32_t x=c->top->ground->scan->startX;
 if(odd)x-=c->top->ground->scan->tileX[3]+1u;
 return (int32_t)(x-(2u+c->top->ground->scan->tileX[2])*4u);
}

static int32_t IsTomb(OverlayTopContext *c,int32_t type)
{
    (void)c;
    return type == SmallRoyalTomb || type == MediumRoyalTomb || type == LargeRoyalTomb || type == GrandRoyalTomb ||
        type == AbuSimbel;
}

static int32_t IsVenue(OverlayTopContext *c,int32_t type)
{
    (void)c;
    return type == Pavilion || type == Bandstand || type == Booth;
}

static int32_t DrawRaisedTombGround(OverlayTopContext *c,int32_t x, int32_t y)
{
    (*c->top->ground->currentImage) = c->top->ground->images[c->top->ground->scan->tile];
    if ((*c->top->ground->currentImage) < SpriteGroupFirstImage(c->top->animations->groups,743) + TombGroundRaisedFirst || (*c->top->ground->currentImage) >= SpriteGroupFirstImage(c->top->animations->groups,743) + TombGroundRaisedEnd) {
        return 0;
    }
    ImageDraw(c->top->draw,(*c->top->ground->currentImage), x, WrapSub(y,TombGroundRaise));
    DrawImageTop(c,(*c->top->ground->currentImage), x, WrapSub(y,TombGroundRaise));
    return 1;
}

static void DrawTopBySize(OverlayTopContext *c,int32_t x, int32_t y, int32_t largerAtTile)
{
    int32_t dx;
    int32_t dy;
    if (FootprintOffset(c,c->top->ground->footprints[c->top->ground->scan->tile] & TopSizeMask, &dx, &dy)) {
        DrawImageTop(c,(*c->top->ground->currentImage), WrapAdd(x,dx),WrapSub(y,dy));
    } else if (largerAtTile) {
        DrawImageTop(c,(*c->top->ground->currentImage), x, y);
    }
}

static void DrawWalkers(OverlayTopContext *c,int32_t oddRow, int32_t y)
{
    int32_t x = RowStartX(c,oddRow);
    int32_t row = c->top->ground->scan->row;
    int32_t col = c->top->ground->scan->cameraColumn - TopColsBefore;
    for (int32_t colNumber = 0; colNumber <= (int32_t)(c->top->ground->scan->visibleColumns + TopColsExtra); colNumber++) {
        if (col >= 0 && col < 231) {
            c->top->ground->scan->tile = c->top->ground->cells[(row * 231) + col];
            if (c->top->ground->scan->tile < 268369920) {
                int32_t walkerId = c->top->ground->walkerIds[c->top->ground->scan->tile];
                c->top->ground->scan->column = col;
                while (walkerId > 0) {
                    const WalkerRecord *f = (&c->top->ground->walkers[walkerId]);
                    if (f->isGhost == 0 && f->monumentWalkMode == 0) {
                        c->top->operations->drawWalker(c->top->operations->userData,walkerId, x, y, TopNoHighlight);
                        col = c->top->ground->scan->column;
                        row = c->top->ground->scan->row;
                    }
                    walkerId = f->nextWalkerIdOnSameTile;
                }
            }
        }
        col++;
        x = (int32_t)((uint32_t)x + TopTileGapX + c->top->ground->scan->tileX[2]);
    }
}

static void DrawOverlayColumn(OverlayTopContext *c,int32_t building,int32_t x,int32_t y)
{
 const uint32_t mode=*c->top->ground->overlay;
 if(mode==OverlayWaterCrossings){ActorWalkingNoOperation();return;}
 switch(mode){
 case OverlayReligion:case OverlayFire:case OverlayDamage:case OverlayCrime:case OverlayEntertainment:case OverlayJuggler:case OverlayMusician:case OverlayDancer:case OverlaySenetPlayers:case OverlayZookeepers:
 case OverlayEducation:case OverlayScribalSchools:case OverlayLibrary:case OverlayDentist:case OverlayPhysician:case OverlayApothecary:case OverlayMortuary:case OverlayTaxIncome:case OverlayBazaarAccess:
 case OverlayLabor:case OverlayProblems:case OverlayDisease:case OverlayInfectedHousing:case OverlayWater:case OverlayMalaria:case OverlayMagistrate:
  c->operations->drawColumn(c->operations->userData,mode,building,x,y);break;
 default:break;
 }
}

static int32_t TopShownWithoutBuilding(OverlayTopContext *c,uint32_t terrain)
{
    return (terrain & TerrainFlagMonumentFloor) == 0 && ((terrain & TerrainFlagGroundwater) == 0 || (*c->top->ground->overlay) != OverlayWater) &&
        ((terrain & TerrainMaskAnyWall) == 0 || (*c->top->ground->overlay) == OverlayCityDefenses);
}

static void DrawBuildingTop(OverlayTopContext *c,int32_t tomb, int32_t x, int32_t y)
{
    if ((c->top->ground->propertyFlags[c->top->ground->scan->tile] & 64) == 0) {
        return;
    }
    if ((*c->top->ground->overlay) == OverlayWater && !tomb) {
        c->operations->drawWaterTop(c->operations->userData,x, y);
    }
    if (DrawRaisedTombGround(c,x, y)) {
        return;
    }
    if ((*c->top->ground->overlay) == OverlayHideCliffs || (*c->top->ground->alternateOverlay) != 0) {
        c->operations->drawTombTop(c->operations->userData,x, y);
        return;
    }
    if ((*c->top->ground->overlay) == OverlayNative) {
        return;
    }
    int32_t BuildingId = c->top->ground->buildingIds[c->top->ground->scan->tile];
    uint32_t terrain = c->top->ground->terrain[c->top->ground->scan->tile];
    const BuildingRecord *b = (&c->top->ground->buildings[BuildingId]);
    if (IsTomb(c,b->buildingType)) {
        DrawTopBySize(c,x, y, 0);
        return;
    }
    if ((terrain & TerrainFlagBuilding) == 0) {
        if (TopShownWithoutBuilding(c,terrain)) {
            DrawTopBySize(c,x, y, 0);
        }
        return;
    }
    if (BuildingId == 0) {
        return;
    }
    if (c->operations->showsBuilding(c->operations->userData,BuildingId) == 0) {
        int32_t type = b->buildingType;
        if (!IsVenue(c,type) || (c->top->ground->terrain[c->top->ground->scan->tile] & VenueTopTerrain) == 0) {
            if (type != FestivalSquare) {
                DrawOverlayColumn(c,BuildingId, x, y);
            }
            return;
        }
    }
    (*c->top->ground->currentImage) = c->top->ground->images[c->top->ground->scan->tile];
    DrawTopBySize(c,x, y, 1);
}

static int32_t DrawOwnOverlayTile(OverlayTopContext *c,int32_t x,int32_t y)
{
 const uint32_t mode=*c->top->ground->overlay;
 static const int32_t resource[10]={Grain,Lettuce,Figs,Meat,Chickpeas,Pomegranates,Pottery,LuxuryGoods,Linen,Beer};
 static const int32_t slot[10]={0,2,5,1,3,4,9,11,10,8};
 if(mode==OverlayDesirability){c->operations->drawDesirabilityTop(c->operations->userData,x,y);DrawRaisedTombGround(c,x,y);return 1;}
 if(mode==OverlayFertility){c->operations->drawFertilityTop(c->operations->userData,x,y);return 1;}
 if(mode>=OverlayGrain && mode<=OverlayBeer){c->operations->drawResource(c->operations->userData,x,y,resource[mode-OverlayGrain],slot[mode-OverlayGrain]);return 1;}
 return 0;
}

static void DrawTops(OverlayTopContext *c,int32_t oddRow, int32_t y)
{
    int32_t x = RowStartX(c,oddRow);
    c->top->ground->scan->column = c->top->ground->scan->cameraColumn - TopColsBefore;
    for (int32_t col = 0; col <= (int32_t)(c->top->ground->scan->visibleColumns + TopColsExtra); col++, x = (int32_t)((uint32_t)x + TopTileGapX + c->top->ground->scan->tileX[2]), c->top->ground->scan->column++) {
        if (c->top->ground->scan->column < 0 || c->top->ground->scan->column >= 231) {
            continue;
        }
        c->top->ground->scan->tile = c->top->ground->cells[(c->top->ground->scan->row * 231) + c->top->ground->scan->column];
        if (c->top->ground->scan->tile >= 268369920) {
            continue;
        }
        int32_t tomb = IsTomb(c,(&c->top->ground->buildings[c->top->ground->buildingIds[c->top->ground->scan->tile]])->buildingType);
        if ((c->top->ground->terrain[c->top->ground->scan->tile] & (TerrainFlagWater | TerrainFlagRoad)) == (TerrainFlagWater | TerrainFlagRoad) && c->top->sprites[c->top->ground->scan->tile] != 0) {
            ImageDraw(c->top->draw,(c->top->sprites[c->top->ground->scan->tile] - 1) + SpriteGroupFirstImage(c->top->animations->groups,560), x, (int32_t)((uint32_t)y-c->top->ground->scan->tileY[2]));
            continue;
        }
        if (!tomb && DrawOwnOverlayTile(c,x, y)) {
            continue;
        }
        DrawBuildingTop(c,tomb, x, y);
    }
}

static void DrawAnimation(OverlayTopContext *c,int32_t BuildingId, int32_t imageId, int32_t x, int32_t y)
{
    const BuildingRecord *b = (&c->top->ground->buildings[BuildingId]);
    if (b->buildingType == Granary || b->buildingType == GranaryUp) {
        c->top->operations->drawGranaryStores(c->top->operations->userData,BuildingId, c->top->ground->scan->tile, x, y);
        return;
    }
    int32_t frame = c->top->operations->animationOffset(c->top->operations->userData,imageId, c->top->ground->scan->tile);
    if (frame <= 0) {
        return;
    }
    int16_t frames = AnimationFrames(c,imageId < (*c->top->draw->imageCount) ? imageId : 0);
    if (frames < frame) {
        frame = frames;
    }
    int32_t size = c->top->ground->footprints[c->top->ground->scan->tile] & TopSizeMask;
    if (c->top->operations->isFloodplainFarm(c->top->operations->userData,BuildingId) == 0) {
        CityTopDrawTypeAnimation(c->top,imageId,(uint32_t)frame,BuildingId,(uint32_t)size,x,y);
    }
}

static void DrawAnimations(OverlayTopContext *c,int32_t oddRow, int32_t y)
{
    int32_t x = RowStartX(c,oddRow);
    c->top->ground->scan->column = c->top->ground->scan->cameraColumn - TopColsBefore;
    for (int32_t col = 0; col <= (int32_t)(c->top->ground->scan->visibleColumns + TopColsExtra); col++, x = (int32_t)((uint32_t)x + TopTileGapX + c->top->ground->scan->tileX[2]), c->top->ground->scan->column++) {
        if (c->top->ground->scan->column < 0 || c->top->ground->scan->column >= 231) {
            continue;
        }
        c->top->ground->scan->tile = c->top->ground->cells[(c->top->ground->scan->row * 231) + c->top->ground->scan->column];
        if (c->top->ground->scan->tile >= 268369920) {
            continue;
        }
        int32_t BuildingId = c->top->ground->buildingIds[c->top->ground->scan->tile];
        int32_t shown = BuildingId != 0 && c->operations->showsBuilding(c->operations->userData,BuildingId) != 0;
        int32_t imageId = c->top->ground->images[c->top->ground->scan->tile];
        if (AnimationFrames(c,imageId < (*c->top->draw->imageCount) ? imageId : 0) == 0 || !shown) {
            continue;
        }
        uint8_t edge = c->top->ground->propertyFlags[c->top->ground->scan->tile];
        int32_t type = (&c->top->ground->buildings[BuildingId])->buildingType;
        if (type == StorageYard || type == StorageYardUp) {
            DrawStorageRoof(c,SpriteGroupFirstImage(c->top->animations->groups,351) + 17, x, y);
        }
        if ((edge & 64) != 0) {
            DrawAnimation(c,BuildingId, imageId, x, y);
            c->top->operations->drawBuildingDetails(c->top->operations->userData,BuildingId, x, y);
        }
    }
}

void CityDrawOverlayTop(OverlayTopContext *c)
{
    int32_t y = c->top->ground->scan->startY - (c->top->ground->scan->tileY[3] * TopHalfTilesAbove);
    int32_t oddRow = 0;
    c->top->ground->scan->row = c->top->ground->scan->cameraRow - TopRowsBefore;
    for (int32_t row = 0; row < (int32_t)(c->top->ground->scan->visibleRows + TopRowsExtra); row++) {
        if ((int32_t)c->top->ground->scan->row >= 0 && (int32_t)c->top->ground->scan->row < 457) {
            DrawWalkers(c,oddRow, y);
            DrawTops(c,oddRow, y);
            DrawAnimations(c,oddRow, y);
        }
        oddRow = !oddRow;
        y = (int32_t)((uint32_t)y+c->top->ground->scan->tileY[3]);
        c->top->ground->scan->row++;
    }
}
static void OverlayStep(void *data){CityDrawOverlayTop(data);}
void CityRenderBindOverlayTop(CityRenderOperations *ops,OverlayTopContext *c){ops->drawOverlayTop=OverlayStep;ops->passUserData[CityPassOverlayTop]=c;}
