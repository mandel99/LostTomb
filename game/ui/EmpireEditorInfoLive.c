#include "ui/EmpireEditorInfoLive.h"
#include <stddef.h>
_Static_assert(sizeof(EmpireObjectRecord)==98,"object stride");
_Static_assert(sizeof(EmpireRouteRecord)==324,"route stride");
_Static_assert(offsetof(EmpireRouteRecord,pathLength)==0x134,"route multiplier");
_Static_assert(offsetof(EmpireObjectRecord,textAlign)==0x13,"label side");
_Static_assert(offsetof(EmpireObjectRecord,cityType)==0x18,"city type");
_Static_assert(offsetof(EmpireObjectRecord,nameId)==0x19,"city name");
_Static_assert(offsetof(EmpireObjectRecord,routeId)==0x1a,"city route");
_Static_assert(offsetof(EmpireObjectRecord,costToOpen)==0x1c,"city cost");
_Static_assert(offsetof(EmpireObjectRecord,invasionPathId)==0x3c,"invasion path");
_Static_assert(offsetof(EmpireObjectRecord,invasionYears)==0x3d,"invasion years");
_Static_assert(offsetof(EmpireRouteRecord,firstObject)==0x13c,"first object");
_Static_assert(offsetof(EmpireRouteRecord,lastObject)==0x13e,"last object");
_Static_assert(offsetof(EmpireRouteRecord,kind)==0x140,"route kind");
_Static_assert(offsetof(SpriteImageRecordContext,spriteOffsetX)==0x22,"image x offset");
_Static_assert(offsetof(SpriteImageRecordContext,spriteOffsetY)==0x24,"image y offset");
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t H(const EmpireEditorInfoLive *c){return *c->g.screenHeight;}
static void Fill(const EmpireEditorInfoLive *c,int32_t x,int32_t y,int32_t w,int32_t ht,uint16_t color){c->draw->fillRect(c->draw->userData,x,y,w,ht,color);}
static void Raised(const EmpireEditorInfoLive *c,int32_t x,int32_t y,int32_t w){c->raised(c->user,x,y,w,20);}
static void Sprite(const EmpireEditorInfoLive *c,int32_t id,int32_t x,int32_t y){c->draw->sprite(c->draw->userData,id,x,y);}
static void Center(const EmpireEditorInfoLive *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t w,int32_t font,uint16_t color){c->draw->centered(c->draw->userData,group,entry,x,y,w,font,color,*c->g.originX,*c->g.originY);}
static void Text(const EmpireEditorInfoLive *c,int32_t entry,int32_t x,int32_t y,int32_t font){c->draw->text(c->draw->userData,0x2c,entry,x,y,font,0,*c->g.originX,*c->g.originY);}
static void Amount(const EmpireEditorInfoLive *c,int32_t value,int32_t x,int32_t y,int32_t w){c->centeredNumber(c->user,value,'@',c->numberSuffix,x,y,w,c->g.fonts[0],0);}
static void Multiline(const EmpireEditorInfoLive *c,int32_t entry,int32_t x,int32_t y,int32_t w,uint16_t color){c->multiline(c->user,0x2c,entry,x,y,w,c->g.fonts[0],color,*c->g.originX,*c->g.originY);}
static void RouteNumber(const EmpireEditorInfoLive *c,int32_t value,int32_t x,int32_t y,uint16_t color){c->draw->number(c->draw->userData,value,'@',c->routeSuffix,x,y,c->g.fonts[0],color,*c->g.originX,*c->g.originY);}
static void PreviewClip(const EmpireEditorInfoLive *c,int32_t y){*c->clipLeft=0x126;*c->clipRight=0x17e;*c->clipTop=Add(y,-0x67);*c->clipBottom=Add(y,-0xf);}
static void RestoreClip(const EmpireEditorInfoLive *c,int edit){
    if(edit){*c->clipTop=*c->g.screenWidth;*c->clipBottom=H(c);}else{*c->clipBottom=H(c);*c->clipTop=*c->g.screenWidth;}
    *c->clipLeft=0;*c->clipRight=0;
}
static SpriteImageRecordContext *ImageRecord(const EmpireEditorInfoLive *c,int32_t id){return &c->images[id<*c->imageCount?id:0];}
static void Preview(const EmpireEditorInfoLive *c,int32_t id,int advance){
    Fill(c,0x125,Add(H(c),-0x68),90,90,0xffff);
    Sprite(c,id,0x126,Add(H(c),-0x67));
    SpriteImageRecordContext *r=ImageRecord(c,id);
    if(r->animationSpeedId!=0){
        int32_t dx=r->spriteOffsetX,dy=r->spriteOffsetY;
        if(advance){uint8_t *frame=&r->previewAnimationFrame;*frame=c->nextFrame(c->user,id,*frame);r=ImageRecord(c,id);}
        Sprite(c,Add(id,r->previewAnimationFrame),Add(0x126,dx),Add(Add(H(c),-0x67),dy));
    }
}
static void ImageNumber(const EmpireEditorInfoLive *c,int32_t dy){Amount(c,Add(*c->selectedImage,1),0xe1,Add(H(c),dy),0x30);}
static void AddObject(const EmpireEditorInfoLive *c){
    PreviewClip(c,H(c));
    if(*c->objectMode==0)Preview(c,*c->selectedImage,0);
    RestoreClip(c,0);
    Fill(c,0x183,Add(H(c),-0x6e),Add(*c->g.screenWidth,-0x198),0x62,0xc618);
    ImageNumber(c,-0x1c);
    for(int32_t i=0;i<3;i++){
        uint16_t color=*c->objectMode==i?0xf800:0;
        Raised(c,0x189,Add(H(c),-0x6a+25*i),0xb4);
        Center(c,0x2c,8+i,0x189,Add(H(c),-0x66+25*i),0xb4,c->g.fonts[0],color);
    }
}
static void CityName(const EmpireEditorInfoLive *c,const EmpireObjectRecord *o,int32_t y){Center(c,*c->alternateNames?0x15:0xc3,o->nameId,0x251,y,0xb4,c->g.fonts[0],0);}
static void ResourceIcon(const EmpireEditorInfoLive *c,const uint8_t *resource,int32_t x,int32_t row){
    c->inset(c->user,x-1,Add(H(c),row-1),26,26);
    /* 0047D350 is XOR EAX,EAX; RET in this EXE. Its result is zero. */
    Sprite(c,Add(*c->resourceImageBase,*resource),x,Add(H(c),row));
}
static void EditCity(const EmpireEditorInfoLive *c,const EmpireObjectRecord *o){
    Raised(c,0x189,Add(H(c),-0x70),0xb4);
    Center(c,0x27,o->cityType,0x189,Add(H(c),-0x6c),0xb4,c->g.fonts[0],0);
    Raised(c,0x251,Add(H(c),-0x70),0xb4);
    CityName(c,o,Add(H(c),-0x6c));
    Raised(c,0x125,Add(H(c),-0x70),100);
    Center(c,0x56,o->textAlign,0x125,Add(H(c),-0x6c),100,c->g.fonts[0],0);
    Text(c,0x20,0x189,Add(H(c),-0x53),c->g.fonts[0]);
    Raised(c,0x1c5,Add(H(c),-0x57),0x32);
    Amount(c,o->routeId,0x1c5,Add(H(c),-0x53),0x32);
    if(o->cityType){Raised(c,0x20b,Add(H(c),-0x57),100);Center(c,0x2c,0x21,0x20b,Add(H(c),-0x53),100,c->g.fonts[0],0);}
    Text(c,0x22,0x28d,Add(H(c),-0x53),c->g.fonts[0]);
    Raised(c,0x2bf,Add(H(c),-0x57),0x50);
    Amount(c,o->costToOpen,0x2bf,Add(H(c),-0x53),0x3c);
    if(!o->cityType){for(int i=0;i<7;i++){int x=399+27*i;ResourceIcon(c,&o->soldResources[i],x,-0x3d);ResourceIcon(c,&o->soldResources[7+i],x,-0x21);}return;}
    Text(c,0x24,0x189,Add(H(c),-0x37),c->g.fonts[0]);
    for(int i=0;i<8;i++)ResourceIcon(c,&o->soldResources[i],0x20c+30*i,-0x3d);
    Text(c,5,0x189,Add(H(c),-0x1b),c->g.fonts[0]);
    for(int i=0;i<8;i++)ResourceIcon(c,&o->boughtResources[i],0x20c+30*i,-0x21);
}
static void EditObject(const EmpireEditorInfoLive *c){
    int32_t id=*c->selectedImage;
    PreviewClip(c,H(c));
    Fill(c,0xe1,Add(H(c),-0x36),0x30,0x14,0xf73b);ImageNumber(c,-0x34);
    if(c->objects[*c->selectedObject].kind==0)Preview(c,id,1);
    RestoreClip(c,1);Fill(c,0x183,Add(H(c),-0x6e),Add(*c->g.screenWidth,-0x198),0x62,0xf73b);
    ImageNumber(c,-0x1c);
    const EmpireObjectRecord *o=&c->objects[*c->selectedObject];
    *c->g.textWidth=0;
    switch(o->kind){
    case 1:EditCity(c,o);break;
    case 3:
        Text(c,0x45,0x189,Add(H(c),-100),c->g.fonts[10]);
        Text(c,0x46,0x1a7,Add(H(c),-0x40),c->g.fonts[0]);
        Raised(c,0x20b,Add(H(c),-0x44),0x32);Amount(c,o->invasionPathId,0x20b,Add(H(c),-0x40),0x32);
        Text(c,0x47,0x1a7,Add(H(c),-0x22),c->g.fonts[0]);
        Raised(c,0x20b,Add(H(c),-0x26),0x32);Amount(c,o->invasionYears,0x20b,Add(H(c),-0x22),0x32);break;
    case 2:Raised(c,0x189,Add(H(c),-0x54),0xb4);Center(c,0xc4,o->nameId,0x189,Add(H(c),-0x54),0xb4,*c->smallFont,0);break;
    default:break;
    }
}
/* 0052E8C0 is a separate native tail target. Kept local here to cover modes 14/15. */
static void EditRoute(const EmpireEditorInfoLive *c){
    const int32_t height=H(c);
    Raised(c,0x189,Add(height,-0x68),0xb4);
    uint16_t color=*c->g.focus==1?0xf800:0;
    *c->g.textWidth=0;
    Multiline(c,0x20,0x19d,Add(height,-100),100,color);
    RouteNumber(c,*c->selectedRoute,Add(*c->g.textWidth,0x19d),Add(height,-100),color);
    Raised(c,0x189,Add(height,-0x4f),0xb4);
    uint8_t kind=c->routes[*c->selectedRoute].kind;
    Multiline(c,kind==1?0xab:kind==2?0xaa:0xa9,0x19d,Add(height,-0x4b),0xb4,0);
    Raised(c,0x189,Add(height,-0x1d),0xb4);*c->g.textWidth=0;
    Multiline(c,0xa8,0x19d,Add(height,-0x19),0xb4,0);
    int32_t id=c->routes[*c->selectedRoute].firstObject;
    if(id!=-1)CityName(c,&c->objects[id],Add(H(c),-0x6c));
    id=c->routes[*c->selectedRoute].lastObject;
    if(id!=-1)CityName(c,&c->objects[id],Add(H(c),-0x58));
    Fill(c,0x251,Add(H(c),-0x44),0xb4,0x14,0xf73b);*c->g.textWidth=0;
    Multiline(c,0xad,0x251,Add(H(c),-0x44),0xb4,0);
    const EmpireRouteRecord *r=&c->routes[*c->selectedRoute];
    RouteNumber(c,(int32_t)((uint32_t)r->pathLength*r->step),Add(*c->g.textWidth,0x251),Add(H(c),-0x44),0);
}
void EmpireEditorInfoDrawLive(const EmpireEditorInfoLive *c){
    switch(*c->mode){
    case 1:AddObject(c);return;
    case 2:EditObject(c);return;
    case 4:case 9:case 10:case 11:case 12:case 13:c->hint(c->user);return;
    case 14:case 15:EditRoute(c);return;
    default:return;
    }
}
