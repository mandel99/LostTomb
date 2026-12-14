#include "ui/CityInputActions.h"
#include "ui/WindowIds.h"
#include "building/KingdomAccess.h"
#include "military/TransportBoats.h"
#include <stddef.h>
#include <string.h>
#include "building/BuildingTypeIds.h"

_Static_assert(sizeof(FormationCountRecord)==144,"formation stride");
_Static_assert(offsetof(FormationCountRecord,fields.deploymentStatus)==0x82,
    "legion selection signed field");

static int32_t SignedBits(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}
static int32_t Add(int32_t a,int32_t b)
{ return SignedBits((uint32_t)a+(uint32_t)b); }

/* Reuse of old mixed Unit00582, retaining signed SETGE at0043F057. */
uint32_t MinimapMouseGrid(Minimap *c,
    const int32_t *mouseX,const int32_t *mouseY,
    int32_t x,int32_t y,int32_t width,int32_t height)
{
    MinimapCalculateProjectionOrigin(c->view,c->projection,
        width,height,&c->originX,&c->originY);
    c->top=y;c->left=x;
    c->right=SignedBits((uint32_t)x+(uint32_t)width*2u);
    c->bottom=Add(y,height);
    c->scanY=Add(c->originY,-4);
    const int32_t end=Add(height,4);
    int32_t row=-4,pixelY=Add(y,-4);
    uint32_t phase=0;
    if(end<=-4) return 0;
    do {
        int32_t pixelX=Add(x,phase?-9:-8),col=-4;
        phase^=1u;c->scanX=Add(c->originX,-4);
        if(width>-4) do {
            if(c->scanX>=0 && c->scanX<231 &&
                c->scanY>=0 && c->scanY<457 && *mouseY==pixelY &&
                (*mouseX==pixelX || *mouseX==Add(pixelX,1))){
                c->tile=(uint32_t)c->projection->cells[c->scanY*231+c->scanX];
                return SignedBits(c->tile)<INT32_C(0x0fff0000)?c->tile:0;
            }
            pixelX=Add(pixelX,2);c->scanX=Add(c->scanX,1);col=Add(col,1);
        } while(col<width);
        pixelY=Add(pixelY,1);row=Add(row,1);c->scanY=Add(c->scanY,1);
    } while(row<end);
    return 0;
}

uint32_t MinimapSidebarClick(const MinimapClickContext *c)
{
    if(*c->hovered!=1 || (*c->leftDown==0 && *c->rightWentDown==0)) return 0;
    const int32_t y=*c->editorActive==0?59:30;
    const int32_t tile=SignedBits(MinimapMouseGrid(c->minimap,
        c->mouseX,c->mouseY,Add(*c->sidebarX,8),y,73,111));
    if(tile<=0) return 0;
    CityViewFocusTile(c->view,tile,c->focusX,c->focusY);
    return 1;
}

uint8_t CityRotateButtonInput(const CityRotateInputContext *c)
{
    const uint32_t saved=*c->tooltip;
    *c->selectedMode=0;
    ImageButtonRecord *const button=c->chrome->menuButton;
    if(ImageButtonsHandleMouse(0,0,button,1,*c->trailingTrigger,c->input)==0){
        *c->tooltip=saved;
        return 0;
    }
    const int32_t width=button->width,left=button->x,cursor=c->input->cursorX;
    *c->tooltip=20;
    const uint32_t mode=cursor<left+width/3?1u:
        cursor>=left+(width*2)/3?2u:0u;
    c->input->primaryParameter=mode;
    memcpy(button->primaryParameter,&mode,sizeof(mode));
    *c->redraw=1;
    CityMenuButtonDraw(c->chrome);
    *c->selectedMode=c->input->primaryParameter+1u;
    return 1;
}

void CityTopMenuHelp(const int32_t *hovered,
    const CityMessageQueueContext *messages,uint8_t *redraw)
{
    const int32_t selected=*hovered;
    if(selected==1) CityMessageDialogShow(messages,15,0);
    else if(selected==2) CityMessageDialogShow(messages,16,0);
    else if(selected==3) CityMessageDialogShow(messages,17,0);
    *redraw=1;
}

static int SelectionBlocked(const CitySelectionContext *c)
{
    return (*c->currentWindow==WindowCity && *c->constructionTool!=BuildingNone) ||
        *c->selectedGrid==0;
}
static int32_t SelectedTile(const CitySelectionContext *c)
{
    return SignedBits((uint32_t)*c->cursorX+(uint32_t)*c->cursorY*228u+
        (uint32_t)*c->gridStart);
}

uint32_t CitySelectLegion(const CitySelectionContext *c)
{
    if(SelectionBlocked(c)) return 0;
    const int32_t id=FormationLegionAtGridOffset(c->legionGrid,
        (uint32_t)SelectedTile(c));
    if(id<=0 || c->formations[id].fields.deploymentStatus>=0) return 0;
    if(FormationLegionIsOnShip(c->formations[id].fields.members,
        c->walkers)!=0) return 0;
    *c->selectedLegion=id;*c->currentWindow=WindowLegionCommand;*c->redraw=1;
    return 1;
}

static uint32_t SelectShip(const CitySelectionContext *c,
    int32_t id,int warship)
{
    if(warship){*c->selectedWarship=id;*c->warshipActive=1;}
    else {*c->selectedTransport=id;*c->transportActive=1;}
    *c->redraw=1;*c->currentWindow=(uint8_t)(warship?WindowWarshipCommand:0x1f);
    return 1;
}

uint32_t CitySelectWarshipLive(const CitySelectionContext *c)
{
    if(SelectionBlocked(c)) return 0;
    const int32_t tile=SelectedTile(c);
    int32_t id=WalkerFindLinkedType78(c->walkers,c->walkerHeads,tile);
    if(id>0 && c->walkers[id].requestEventId>=0) return SelectShip(c,id,1);
    for(int32_t i=0;i<8;++i){
        id=WalkerFindLinkedType78(c->walkers,c->walkerHeads,
            Add(tile,c->directionDeltas[i]));
        if(id>0 && c->walkers[id].requestEventId<0) return SelectShip(c,id,1);
    }
    return 0;
}

uint32_t CitySelectTransportLive(const CitySelectionContext *c)
{
    if(SelectionBlocked(c)) return 0;
    const int32_t tile=SelectedTile(c);
    int32_t id=WalkerFindLinkedType77(c->walkers,c->walkerHeads,tile);
    if(id>0) return SelectShip(c,id,0);
    for(int32_t i=0;i<8;++i){
        id=WalkerFindLinkedType77(c->walkers,c->walkerHeads,
            Add(tile,c->directionDeltas[i]));
        if(id>0) return SelectShip(c,id,0);
    }
    return 0;
}
