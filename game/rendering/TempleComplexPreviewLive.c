#include "map/TerrainFlags.h"
#include "rendering/TempleComplexPreviewLive.h"
#include "building/TypeQueries.h"

typedef struct TraversalRow { int8_t index,variant,x,y,indexStep,xStep,yStep; } TraversalRow;
#include "TemplePreviewRows.inc"

static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static int Locked(const TempleComplexPreviewLiveState *c){return c->players[*c->currentPlayer].templeComplexPlaced!=0;}
static void Project(const TempleComplexPreviewLiveState *c,int32_t x,int32_t y,int32_t *px,int32_t *py){
    CityViewTileToPixel(c->view->state,c->view->projection,c->view->mapBounds,x,y,px,py);
}
static void DrawPair(const TempleComplexPreviewLiveState *c,int32_t image,int32_t x,int32_t y){
    (void)ImageDraw(c->images,image,x,y);
    UpperSpriteDrawContext upper=*c->upper;upper.tintMask=*c->tint;
    (void)ImageDrawIsometricTop(&upper,image,x,y);
}
static int32_t ImageId(const TempleComplexPreviewLiveState *c,int32_t group,int32_t delta){return Add(c->groups[group].firstImage,delta);}
static void DrawParts(const TempleComplexPreviewLiveState *c,int phase,int32_t x,int32_t y){
    int32_t v=*c->viewOrientation,r=*c->rotation;
    if(v<0||v>6||(v&1)||r<0||r>3)return; /* native default switch target */
    int branch=phase*16+v*2+r;
    for(int row=0;row<traversalCount[branch];++row){
        const TraversalRow *t=&traversalRows[branch][row];
        for(int i=0;i<13;++i){
            const TemplePreviewPart *p=&c->parts[t->index+i*t->indexStep];
            int32_t group=p->group;
            if(!group)continue;
            int32_t delta=p->imageOffset[(unsigned)t->variant],px,py;
            Project(c,Add(x,t->x+i*t->xStep),Add(y,t->y+i*t->yStep),&px,&py);
            (void)ImageDraw(c->images,ImageId(c,group,delta),px,py);
            /* The group base is re-read after the ground sprite draw. */
            UpperSpriteDrawContext upper=*c->upper;upper.tintMask=*c->tint;
            (void)ImageDrawIsometricTop(&upper,ImageId(c,group,delta),px,py);
        }
    }
}
/* 7x13 footprint, four transforms around the selected corner. The first
 * pass uses the captured doubled rotation; the second reads it every tile. */
