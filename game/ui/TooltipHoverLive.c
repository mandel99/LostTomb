#include "ui/TooltipHoverLive.h"
#include "rendering/OverlayIds.h"
#include "walker/WalkerTypeIds.h"
#include "ui/WindowIds.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "ui/AdvisorIds.h"

const int32_t tooltipBuildingButtonText[55]={
    [FortCharioteers]=71,71,72,72,73,74,70,76,77,78,79,80,81,82,83,
};

_Static_assert(sizeof(WalkerQueryRecord)==0x184, "walker stride");
_Static_assert(offsetof(WalkerQueryRecord,type)==0xa, "walker type");
_Static_assert(offsetof(WalkerQueryRecord,nextWalkerIdOnSameTile)==8, "walker link");
_Static_assert(sizeof(BuildingTypeRecord)==0x108, "building stride");
_Static_assert(offsetof(BuildingTypeRecord,buildingType)==0x10, "building type");

/* Native ADD/SUB wrap, including the signed elapsed-time comparison. */
static int32_t Add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t Sub32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
static int Between(int32_t v,int32_t lo,int32_t hi) { return v>=lo && v<=hi; }

/* 0x004C8750 */
int32_t TooltipHandleHoverLive(TooltipHoverLive *c) {
    int32_t now, elapsed, image, focus, v;
    uint8_t window;
    if (*c->redraw) return 0;
    if (*c->mode==0) goto resetFresh;
    now=*c->clockMs;
    elapsed=Sub32(now,*c->lastMs);
    window=*c->window;
    switch(window) {
    case WindowCity:
        if (*c->floodSuppressed==1) {
            int32_t walker=c->walkerGrid[*c->hoverTile];
            if (*c->floodFocusAvailable>0 && Between(*c->focus,1,8))
                *c->textId=Add32(*c->focus,0xa6);
            image=*c->imageFocus;
            if (image==14) *c->textId=0xb1;
            else {
                if (Between(image,1,16)) *c->textId=Add32(image,0x90);
                if (image==20) *c->textId=0xaf;
                else if (image==21) *c->textId=0xb0;
            }
            while (walker!=0 && c->walkers[walker].type!=MapFlag)
                walker=c->walkers[walker].nextWalkerIdOnSameTile;
            if (walker==0) goto reset;
            *c->panelAux=*c->anchorAux;
            *c->textId=1; *c->panelKind=4; *c->panelWindow=WindowCity;
            *c->panelX=*c->anchorX; *c->panelY=*c->anchorY;
            *c->redraw=2;
            return 1;
        }
        v=*c->cityPanelMode;
        if (v!=0 && v!=1) return 0;
        image=*c->imageFocus;
        if (image==20) {
            *c->textId=*c->submenuFocus ? Add32(*c->submenuFocus,0x2b) : (v==0?20:12);
            break;
        }
        if (Between(image,10,29)) { *c->textId=v==0?image:12; break; }
        if (Between(image,30,49)) {
            if (v!=0 || image!=45 || *c->suppressImage45==0) *c->textId=Sub32(image,10);
            break;
        }
        if (v==0 && Between(image,50,69)) { *c->textId=Sub32(image,9); break; }
        if (v==0 && *c->focusA0) { *c->textId=0x24; break; }
        if (*c->focusA8) { *c->textId=Add32(*c->focusA8,0x32); break; }
        if (*c->focus9c) { *c->textId=Add32(*c->focus9c,0x3c); break; }
        {
            int32_t tile=*c->hoverTile, id;
            int16_t type;
            if (!tile || (*c->overlay!=OverlayNone && *c->overlay!=OverlayHideCliffs)) goto reset;
            id=c->buildingGrid[tile];
            if (c->terrainGrid[tile]&0x40u) goto reset;
            /* Native reads the type before testing the ID. */
            type=c->buildings[id].buildingType;
            if (type==FestivalSquare || id<=0 || (type!=TownPalace && type!=VillagePalaceUp && type!=TownPalaceUp && type!=CityPalace)) goto reset;
            *c->panelAux=*c->anchorAux;
            *c->panelKind=2; *c->redraw=2; *c->textId=1; *c->panelWindow=WindowCity;
            *c->panelX=*c->anchorX; *c->panelY=*c->anchorY;
            return 1;
        }
    case WindowAdvisors:
        image=*c->imageFocus;
        if (Between(image,10,24)) { *c->textId=Add32(image,0x3d); break; }
        if (Between(image,25,29)) { *c->textId=Sub32(image,0x18); break; }
        focus=*c->focus;
        switch(*c->advisor) {
        case AdvisorLabor:
            if (focus) *c->textId=0x5c;
            else if (*c->arrowFocus) *c->textId=0x5d;
            else goto reset;
            break;
        case AdvisorPolitical:
            if (focus==2) {
                const ScenarioPlayerRuntime *p=(const ScenarioPlayerRuntime *)(const void *)c->playerRecords+*c->currentPlayer;
                if (!p->salaryEnabled) return 0;
            } else if (focus==0) goto reset;
            else if (focus>2) {
                if (focus!=3) goto reset;
                *c->textId=0x85; break;
            }
            *c->textId=Add32(focus,0x5f); break;
        case AdvisorRatings: if (!Between(focus,1,4)) goto reset; *c->textId=Add32(focus,0x67); break;
        case AdvisorMilitary: if (focus!=19) goto reset; *c->textId=0x90; break;
        case AdvisorNavy: if (focus!=19) goto reset; *c->textId=0x8f; break;
        case AdvisorTrade:
            if (focus==3) {
                *c->panelKind=3; *c->panelX=*c->anchorX; *c->redraw=2;
                *c->textId=1; *c->panelWindow=WindowAdvisors; *c->panelAux=*c->anchorAux; *c->panelY=*c->anchorY;
                return 1;
            }
            if (focus==1) *c->textId=0x6c;
            else if (focus==2) *c->textId=0x2a;
            else if (focus==0) goto reset;
            else *c->textId=0x6d;
            break;
        case AdvisorPopulation: if (!focus) goto reset; *c->textId=0x71; break;
        case AdvisorReligion: if (!focus) goto reset; *c->textId=0x72; break;
        case AdvisorFinance: if (!*c->arrowFocus) goto reset; *c->textId=0x7a; break;
        default: goto reset;
        }
        break;
    case WindowLaborPriority:
        focus=*c->focus; if (!focus) goto reset;
        *c->textId=focus==1?0x5e:0x5f; break;
    case WindowDonate:
        focus=*c->focus;
        if (focus==1) *c->textId=100;
        else if (focus==2) *c->textId=0x65;
        else if (focus) *c->textId=0x66;
        else if (*c->arrowFocus) *c->textId=0x67;
        else goto reset;
        break;
    case WindowFestival: case WindowHoldFestival:
        image=*c->imageFocus;
        if (image==10) *c->textId=1;
        else if (image==11) *c->textId=2;
        else if (image==12) *c->textId=0x73;
        else if (image==13) *c->textId=0x74;
        else {
            focus=*c->focus;
            if (!Between(focus,1,5)) goto reset;
            /* A zero count leaves the previous tooltip ID untouched. */
            if (c->festivalCounts[focus-1]) *c->textId=Add32(focus,0x74);
        }
        break;
    case WindowBuildingInfo:
        v=*c->buildingInfoKind; image=*c->imageFocus;
        if (Between(image,10,29)) { *c->textId=Sub32(image,9); break; }
        if (v==4 || v==5 || v==6) break; /* Retain old text. */
        if (Between(image,40,54)) { *c->textId=c->buildingButtonText[image]; break; }
        if (v!=2 || !Between(c->buildings[*c->buildingInfoId].buildingType,10,29) || !*c->focus) goto reset;
        *c->textId=0x7b; break;
    case WindowFileDialog: case WindowMapFileDialog: return 0;
    case WindowWorldMap: case WindowEditorEmpireMap: {
        uint8_t flag=0; /* output-only in the existing trade tooltip owners */
        v=window==WindowWorldMap?c->empireResource(c->user,&flag):c->editorResource(c->user,&flag);
        if (v) v=Add32(v,0x85);
        else {
            image=*c->imageFocus;
            if (image==12) v=0x46;
            else if (Between(image,10,29)) v=Sub32(image,9);
            else if (window==WindowEditorEmpireMap) {
                focus=*c->focus;
                if (Between(focus,1,8)) v=Add32(focus,0x9d);
                else if (focus==10) v=0xa6;
                else goto resetFresh;
            } else goto resetFresh;
        }
        /* Native reloads clock and window after the callback, not elapsed. */
        now=*c->clockMs; window=*c->window; *c->textId=v;
        break;
    }
    case WindowMessageList:
        image=*c->imageFocus;
        if (image==10) *c->textId=1;
        else if (image==11) *c->textId=2;
        else {
            focus=*c->focus;
            if (!focus) goto reset;
            v=Add32(Sub32(*c->messageFirst,1),focus);
            *c->messageSelected=v;
            if (v>=*c->messageCount) goto reset;
        }
        break;
    case WindowMessageDialog:
        if (*c->imageFocus==11) {
            /* Native reads a menu word, but the result is discarded. */
            const volatile uint8_t *p=c->menuRecords+(ptrdiff_t)*c->menuRecordId*80;
            *c->lastMs=now;
            (void)p[0]; (void)p[1];
            return 0;
        }
        goto reset;
    case WindowEditorTradePrices:
        v=c->briefingResource(c->user);
        if (!v) goto resetFresh;
        now=*c->clockMs; window=*c->window; *c->textId=Add32(v,0x85); break;
    default: goto reset;
    }
    if (*c->mode!=2) { *c->lastMs=now; *c->textId=0; return 0; }
    if (elapsed<150) { *c->textId=0; return 0; }
    *c->panelX=*c->anchorX; *c->panelAux=*c->anchorAux;
    *c->panelWindow=window; *c->panelY=*c->anchorY;
    *c->panelReset=0; *c->panelKind=0;
    if (!*c->redraw) *c->redraw=2;
    return 1;
resetFresh:
    now=*c->clockMs;
reset:
    *c->lastMs=now;
    return 0;
}
