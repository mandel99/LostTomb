#include "ui/ScenarioGeneralPanelLive.h"

static int32_t Add(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
static void Language(const ScenarioGeneralPanelLiveState *c, int32_t entry, int32_t x, int32_t y, int32_t font) {
    UiTextDrawLanguage(c->text, c->fontById(c->user,font),44,entry,x,y,font,0,*c->originX,*c->originY);
}
static void Centered(const ScenarioGeneralPanelLiveState *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width) {
    int32_t font=*c->normalFont;
    UiTextDrawCenteredLanguage(c->text,c->fontById(c->user,font),group,entry,x,y,width,font,0,*c->originX,*c->originY);
}
static void Border(const ScenarioGeneralPanelLiveState *c,int32_t x,int32_t y,int32_t focus) {
    InfoLayoutDrawBorder(c->border,1,x,y,200,30,*c->focus==focus,*c->originX,*c->originY);
}
static void Year(const ScenarioGeneralPanelLiveState *c,int32_t value,int32_t x,int32_t y,int32_t font) {
    BitmapTextDrawYearNative(c->fontById(c->user,font),c->drawing,c->selection,c->scratchText,0,value,x,y,font,0);
}
static void Number(const ScenarioGeneralPanelLiveState *c,int32_t value,int32_t x,int32_t y) {
    BitmapTextDrawNumberCenteredNative(c->number,c->scratchText,value,'@',c->numberSuffix,x,y,200,*c->normalFont,0);
}
/* 0x00532920: screen geometry is captured on entry; clipping origin, fonts,
 * selection and scenario data are re-read between drawing calls. */
void ScenarioGeneralPanelLive(const ScenarioGeneralPanelLiveState *c) {
    const int32_t ox=*c->originX, oy=*c->originY;
    const int32_t labelX=Add(ox,32), inputX=Add(ox,262);
    PanelFrameDrawNative(c->panel,ox,oy,30,34);
    Language(c,0x58,labelX,Add(oy,12),*c->titleFont);
    Centered(c,13,3,Add(ox,12),Add(oy,507),480);
    Language(c,0x6c,labelX,Add(oy,52),*c->normalFont);
    Border(c,inputX,Add(oy,52),7);
    Centered(c,32,*c->scenarioKind,inputX,Add(oy,60),200);
    Language(c,0x59,labelX,Add(oy,92),*c->normalFont);
    Border(c,inputX,Add(oy,92),1);
    Year(c,*c->startYear,Add(ox,314),Add(oy,96),*c->titleFont);
    Language(c,0x27,labelX,Add(oy,132),*c->normalFont);
    Border(c,inputX,Add(oy,132),2);
    Number(c,*c->initialFunds,inputX,Add(oy,140));
    Language(c,0x44,labelX,Add(oy,172),*c->normalFont);
    Border(c,inputX,Add(oy,172),3);
    Number(c,*c->bailoutAmount,inputX,Add(oy,180));
    for(int32_t i=0;i<3;++i) {
        const int32_t y=Add(oy,212+40*i), valueY=Add(y,8);
        Language(c,0x5b+i,labelX,y,*c->normalFont);
        Border(c,inputX,y,4+i);
        *c->textWidth=0;
        int32_t font=*c->normalFont;
        UiTextDrawNumber(c->text,c->fontById(c->user,font),c->yearOffsets[i],'+',c->numberSuffix,Add(ox,277),valueY,font,0,*c->originX,*c->originY);
        Year(c,Add(*c->startYear,c->yearOffsets[i]),Add(Add(ox,287),*c->textWidth),valueY,*c->normalFont);
    }
    Language(c,0xb1,labelX,Add(oy,332),*c->normalFont);
    Border(c,inputX,Add(oy,332),8);
    *c->textWidth=0;
    Number(c,*c->debtInterestRate,inputX,Add(oy,340));
    Language(c,0xca,labelX,Add(oy,372),*c->normalFont);
    Border(c,inputX,Add(oy,372),9);
    Centered(c,0x97,*c->currentPharaoh,inputX,Add(oy,380),200);
    Language(c,0xcb,labelX,Add(oy,412),*c->normalFont);
    Border(c,inputX,Add(oy,412),10);
    Centered(c,0x98,*c->playerTitle,inputX,Add(oy,420),200);
}