static void Footprint(const TempleComplexPreviewLiveState *c,int32_t bx,int32_t by,int32_t doubled,int row,int col,int32_t *x,int32_t *y){
    int32_t v=*c->viewOrientation;int q;
    if(v==0)q=doubled==0?0:doubled==2?1:doubled==4?2:3;
    else if(v==2)q=doubled==0?3:doubled==2?0:doubled==4?1:2;
    else if(v==4)q=doubled==0?2:doubled==2?3:doubled==4?0:1;
    else q=doubled==0?1:doubled==2?2:doubled==4?3:0;
    if(q==0){*x=Add(bx,col);*y=Add(by,row);}
    else if(q==1){*x=Sub(bx,row);*y=Sub(by,col);}
    else if(q==2){*x=Sub(bx,col);*y=Sub(by,row);}
    else {*x=Add(bx,row);*y=Add(by,col);}
}
static int32_t Grid(const TempleComplexPreviewLiveState *c,int32_t x,int32_t y){return Add(Add(*c->gridOrigin,Mul(y,228)),x);}
static void DrawCenter(const TempleComplexPreviewLiveState *c,int32_t orientation,int32_t px,int32_t bottom){
    int32_t variant=(orientation==0||orientation==2)?0:3;
    int32_t x=px,y=Sub(bottom,*c->tileHeight);
    if(orientation!=0&&orientation!=3){
        const TemplePreviewOffset *o=&c->endOffsets[orientation];
        x=Add(Add(Mul(o->x,*c->doubleWidth),c->endAdjust[orientation]),px);
        y=Add(Sub(Mul(o->y,*c->doubleHeight),*c->tileHeight),bottom);
    }
    DrawPair(c,Add(*c->firstImage,variant),x,y);
    const TemplePreviewOffset *m=&c->middleOffsets[orientation];
    x=Add(Add(Add(Mul(m->x,*c->doubleWidth),c->middleAdjust[orientation]),*c->tileWidth),px);
    y=Add(Mul(m->y,*c->doubleHeight),bottom);
    DrawPair(c,Add(*c->middleImage,variant),x,y);
    x=px;y=Sub(bottom,*c->tileHeight);
    if(orientation==0||orientation==3){
        const TemplePreviewOffset *o=&c->endOffsets[orientation];
        x=Add(Add(Mul(o->x,*c->doubleWidth),c->endAdjust[orientation]),px);
        y=Add(Sub(Mul(o->y,*c->doubleHeight),*c->tileHeight),bottom);
    }
    DrawPair(c,Add(*c->lastImage,variant),x,y);
}
/* 004C0F30 */
void TempleComplexPreviewLive(const TempleComplexPreviewLiveState *c,int32_t type){
    int32_t px,py;Project(c,*c->cursorX,*c->cursorY,&px,&py);
    int32_t bottom=Add(py,*c->tileHeight),v,rotation,orientation;
    if(!Locked(c)){
        int16_t key=c->asyncKeyState(0x52);v=*c->viewOrientation;rotation=*c->rotation;
        if((uint16_t)key==0x8001){
            int32_t half=v/2;rotation=rotation==half?Add(half,3):half;
            *c->rotation=rotation;if(rotation>=4){rotation=Sub(rotation,4);*c->rotation=rotation;}
        }
        if(v==0){if(rotation!=0&&rotation!=3)*c->rotation=rotation=0;}
        else if(v==2){if(rotation!=0&&rotation!=1)*c->rotation=rotation=1;}
        else if(v==4){if(rotation!=2&&rotation!=1)*c->rotation=rotation=2;}
        else if(rotation!=2&&rotation!=3)*c->rotation=rotation=3;
        orientation=rotation;
    }else{v=*c->viewOrientation;rotation=*c->rotation;orientation=v/2;}
    int32_t ax=(v==2||v==4)?-2:0,ay=(v==4||v==6)?-2:0;
    int32_t doubled=Mul(rotation,2);if(doubled>=8)doubled=Sub(doubled,8);
    const TemplePreviewOffset *a=&c->anchors[rotation+(v/2)*4];
    int32_t bx=Add(a->x,*c->cursorX),by=Add(a->y,*c->cursorY);
    int blocked=0;
    for(int row=0;row<7;++row)for(int col=0;col<13;++col){
        int32_t x,y;Footprint(c,bx,by,doubled,row,col,&x,&y);
        if(c->terrain[Grid(c,x,y)]&TerrainMaskNotClearOrFloodplain)blocked=1;
    }
    int force=Locked(c);
    if(force||blocked){
        for(int row=0;row<7;++row)for(int col=0;col<13;++col){
            int32_t x,y,tx,ty;Footprint(c,bx,by,Mul(*c->rotation,2),row,col,&x,&y);
            int32_t i=Grid(c,x,y);Project(c,x,y,&tx,&ty);
            uint32_t mask=force||(c->terrain[i]&TerrainMaskNotClearOrFloodplain)?UINT32_C(0xfffff863):UINT32_C(0x1fe3);
            (void)ImageDrawMasked(c->images,*c->ghostImage,tx,ty,mask);
        }
        return;
    }
    int32_t library=BuildingTypeGroupIndex(type);
    (void)SpriteLibraryLoadFile(c->library,c->libraryNames[library],10);
    bx=Add(bx,ax);by=Add(by,ay);*c->tint=0x1fe3;
    DrawParts(c,0,bx,by);DrawCenter(c,orientation,px,bottom);DrawParts(c,1,bx,by);
    *c->tint=0;
}
