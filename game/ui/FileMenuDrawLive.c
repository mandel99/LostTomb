#include "ui/FileMenuDrawLive.h"
#include "runtime/FileExtensionOperations.h"
#include <stddef.h>
#include "editor/EditorToolIds.h"
static int32_t Add(int32_t a,int32_t b) {return (int32_t)((uint32_t)a+(uint32_t)b);}
void UiEditorToolLabelsLive(const FileMenuDrawContext *c) {
    static const int32_t entries[]={0,1,2,3,0xa6,0xa7,0xdf,7};
    static const int32_t selected[]={1,2,3,4,0xe,0xf};
    int32_t height=*c->screenHeight;
    for(int i=0;i<8;i++) {
        uint16_t color=(i<6 && *c->editorTool==selected[i])?0xf800:0;
        c->centered(c->userData,0x2c,entries[i],i<4?15:119,Add(height,-84+(i%4)*20),100,*c->normalFont,color,*c->originX,*c->originY);
    }
}
static void Inner(const FileMenuDrawContext *c,int32_t dx,int32_t dy,int32_t w,int32_t h) {
    int32_t x=*c->originX,y=*c->originY;
    c->innerPanel(c->userData,Add(x,dx),Add(y,dy),w,h,x,y);
}
static void LocalFileList(const FileMenuDrawContext *c,int stripExtension) {
    char path[260];
    int32_t x=*c->originX,y=*c->originY,entry;
    uint16_t color=0xffff;
    *c->redraw=1;
    c->panel(c->userData,Add(x,0x80),Add(y,0x28),0x18,0x15);
    Inner(c,0x90,0x50,0x14,2); Inner(c,0x90,0x78,0x14,0xd);
    if(!stripExtension) {
        Inner(c,0x1d3,0x90,2,10);
        if(*c->noticeTicks) { --*c->noticeTicks; color=0xf800; entry=2; }
        else {entry=*c->fileMode; if(entry==2) entry=6;}
    } else entry=(int32_t)*c->fileMode+3;
    x=*c->originX; y=*c->originY;
    c->centered(c->userData,0x2b,entry,Add(x,stripExtension?0x80:0xa0),Add(y,0x32),0x130,*c->titleFont,color,x,y);
    x=*c->originX; y=*c->originY;
    c->language(c->userData,0x2b,5,Add(x,0xe0),Add(y,0x156),*c->normalFont,0xf800,x,y);
    int32_t count=*c->fileCount;
    if(count>12) count=12;
    for(int32_t row=1;row<=count;row++) {
        int32_t font=*c->highlight==row?*c->selectedFont:*c->listFont;
        int32_t i=Add(*c->scroll,row-1);
        /* Native file-list invariant: index valid and source fits 260 bytes. */
        const char *src=(i>=0 && i<*c->fileCount)?*c->fileNames+(*c->fileOffsets)[i]:(const char *)0;
        size_t j=0;
        do {path[j]=src[j];} while(path[j++]);
        if(stripExtension) FileRemoveExtension(path);
        c->text(c->userData,path,Add(*c->originX,0xa0),Add(*c->originY,0x72+row*16),font,0);
    }
    c->buttons(c->userData,*c->originX,*c->originY,stripExtension?c->buttonsB:c->buttonsA,4);
    c->cursorReset(c->userData);
    c->text(c->userData,stripExtension?c->inputB:c->inputA,Add(*c->originX,0xa0),Add(*c->originY,0x5a),*c->selectedFont,0);
    c->cursorDraw(c->userData,Add(*c->originX,0xa0),Add(*c->originY,0x5b),0xffff);
    c->finish(c->userData);
}
void UiFileListDrawLive(const FileMenuDrawContext *c) {LocalFileList(c,0);}
void UiFileListWithoutExtensionDrawLive(const FileMenuDrawContext *c) {LocalFileList(c,1);}
void UiKeypadDrawLive(const KeypadDrawContext *c,int32_t x,int32_t y) {
    c->panel(c->userData,Add(x,-16),Add(y,-16),8,14);
    c->fill(c->userData,x,y,96,30,0);
    if(*c->active>0) c->number(c->userData,*c->value,'@',c->suffix,Add(x,-8),Add(y,3),96,*c->font,0xf800);
    for(int i=0;i<10;i++) {
        int32_t xx=Add(x,5+30*(i%3)),yy=Add(y,35+30*(i/3));
        uint16_t color=*c->highlight==i+1?0x2bf:0;
        c->rect(c->userData,xx,yy,25,25,color);
        c->text(c->userData,c->labels[i],xx,yy,25,*c->font,color);
    }
    for(int i=0;i<2;i++) {
        int32_t xx=Add(x,i?5:35),yy=Add(y,125+30*i),w=i?85:55;
        uint16_t color=*c->highlight==11+i?0x2bf:0;
        c->rect(c->userData,xx,yy,w,25,color);
        c->centered(c->userData,44,16+i,xx,Add(yy,6),w,*c->normalFont,color,*c->originX,*c->originY);
    }
}
static void EditorLine(const EditorStatusDrawContext *c,int32_t group,int32_t entry,int32_t x,int32_t y,uint16_t color) {
    c->language(c->userData,group,entry,x,y,*c->font,color,*c->originX,*c->originY);
}
static int PointValid(const int16_t *p) {return p[0]!=-1 && p[1]!=-1;}
void UiEditorStatusDrawLive(const EditorStatusDrawContext *c) {
    int32_t x=Add(*c->panelX,10);
    c->fill(c->userData,Add(x,-2),175,145,111,0);
    EditorLine(c,49,*c->tool,x,177,0xfac1);
    uint16_t color;
    switch(*c->tool) {
    case EditorActionClear:case EditorActionTrees:case EditorActionWater:case EditorActionShrub:case EditorActionRock:case EditorActionMeadow:case EditorActionRaiseLand:case EditorActionLowerLand:case EditorActionFloodplain:case EditorActionDune:case EditorActionMonumentRock:color=0xfac1;break;
    default:color=0x4208; /* 0xFAC1 + 0xFFFF4747 */ break;
    }
    EditorLine(c,48,*c->brush,x,193,color);
    int32_t kind=*c->scenarioKind;
    EditorLine(c,64,*c->scenarioMode==1?kind+102:kind==2?83:kind==1?82:84,x,209,0xfac1);
    if(c->earthquakeCount(c->userData)) {
        int ok=PointValid(c->eventPoints);
        EditorLine(c,44,ok?58:57,x,211,ok?0x7e0:0xf800);
    }
    int ok=PointValid(c->eventPoints+2);
    EditorLine(c,44,ok?224:59,x,225,ok?0x7e0:0xf800);
    ok=PointValid(c->eventPoints+4);
    EditorLine(c,44,ok?225:61,x,239,ok?0x7e0:0xf800);
    int count=0;
    for(int i=0;i<16;i++) if(c->herdX[i]!=-1 && c->herdY[i]!=-1) ++count;
    /* Two native empty pointer-increment loops have no observable C side effect. */
    if(count<=1) EditorLine(c,44,count?64:63,x,253,count?0x7e0:0xf800);
    else {
        *c->textWidth=0;
        c->number(c->userData,count,'@',c->suffix,x,253,*c->font,0x7e0,*c->originX,*c->originY);
        EditorLine(c,44,65,Add(x,*c->textWidth),253,0x7e0);
    }
    int a=PointValid(c->entryExitPoints),b=PointValid(c->entryExitPoints+2);
    EditorLine(c,44,a&&b?67:a||b?226:66,x,267,a&&b?0x7e0:0xf800);
    c->noop(c->userData);c->noop(c->userData);
}
static const GiftPlayerView *GiftPlayer(const GiftDrawContext *c) {return &c->playerViews[*c->playerId];}
static int GiftAffordable(const GiftDrawContext *c,int i) {
    const GiftPlayerView *p=GiftPlayer(c); return p->costs[i]<=*p->savings;
}
void UiGiftDrawLive(const GiftDrawContext *c) {
    for(int i=0;i<3;i++) {
        if(!GiftAffordable(c,i)) {
            if(!i) c->multiline(c->userData,52,70,Add(*c->panelX,160),Add(*c->panelY,224),352,*c->normalFont,0,*c->originX,*c->originY);
            continue;
        }
        int32_t dy=218+20*i;
        c->language(c->userData,52,63+i,Add(*c->panelX,128),Add(*c->panelY,dy),*c->normalFont,0,*c->originX,*c->originY);
        int32_t font=*c->highlight==i+1?*c->selectedFont:*c->normalFont;
        *c->textWidth=0;
        c->language(c->userData,52,Add(GiftPlayer(c)->variants[i],51+4*i),Add(*c->panelX,224),Add(*c->panelY,dy),font,0,*c->originX,*c->originY);
        c->number(c->userData,GiftPlayer(c)->costs[i],'@',c->suffix,Add(Add(*c->panelX,224),*c->textWidth),Add(*c->panelY,dy),font,0,*c->originX,*c->originY);
    }
    if(GiftAffordable(c,0)) {
        c->centered(c->userData,52,Add(*GiftPlayer(c)->selected,66),Add(*c->panelX,128),Add(*c->panelY,341),240,*c->buttonFont,0,*c->originX,*c->originY);
        c->border(c->userData,1,Add(*c->panelX,128),Add(*c->panelY,336),240,20,*c->highlight==4,*c->originX,*c->originY);
    }
    c->border(c->userData,1,Add(*c->panelX,400),Add(*c->panelY,336),160,20,*c->highlight==5,*c->originX,*c->originY);
}
