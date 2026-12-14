#include "ui/AdvisorGraphsLive.h"
#include "population/AgeCounts.h"
#include "scenario/PlayerRecord.h"
#include "monuments/ProvisionKinds.h"
#include "religion/GodIds.h"
static int32_t Sar32(int32_t v,int32_t s){unsigned n=(uint32_t)s&31u;return v<0?(int32_t)~((~(uint32_t)v)>>n):(int32_t)((uint32_t)v>>n);}
static const ScenarioPlayerRuntime *GraphPlayer(const AdvisorGraphsLive *c){return (const ScenarioPlayerRuntime *)(const void *)c->players+*c->player;}
static int32_t GraphValue(const AdvisorGraphsLive *c,int wide,int32_t i){return wide?GraphPlayer(c)->tierPopulation[i]:GraphPlayer(c)->peopleAtAge[i];}
static void Number(const AdvisorGraphsLive *c,int32_t v,int32_t x,int32_t y,int32_t w){BitmapTextDrawNumberCenteredNative(c->number,c->scratch,v,0x40,c->suffix,x,y,w,*c->fontId,0);}
static void Graph(AdvisorGraphsLive *c,int wide,int32_t large,int32_t x,int32_t y){
    int32_t count=wide?20:100,max=0;
    for(int32_t i=0;i<count;i++){int32_t v=GraphValue(c,wide,i);if(v>max)max=v;}
    PopulationGraphScale(max,c->scale,c->shift);
    if(large){
        Number(c,*c->scale,x-66,y-3,60);Number(c,*c->scale/2,x-66,y+96,60);Number(c,0,x-66,y+196,60);
        if(wide){
            UiTextDrawCenteredLanguage(c->text,c->font,55,9,x-80,y+210,200,*c->fontId,0,*c->originX,*c->originY);
            UiTextDrawCenteredLanguage(c->text,c->font,55,10,x+280,y+210,200,*c->fontId,0,*c->originX,*c->originY);
        }else for(int32_t i=0;i<=100;i+=10)Number(c,i,x-22+4*i,y+210,40);
        int32_t shift=*c->shift;*c->clipBottom=y+200;
        for(int32_t i=0;i<count;i++){
            int32_t v=GraphValue(c,wide,i);v=shift==-1?(int32_t)((uint32_t)v*2u):Sar32(v,shift);
            if(v>0){ImageDraw(c->drawing,*c->imageBase+(wide?0:2),x+i*(wide?20:4),y-v+200);shift=*c->shift;}
        }
        *c->clipBottom=*c->screenHeight;
    }else{
        *c->shift=(int32_t)((uint32_t)*c->shift+2u);
        for(int32_t i=0;i<count;i++){
            int32_t v=Sar32(GraphValue(c,wide,i),*c->shift);
            if(v>0){if(wide)GraphicsFillRect(c->graphics,x+5*i,y-v+50,4,v+1,0xf800);else GraphicsDrawLine(c->graphics,x+i,y-v+50,x+i,y+50,0xf800);}
        }
    }
}
void AdvisorDrawPopulationAgeGraph(AdvisorGraphsLive *c,int32_t large,int32_t x,int32_t y){Graph(c,0,large,x,y);}
void AdvisorDrawPopulationAgeGroupGraph(AdvisorGraphsLive *c,int32_t large,int32_t x,int32_t y){Graph(c,1,large,x,y);}
void AdvisorDrawProvisionPanel(AdvisorPanelLive *c){
    int32_t x=*c->originX,y=*c->originY,stage=5-*c->animation;
    *c->x=x;*c->y=y;*c->width=40;*c->height=27;
    if(stage>=5)return;
    if(stage>0){GraphicsDrawRect(c->graphics,x+stage*16,y+stage*8,(40-2*stage)*16,(27-2*stage)*16,0);return;}
    PanelFrameDrawNative(c->panel,x,y,40,27);
    InfoLayoutDrawInnerPanel(c->layout,*c->x+32,*c->y+53,36,14,*c->originX,*c->originY);
    ImageDraw(c->drawing,*c->titleImage+12,*c->x+10,*c->y+10);
    *c->textWidth=0;
    UiTextDrawLanguage(c->text,c->fontTitle,199,0,*c->x+60,*c->y+12,*c->fontTitleId,0,*c->originX,*c->originY);
    if(MonumentCountProvisionKinds(c->provisionAmounts,0))UiTextDrawLanguage(c->text,c->fontSmall,199,3,*c->textWidth+*c->x+60,*c->y+30,*c->fontSmallId,0,*c->originX,*c->originY);
    else UiTextDrawLanguage(c->text,c->fontBody,199,12,*c->x+84,*c->y+140,*c->fontBodyId,0,*c->originX,*c->originY);
}
static ScenarioPlayerRuntime *ReligionPlayer(AdvisorPanelLive *c){return (ScenarioPlayerRuntime *)(void *)c->players+*c->player;}
void AdvisorDrawReligionPanel(AdvisorPanelLive *c){
    PanelFrameDrawNative(c->panel,*c->x+48,*c->y+48,34,20);
    for(int32_t i=0;i<5;i++){
        int32_t dx=i*100;
        if(c->godAvailable[i]==0){
            ScenarioPlayerRuntime *p=ReligionPlayer(c);if(p->festivalGodChoice==i)p->festivalGodChoice=i+1;
            ImageDraw(c->drawing,*c->religionImage+16+i,*c->x+dx+70,*c->y+96);
            UnitPanelGreyRect(c->unitPanel,*c->x+dx+75,*c->y+101,72,82,0);
        }else if(ReligionPlayer(c)->festivalGodChoice==i){
            InfoLayoutDrawBorder(c->layout,1,*c->x+dx+66,*c->y+92,90,100,1,*c->originX,*c->originY);
            ImageDraw(c->drawing,*c->religionImage+21+i,*c->x+dx+70,*c->y+96);
        }else ImageDraw(c->drawing,*c->religionImage+16+i,*c->x+dx+70,*c->y+96);
    }
    int32_t god=ReligionPlayer(c)->festivalGodChoice;
    if(god<GodCount)UiTextDrawCenteredLanguage(c->text,c->fontTitle,58,god+25,*c->x+48,*c->y+60,544,*c->fontTitleId,0,*c->originX,*c->originY);
    c->drawReligionDetails(c->userData);
    *c->textWidth=0;
    UiTextDrawLanguage(c->text,c->fontSmall,58,ReligionPlayer(c)->festivalSizeChoice+30,*c->x+180,*c->y+322,*c->fontSmallId,0,*c->originX,*c->originY);
}
