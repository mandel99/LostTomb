#include "monuments/PlacementPreviewLive.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include <string.h>
#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include "map/OrientationIds.h"

_Static_assert(offsetof(ProjectionRecord,preservedWord2)==8 &&
    offsetof(ProjectionRecord,differenceStep)==20 &&
    offsetof(ProjectionRecord,sumScale)==36,"native projection offsets");
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static int32_t PartX(const ProjectionRecord *r){return (int32_t)r->mapX;}
static int32_t PartY(const ProjectionRecord *r){return (int32_t)r->mapY;}
static int32_t PartSize(const ProjectionRecord *r){return (int32_t)r->preservedWord2;}
/* Native indexes the four per-orientation steps and scales by view (0..3). */
static int32_t OrientationStep(const ProjectionRecord *r,int32_t orientation){
    const uint32_t steps[4]={r->differenceStep,r->sumStep,r->reverseDifferenceStep,r->reverseSumStep};
    return (int32_t)steps[orientation];}
static int32_t OrientationScale(const ProjectionRecord *r,int32_t orientation){
    const uint32_t scales[4]={r->sumScale,r->reverseDifferenceScale,r->reverseSumScale,r->differenceScale};
    return (int32_t)scales[orientation];}
static void Project(const PlacementPreviewLive *c,int32_t x,int32_t y,int32_t *px,int32_t *py){
    CityViewTileToPixel(c->view,c->projection,&c->geometry->bounds,x,y,px,py);
}
static bool Outside(const PlacementPreviewLive *c,int32_t x,int32_t y){
    return MapGridSizeReachesOutside(c->geometry,x,y,3);
}
static void DrawMask(const PlacementPreviewLive *c,int32_t x,int32_t y,uint32_t mask){
    (void)ImageDrawMasked(c->draw,*c->maskImage,x,y,mask);
}
static int32_t BaseCell(const PlacementPreviewLive *c,const ProjectionRecord *r,int32_t bx,int32_t by){
    return Add(Add(*c->origin,Mul(Add(PartY(r),by),228)),Add(PartX(r),bx));
}
static void PreviewParts(const PlacementPreviewLive *c,void *object,const int32_t *specialPart,
    const ProjectionRecord *parts,int32_t count,const int32_t *indices){
    int32_t orientation=*c->orientation/2, height=*c->tileHeight, width=Add(*c->tileWidth,1);
    int32_t px,py;
    Project(c,*c->anchorX,*c->anchorY,&px,&py);
    int32_t relative=Sub(*c->anchor,*c->origin), bx=relative%228, by=relative/228;
    for(int32_t i=0;i<count;++i){
        const ProjectionRecord *r=parts+i;
        bool neighbor=false;
        if(specialPart && i==*specialPart){
            /* All four virtual calls are made, even after an accepted neighbor. */
            if(c->accept(object,c->terrain[BaseCell(c,r,bx,by)-228],i))neighbor=true;
            if(c->accept(object,c->terrain[BaseCell(c,r,bx,by)+228],i))neighbor=true;
            if(c->accept(object,c->terrain[BaseCell(c,r,bx,by)-1],i))neighbor=true;
            if(c->accept(object,c->terrain[BaseCell(c,r,bx,by)+1],i))neighbor=true;
        }
        int32_t x0=Add(PartX(r),bx), y0=Add(PartY(r),by);
        *c->scratchCell=Add(Add(*c->origin,Mul(y0,228)),x0);
        for(int32_t row=0;row<PartSize(r);++row){
            int32_t y=Add(y0,row);
            for(int32_t col=0;col<PartSize(r);++col){
                int32_t sx=Add(OrientationStep(r,orientation),px);
                int32_t sy=Add(Add(OrientationScale(r,orientation),*c->tileHeight),py);
                if(Outside(c,Add(Add(*c->mapX,col),x0),Add(y,*c->mapY)))continue;
                uint32_t terrain=c->terrain[Add(c->cellOffsets[row*6+col][0],*c->scratchCell)];
                bool accepted=c->accept(object,terrain,i)!=0;
                uint32_t mask=accepted && (!specialPart || i!=*specialPart || neighbor)?0x1fe3u:0xf863u;
                int32_t idx=0,n;
                switch(*c->orientation){
                case OrientationTop: idx=indices[row+col*6];break;
                case OrientationRight: n=PartSize(r);idx=indices[n-col+row*6-1];sx=Add(sx,Mul(n-1,width));sy=Sub(sy,Mul(n-1,height));break;
                case OrientationBottom: n=PartSize(r);idx=indices[n*7-col*6-row-7];sy=Sub(sy,Mul(Mul(n-1,height),2));break;
                case OrientationLeft: n=PartSize(r);idx=indices[col+(n-row-1)*6];sx=Sub(sx,Mul(n-1,width));sy=Sub(sy,Mul(n-1,height));break;
                default:break;
                }
                DrawMask(c,Add(c->pixelOffsets[idx][0],sx),Add(Sub(c->pixelOffsets[idx][1],*c->tileHeight),sy),mask);
            }
        }
    }
}
/* 004E5490 */
void MonumentPreviewPartsLive(const PlacementPreviewLive *c,void *object,
    const ProjectionRecord *parts,int32_t count){PreviewParts(c,object,0,parts,count,c->baseIndices);}
