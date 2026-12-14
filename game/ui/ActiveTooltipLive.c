#include "ui/ActiveTooltipLive.h"
#include "commerce/ResourceIds.h"
#include "ui/WindowIds.h"
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void RichDraw(const ActiveTooltipLive *c,int32_t dy,int32_t calc){
    const TooltipGoodsDrawing *d=c->drawing;
    RichTextDraw(c->rich,c->richOps,(const uint8_t *)d->textSelection->current,Add(*d->boxX,5),Add(*d->boxY,dy),Add(*d->boxWidth,-20),calc,0);
}
void TooltipDrawActiveLive(const ActiveTooltipLive *c){
    const TooltipGoodsDrawing *d=c->drawing;
    switch(*c->kind){case 1:TooltipDrawComposedTextBox(c->composed);return;case 2:TooltipDrawSenate(c->senate);return;case 3:TooltipDrawLuxuryGoods(c->luxury);return;case 4:TooltipDrawWalkerGoods(c->walker);return;default:break;}
    c->rich->linkFont=*c->smallFont;c->rich->normalFont=*c->smallFont;
    *d->boxWidth=200;c->rich->scrollPosition=0;c->rich->viewportLines=30;
    *d->drawColor=*d->pixelMode==SpritePixelModeRgb565?0x3922:0x1c82;
    c->rich->color=*d->drawColor;
    int32_t resource=ResourceNone,index=0;uint8_t bought=0;
    switch(*c->window){
    case WindowWorldMap:index=Add(*c->selectedObject,-1);resource=EmpireTradeTooltipResource(c->trade,&bought);break;
    case WindowEditorEmpireMap:index=*c->editorObject;resource=EditorTradePricesTooltipResource(c->trade,c->soldRows,c->tradeRows,&bought);break;
    case WindowEditorTradePrices:bought=1;resource=BriefingTradeTooltipResource(c->briefing,*c->originX,*c->originY,*d->mouseX,*d->mouseY);break;
    default:break;
    }
    if(resource){if(resource==LuxuryGoods)resource=bought?0x26:c->resourceText[c->hitObjects[index].reserved18[1]].text;
        TextSelect(d->textSelection,0x17,resource);}
    else TextSelect(d->textSelection,0x44,*c->textId);
    RichDraw(c,5,1);
    int32_t h=(int32_t)(((uint32_t)c->rich->lineCount<<4)+10u);*d->boxHeight=h;
    if(c->rich->lineCount>2){*d->boxWidth=300;c->rich->scrollPosition=0;c->rich->viewportLines=30;
        TextSelect(d->textSelection,0x44,*c->textId);RichDraw(c,5,1);
        h=(int32_t)(((uint32_t)c->rich->lineCount<<4)+10u);*d->boxHeight=h;}
    int32_t w=*d->boxWidth,mx=*c->hitMouseX,my=*c->hitMouseY;
    int left=mx<Add(Add(*c->originX,w),100),above=my<Add(*c->originY,200);
    uint8_t window=*c->window;int32_t x,y;
    x=left?Add(mx,window==WindowAdvisors?50:20):(int32_t)((uint32_t)mx-(uint32_t)w-20u);*d->boxX=x;
    if(window==WindowAdvisors){y=Add(*c->originY,432);if(my<y){int32_t mode=*c->empireMode;y=Add(my,mode==1?-74:mode==6?-54:mode==7?-58:-64);}}
    else if(window==WindowDonate)y=Add(my,-52);
    else if(window==WindowLaborPriority){y=Add(my,above?40:-72);*d->boxY=y;x=(int32_t)((uint32_t)mx-(uint32_t)(w/2)-10u);*d->boxX=x;}
    else y=Add(my,above?40:-62);
    if(window!=WindowLaborPriority)*d->boxY=y;
    int32_t mode=*d->pixelMode,fill=mode==SpritePixelModeRgb565?0xbb88:0x5dc8;
    GraphicsDrawRect(d->graphics,x,y,Add(w,20),h,mode==SpritePixelModeRgb565?0x58a0:0x2c40);
    GraphicsFillRect(d->graphics,Add(*d->boxX,1),Add(*d->boxY,1),Add(*d->boxWidth,18),Add(*d->boxHeight,-2),fill);
    RichDraw(c,7,0);
}

const TooltipResourcePairLive empireLuxuryGoodsText[65]={
    {38,11},{38,14},{40,9},{38,11},{38,11},{38,9},{38,15},{42,11},
    {38,14},{44,11},{38,14},{46,1},{48,14},{50,16},{46,9},{38,11},
    {38,11},{38,9},{44,11},{38,11},{38,16},{46,11},{38,9},{44,14},
    {42,11},{38,0},{48,5},{40,11},{38,11},{38,11},{38,4},{40,11},
    {38,11},{38,11},{38,11},{38,2},{46,12},{42,11},{38,11},{38,11},
    {38,11},{38,3},{38,14},{44,11},{46,9},{42,11},{52,11},{38,11},
    {52,9},{38,10},{46,11},{38,11},{52,11},{40,15},{46,11},{38,9},
    {38,4},{48,4},{40,11},{38,11},{38,14},{44,11},{38,11},{38,4},
    {40,4}};