/* 00545FC0 */
void MonumentPreviewSpecialPartsLive(const PlacementPreviewLive *c,void *object,
    const int32_t *specialPart,const ProjectionRecord *parts,int32_t count){PreviewParts(c,object,specialPart,parts,count,c->specialIndices);}

/* 004EDBB0 */
void PyramidDrawPreviewLive(const PyramidDrawPreviewLiveState *s){
    const PlacementPreviewLive *c=s->placement;
    const PyramidPreviewContext *p=s->preview;
    int32_t treasury=(s->players+*s->currentPlayer)->treasury;
    bool poor=treasury<=-5000;
    uint32_t failure;
    uint32_t color=PyramidPreviewIsAllowed(p,(uint32_t)*c->anchor,*s->tool,&failure)?0x1fe3u:0xf863u;
    int32_t orientation=*c->orientation/2,px,py;
    Project(c,*c->anchorX,*c->anchorY,&px,&py);
    int32_t anchor=*c->anchor;
    for(int32_t i=0;;++i){
        bool mastaba=*s->style==5;
        int32_t tool=*s->tool;
        int32_t count=(int32_t)(mastaba?p->styleFivePieceCounts[tool]:p->pieceCounts[tool]);
        if(i>=count)break;
        const PyramidPreviewPartLive *part=(mastaba?s->mastabaParts:s->parts)+(tool*4+orientation)*(mastaba?36:144)+i;
        int32_t offset=mastaba?Add(p->styleFivePieceXy[part->index][0],Mul(p->styleFivePieceXy[part->index][1],228)):p->pieceOffsets[part->index];
        int32_t cell=Add(anchor,offset), x=Add(Mul(part->x,Add(*s->doubleWidth,2)),px), y=Add(Mul(part->y,*s->doubleHeight),py);
        int32_t samples=*s->sampleCount;
        if(samples>0){
            for(int32_t j=0;j<samples;++j){
                int32_t sx=Add(c->pixelOffsets[j][0],x),sy=Add(c->pixelOffsets[j][1],y);
                uint32_t terrain=c->terrain[Add(p->sampleOffsets[orientation*36+j],cell)]&TerrainMaskMonumentBlocked;
                bool bad=Outside(c,cell%228,cell/228);
                DrawMask(c,sx,sy,(bad||terrain||poor)?0xfffff863u:0x1fe3u);
            }
            anchor=*c->anchor; /* native reload only after the nonempty inner loop */
        }
    }
    if(PyramidHasComplexTemple(*s->style,s->complexOffsets,*s->tool)){
        int32_t rel=Sub(Add(s->complexOffsets[*s->tool],*c->anchor),*c->origin);
        PyramidMapSegmentUpdate(p->surface,rel%228,rel/228,1,color&0xffffu);
    }
    bool mastaba=*s->style==5;int32_t tool=*s->tool;
    int32_t count=(int32_t)(mastaba?p->styleFiveStripCounts[tool]:p->stripCounts[tool]);
    int32_t offset=mastaba?p->styleFiveStripOffsets[tool]:p->stripOffsets[tool];
    for(int32_t i=0;i<count;++i){
        int32_t cell=Add(Add(*c->anchor,offset),i);
        if(c->terrain[cell]&(TerrainMaskMonumentBlocked&~(uint32_t)TerrainFlagRoad)){
            int32_t x,y;Project(c,Sub(cell%228,*c->mapX),Sub(cell/228,*c->mapY),&x,&y);
            DrawMask(c,x,y,0xfffff863u);
        }
    }
}
static const CityRecord *TemplePlayer(const TempleUpgradePreviewLive *s){return s->players+*s->currentPlayer;}
/* 004C2F50 */
void TempleUpgradeDrawPreviewLive(const TempleUpgradePreviewLive *s,int32_t tool){
    const PlacementPreviewLive *c=s->placement;
    int32_t n=*s->sampleCount,orientation=*c->orientation/2,px,py;
    Project(c,*c->anchorX,*c->anchorY,&px,&py);
    py=Add(py,*c->tileHeight);
    bool bad=TemplePlayer(s)->templeComplexPlaced==0;
    int32_t anchor=*c->anchor;
    int32_t id=BuildingFollowLink(s->buildings,s->buildingIds[anchor]);
    int32_t type=s->buildings[id].buildingType;
    if(type<TempleComplexOsiris||type>TempleComplexBast)bad=true;
    if(TemplePlayer(s)->templeComplexUpgrades<2)bad=true;
    if(TempleUpgradePresent(s->buildings,TemplePlayer(s)->templeComplexBuildingId,tool==TempleComplexAltar?1u:2u))bad=true;
    if(TemplePlayer(s)->treasury<=-5000)bad=true;
    if(bad){
        for(int32_t i=0;i<n;++i){
            int32_t cell=Add(anchor,s->sampleOffsets[orientation*36+i]);
            /* Native reads both grids even if the invalid-placement flag is already set. */
            uint32_t occupied=(uint32_t)(int32_t)s->walkerIds[cell]|(c->terrain[cell]&TerrainMaskNotClear);
            uint32_t mask=(bad||occupied)?0xfffff863u:0x1fe3u;
            DrawMask(c,Add(c->pixelOffsets[i][0],px),Add(Sub(c->pixelOffsets[i][1],*c->tileHeight),py),mask);
        }
        *s->tint=0;return;
    }
    int32_t xoff=0,yoff=0;
    switch(*c->orientation){case OrientationRight:xoff=2;break;case OrientationBottom:xoff=yoff=2;break;case OrientationLeft:yoff=2;break;default:break;}
    *s->tint=0x1fe3;
    int32_t base=tool==TempleComplexAltar?*s->baseImageA:*s->baseImageB,origin=*c->origin;
    int32_t spriteOffset=tool==TempleComplexAltar?2:0;
    while(id){
        const BuildingRecord *b=&s->buildings[id];
        int32_t image=s->imageIds[Add(Add(origin,b->x),Mul(b->y,228))];
        if(image==base || image==Add(base,3)){
            int32_t delta=spriteOffset+(image!=base);
            Project(c,Add(b->x,xoff),Add(b->y,yoff),&px,&py);
            (void)ImageDraw(c->draw,Add(*s->upgradeImage,delta),px,py);
            UpperSpriteDrawContext upper=*s->upper;
            upper.tintMask=*s->tint; /* owner stores tint by value; native reloads the WORD */
            (void)ImageDrawIsometricTop(&upper,Add(*s->upgradeImage,delta),px,py);
            break;
        }
        id=b->nextPartBuildingId;
    }
    *s->tint=0;
}
