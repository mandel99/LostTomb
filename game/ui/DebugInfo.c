#include "ui/DebugInfo.h"
#include "walker/WalkerTypeIds.h"
#include "ui/MessageActions.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
#include "walker/WalkerMotionIds.h"

static void Center(const DebugInfoText *c, const char *text,
    int32_t x, int32_t y, int32_t width, int32_t font, uint32_t color)
{
    BitmapTextCenteredNativeContext drawing = *c->centered;
    if (font == *c->smallImage) drawing.font = c->smallFont;
    BitmapTextDrawCenteredNative(&drawing,
        (const uint8_t *)text, x, y, width, font, (uint16_t)color);
}
static void Number(const DebugInfoText *c, int32_t value, char prefix,
    const char *suffix, int32_t x, int32_t y, int32_t font, uint32_t color,
    int32_t originX, int32_t originY)
{
    UiTextDrawNumber(c->ui,c->smallFont,value,prefix,suffix,
        x,y,font,(uint16_t)color,originX,originY);
}
static const char sEvolveInfoF3005F8C58[] = "Evolve info (F3)";
static const char sBarb005F8BC8[] = " = barb";
static const char sEver005F8C18[] = " = ever";
static const char sEvolveError005F8BDC[] = " = evolve error";
static const char sLastBuilding005F8C20[] = " = last building";
static const char sMonth005F8C3C[] = " = month";
static const char sNoOfConnects005F8C04[] = " = no of connects";
static const char sRoutings005F8BD0[] = " = routings";
static const char sTick005F8C50[] = " = tick";
static const char sTotalConnections005F8BEC[] = " = total connections";
static const char sWeek005F8C48[] = " = week";
static const char sYear005F8C34[] = " = year";
static const char field005E0400[] = ",";
static const char field005F8EC0[] = "x,y";
static const char sFigs005F8EF4[] = " Figs";
static const char sWalkerInfoF1005F8F14[] = "Figure info (F1)";
static const char sNotWatchingAWalker005F8EFC[] = "Not watching a figure";
static const char sAgentFor005F8E98[] = " = agent_for ";
static const char sDockers005F8E60[] = " = dockers ";
static const char sWalkerNo005F8ED0[] = " = figure no";
static const char sGhost005F8E6C[] = " = ghost ";
static const char sImmigrantTo005F8E84[] = " = immigrant_to ";
static const char sPeople005F8E78[] = " = people ";
static const char sRuler005F8EC4[] = " = ruler";
static const char sFreeRouteSlots005F8EE0[] = " free route slots";
static const char sMapXY005F8EB4[] = " map x,y";
static const char sXYBits005F8EA8[] = "x,y bits";

/* Complete existing C reuse: native00534DF0. */
void DebugEvolutionDraw(const DebugEvolutionContext *s)
{
  const DebugInfoText *const c=s->text;
  int32_t panelY;
  int32_t errorColor;

  if ((*s->enabled) == 1) {
    panelY = (*c->originY) * 2;
    PanelBlocksDraw(c->panel,6,0,panelY + 0xdc,0xc,0xf,1);
    Center(c,sEvolveInfoF3005F8C58,0,panelY + 0xe2,0xc0,(*c->normalImage),0xffff);
    Number(c,(*s->tick),0x40,sTick005F8C50,8,panelY + 0xf6,(*c->smallImage),0x3efa,(*c->originX)
                 ,(*c->originY));
    Number(c,(*s->day),0x40,sWeek005F8C48,0x6e,panelY + 0xf6,(*c->smallImage),0x3efa,
                 (*c->originX),(*c->originY));
    Number(c,(*s->month),0x40,sMonth005F8C3C,8,panelY + 0x104,(*c->smallImage),0x3efa,
                 (*c->originX),(*c->originY));
    Number(c,(*s->year),0x40,sYear005F8C34,0x6e,panelY + 0x104,(*c->smallImage),0x3efa,
                 (*c->originX),(*c->originY));
    Number(c,(*s->buildingBound),0x40,sLastBuilding005F8C20,8,panelY + 0x112,(*c->smallImage),0x3efa,
                 (*c->originX),(*c->originY));
    Number(c,(*s->buildingsEver),0x40,sEver005F8C18,0x6e,panelY + 0x112,(*c->smallImage),0x3efa,
                 (*c->originX),(*c->originY));
    Number(c,(*s->connectionCount) + -1,0x40,sNoOfConnects005F8C04,8,panelY + 0x120,(*c->smallImage),
                 0x3efa,(*c->originX),(*c->originY));
    Number(c,(*s->totalConnections),0x40,sTotalConnections005F8BEC,8,panelY + 0x13c,(*c->smallImage),
                 0x3efa,(*c->originX),(*c->originY));
    errorColor = ((0u - (uint32_t)((*s->error) != 0)) & 0xb906) + 0x3efa;
    Number(c,(*s->error),0x40,sEvolveError005F8BDC,8,panelY + 0x14a,(*c->smallImage),errorColor,
                 (*c->originX),(*c->originY));
    Number(c,(*s->routings),0x40,sRoutings005F8BD0,8,panelY + 0x158,(*c->smallImage),errorColor,
                 (*c->originX),(*c->originY));
    Number(c,(*s->barbarians),0x40,sBarb005F8BC8,8,panelY + 0x166,(*c->smallImage),errorColor,(*c->originX)
                 ,(*c->originY));
  }
  return;
}

static void WalkerNumber(const DebugInfoText *c, int32_t value,
    const char *suffix, int32_t x, int32_t y)
{
    Number(c,value,'@',suffix,x,y,*c->smallImage,0x3efa,
        *c->originX,*c->originY);
}

/* Complete typed reuse of native00536120, including sticky watched selection. */
void DebugWalkerDraw(const DebugWalkerContext *s)
{
    if (*s->enabled != 1) return;
    const DebugInfoText *const c = s->text;
    const int32_t panelY = *c->originY * 2;
    PanelBlocksDraw(c->panel,6,0,panelY+0xdc,12,15,1);
    *s->selectedGrid = CityViewMouseToGridOffset(s->city->state,
        s->city->projection,s->hit,*s->mouseX,*s->mouseY);
    if (*s->selectedGrid == 0) *s->watched = 0;
    else if (s->walkerHeads[*s->selectedGrid] != 0)
        *s->watched = s->walkerHeads[*s->selectedGrid];
    Center(c,sWalkerInfoF1005F8F14,0,panelY+0xe2,192,*c->normalImage,0xffff);
    if (*s->watched == 0) {
        Center(c,sNotWatchingAWalker005F8EFC,0,panelY+0xf4,192,
            *c->normalImage,0xffff);
        WalkerNumber(c,*s->count,sFigs005F8EF4,8,panelY+0x10c);
        WalkerNumber(c,*s->ever,sEver005F8C18,110,panelY+0x10c);
        const int32_t freeRoutes = MessageCountEmptySlots(s->routeSlots);
        WalkerNumber(c,freeRoutes,sFreeRouteSlots005F8EE0,8,panelY+0x118);
        return;
    }
    /* Native colours the walker number red unless the walker state is 1. */
    Number(c,*s->watched,'@',sWalkerNo005F8ED0,8,panelY+0xf4,*c->smallImage,
        s->walkers[*s->watched].state!=WalkerStateAlive?0xf800:0x3efa,*c->originX,*c->originY);
    WalkerNumber(c,s->walkers[*s->watched].owner,sRuler005F8EC4,110,panelY+0xf4);
    BitmapTextDrawState *const text = c->ui->drawing;
    *text->cursorX = 0;
    WalkerNumber(c,s->walkers[*s->watched].crossCountryX,
        field005E0400,8,panelY+0x10c);
    WalkerNumber(c,s->walkers[*s->watched].crossCountryY,
        field005F8EC0,*text->cursorX+8,panelY+0x10c);
    *text->cursorX = 0;
    WalkerNumber(c,s->walkers[*s->watched].x,field005E0400,100,panelY+0x10c);
    WalkerNumber(c,s->walkers[*s->watched].y,sMapXY005F8EB4,
        *text->cursorX+100,panelY+0x10c);
    *text->cursorX = 0;
    WalkerNumber(c,(uint8_t)s->walkers[*s->watched].crossCountryX & 15,
        field005E0400,8,panelY+0x124);
    WalkerNumber(c,(uint8_t)s->walkers[*s->watched].crossCountryY & 15,
        sXYBits005F8EA8,*text->cursorX+8,panelY+0x124);
    *text->cursorX = 0;
    WalkerNumber(c,s->walkers[*s->watched].buildingId,
        sAgentFor005F8E98,8,panelY+0x130);
    WalkerNumber(c,s->walkers[*s->watched].relatedBuildingId5c,
        sImmigrantTo005F8E84,*text->cursorX+8,panelY+0x130);
    *text->cursorX = 0;
    WalkerNumber(c,s->walkers[*s->watched].reserved062[2],
        sPeople005F8E78,8,panelY+0x13c);
    WalkerNumber(c,s->walkers[*s->watched].isGhost,
        sGhost005F8E6C,*text->cursorX+8,panelY+0x13c);
    int32_t dockers = 0;
    for (int32_t i=1; i<2000; ++i)
        if (s->walkers[i].state == WalkerStateAlive && s->walkers[i].type == Docker) ++dockers;
    *text->cursorX = 0;
    WalkerNumber(c,dockers,sDockers005F8E60,8,panelY+0x148);
}

_Static_assert(sizeof(WalkerQueryRecord) == 0x184 &&
    offsetof(WalkerQueryRecord,type) == 0x0a &&
    offsetof(WalkerQueryRecord,state) == 0x0e &&
    offsetof(WalkerQueryRecord,owner) == 0x0f &&
    offsetof(WalkerQueryRecord,crossCountryX) == 0x4a &&
    offsetof(WalkerQueryRecord,crossCountryY) == 0x4c &&
    offsetof(WalkerQueryRecord,buildingId) == 0x5a &&
    offsetof(WalkerQueryRecord,relatedBuildingId5c) == 0x5c &&
    offsetof(WalkerQueryRecord,reserved062) + 2 == 0x64 &&
    offsetof(WalkerQueryRecord,isGhost) == 0x65,
    "native figure debug record views");

_Static_assert(sizeof(DebugCityPlayer) == 0x49d8 &&
    offsetof(DebugCityPlayer,active) == 2 &&
    offsetof(DebugCityPlayer,population) == 0x24 &&
    offsetof(DebugCityPlayer,capacity) == 0x34 &&
    offsetof(DebugCityPlayer,spareCapacity) == 0x38 &&
    offsetof(DebugCityPlayer,births) == 0x26dc &&
    offsetof(DebugCityPlayer,deaths) == 0x26e0 &&
    offsetof(DebugCityPlayer,docks) == 0x4460 &&
    offsetof(DebugCityPlayer,nativesRestless) == 0x4594 &&
    offsetof(DebugCityPlayer,mission) == 0x459c &&
    offsetof(DebugCityPlayer,wineSources) == 0x46a4 &&
    offsetof(HouseModel,health) == 0x24,
    "native city player and house model views");

static const char cityText005f8bc0[] = "Pop is ";
static const char cityText005f8bb4[] = "  tot cap  ";
static const char cityText005f8ba4[] = "  spare cap  ";
static const char cityText005f8b98[] = "  births  ";
static const char cityText005f8b8c[] = "  deaths  ";
static const char cityText005f8b7c[] = "  in houses ";
static const char cityText005f8b6c[] = "nof_docks=  ";
static const char cityText005f8b58[] = "docks_list=  ";
static const char cityText005f8b40[] = "wine sources =  ";
static const char cityText005f8b30[] = " MAP ROTATION";
static const char cityText005f8b24[] = " map_style";
static const char cityText005f8b0c[] = " natives_are_restless";
static const char cityText005f8af8[] = " mission_in_place";
static const char cityText005f8aec[] = " was_in_int";
static const char cityText005f8ae0[] = " was_in_set";
static const char cityText005f8ad0[] = " alert_messages";
static const char cityText005f8ab4[] = " last_alert_message_shown";
static const char cityText005f8a94[] = "Auto removed man mades tiles";
static const char cityText005f8a84[] = " test_value1a";
static const char cityText005f8a74[] = " test_value2a";
static const char cityText005f8a64[] = " test_value3a";
static const char cityText005f8a54[] = " test_value4a";
static const char cityText005f8a48[] = " mouse_x";
static const char cityText005f8a3c[] = " mouse_y";
static const char cityText005f8a2c[] = " mouse_movement";
static const char cityText005f8a1c[] = " side_panel_x1";
static const char cityText005f8a04[] = " building_in_progress";
static const char cityText0057c048[] = " ";
static const char cityText005f8b68[] = "   ";
static const char cityText005f8b54[] = ",  ";

static void Plain(const DebugInfoText *c,const char *text,
    int32_t x,int32_t y,int32_t font,uint32_t color)
{
    BitmapTextDrawNative(c->smallFont,c->ui->drawing,
        (const uint8_t *)text,x,y,font,(uint16_t)color);
}
/* Native00534610. The house recalculation intentionally uses currentPlayer
 * inside every active player row, exactly as the executable does. */
void DebugCityDraw(const DebugCityContext *s)
{
  const DebugInfoText *const c=s->text;
  int iVar1;
  DebugCityPlayer *player;
  int y;
  int local4;

  if ((*s->enabled) == 1) {
    player = &s->players[1];
    y = 0x5e;
    do {
      local4 = 0xffff;
      *c->ui->drawing->cursorX = 0;
      if (player->active == 1) {
        iVar1 = y + -0xe;
        *c->ui->drawing->cursorX = 0;
        Plain(c,cityText005f8bc0,8,iVar1,(*c->smallImage),0xffff);
        Number(c,player->population,'@',cityText0057c048,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Plain(c,cityText005f8bb4,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff);
        Number(c,player->capacity,'@',cityText0057c048,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff,(*c->originX),
                   (*c->originY));
        Plain(c,cityText005f8ba4,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff);
        Number(c,player->spareCapacity,'@',cityText0057c048,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Plain(c,cityText005f8b98,8,y,(*c->smallImage),0xffff);
        Number(c,player->births,'@',cityText0057c048,*c->ui->drawing->cursorX + 8,y,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Plain(c,cityText005f8b8c,*c->ui->drawing->cursorX + 8,y,(*c->smallImage),0xffff);
        Number(c,player->deaths,'@',cityText0057c048,*c->ui->drawing->cursorX + 8,y,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        iVar1 = HousePopulationCalculateTypes(s->buildings,*s->highestBuilding,&s->players[*s->currentPlayer].houses);
        if (iVar1 != player->population) {
          local4 = 0xf800;
        }
        Plain(c,cityText005f8b7c,*c->ui->drawing->cursorX + 8,y,(*c->smallImage),(uint16_t)local4);
        Number(c,iVar1,'@',cityText0057c048,*c->ui->drawing->cursorX + 8,y,(*c->smallImage),(uint16_t)local4,
                   (*c->originX),(*c->originY));
        iVar1 = y + 0xe;
        *c->ui->drawing->cursorX = 0;
        Plain(c,cityText005f8b6c,8,iVar1,(*c->smallImage),0xffff);
        Number(c,(*s->dockCount),'@',cityText005f8b68,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Plain(c,cityText005f8b58,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff);
        local4 = 0;
        do {
          Number(c,s->players[*s->currentPlayer].docks[local4],'@'
                     ,cityText005f8b54,*c->ui->drawing->cursorX + 4,iVar1,(*c->smallImage),0xffff,(*c->originX),
                     (*c->originY));
          local4 = local4 + 1;
        } while (local4 < 10);
        *c->ui->drawing->cursorX = 0;
        Plain(c,cityText005f8b40,8,y + 0x1c,(*c->smallImage),0xffff);
        Number(c,s->players[*s->currentPlayer].wineSources,'@',cityText005f8b68,
                   *c->ui->drawing->cursorX + 8,y + 0x1c,(*c->smallImage),0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->orientation),'@',cityText005f8b30,8,y + 0x2a,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->mapStyle),'@',cityText005f8b24,8,y + 0x38,(*c->smallImage),0xffff,(*c->originX)
                   ,(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,s->players[*s->currentPlayer].nativesRestless,'@',
                   cityText005f8b0c,8,y + 0x46,(*c->smallImage),0xffff,(*c->originX),
                   (*c->originY));
        Number(c,s->players[*s->currentPlayer].mission,'@',
                   cityText005f8af8,*c->ui->drawing->cursorX + 0x6c,y + 0x46,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->wasInInt),'@',cityText005f8aec,8,y + 0x54,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Number(c,(*s->wasInSet),'@',cityText005f8ae0,*c->ui->drawing->cursorX + 0x6c,y + 0x54,(*c->smallImage),
                   0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->alertCount),'@',cityText005f8ad0,8,y + 0x62,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Number(c,(*s->lastAlert),'@',cityText005f8ab4,*c->ui->drawing->cursorX + 0x6c,y + 0x62,
                   (*c->smallImage),0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->removedTiles),'@',cityText005f8a94,8,y + 0x70,(*c->smallImage),
                   0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->test1),'@',cityText005f8a84,8,y + 0x7e,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Number(c,(*s->test2),'@',cityText005f8a74,*c->ui->drawing->cursorX + 0x6c,y + 0x7e,(*c->smallImage)
                   ,0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->test3),'@',cityText005f8a64,8,y + 0x8c,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Number(c,(*s->test4),'@',cityText005f8a54,*c->ui->drawing->cursorX + 0x6c,y + 0x8c,(*c->smallImage)
                   ,0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->mouseX),'@',cityText005f8a48,8,y + 0x9a,(*c->smallImage),0xffff,(*c->originX),
                   (*c->originY));
        Number(c,(*s->mouseY),'@',cityText005f8a3c,*c->ui->drawing->cursorX + 0x6c,y + 0x9a,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->mouseMovement),'@',cityText005f8a2c,8,y + 0xa8,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Number(c,(*s->sidebarX),'@',cityText005f8a1c,*c->ui->drawing->cursorX + 0x6c,y + 0xa8,
                   (*c->smallImage),0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->buildingInProgress),'@',cityText005f8a04,8,y + 0xb6,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
      }
      y = y + 0x32;
      ++player;
    } while (y < 0x1bd);
  }
  return;
}



enum debugTextColor {
    DebugColorLabel = 0xffff,
    DebugColorValue = 0x3EFA,
    DebugColorWarning = 0xf800,
};

enum debugNumberPrefix {
    DebugNumberPrefixHouseModel = '(',
    DebugNumberPrefixGrid = ' ',
};

enum debugPanelLayout {
    DebugPanelWidth = 192,
    DebugPanelWidthBlocks = 12,
    DebugPanelHeightBlocks = 15,
    DebugBuildingPanelHeightBlocks = 19,
    DebugPanelStyle = 1,
    DebugPanelY = 220,
    DebugBuildingPanelY = 156,
    DebugColumnLeft = 8,
    DebugColumnRight = 100,
    DebugColumnRightWide = 108,
    DebugColumnRightFar = 110,
    DebugHouseColumn2 = 50,
    DebugHouseColumn4 = 150,
    DebugHouseColumn5 = 200,
};


static void BuildingDrawnobuildinginfo(const DebugBuildingContext *s, int32_t y);
static void BuildingTitle(const DebugBuildingContext *s, const char *text, int32_t y, int32_t font, int32_t color);
static void BuildingDrawgoods(const DebugBuildingContext *s, const int16_t *inventory, int32_t y);
static void BuildingDrawentertainmentinfo(const DebugBuildingContext *s, const DebugBuilding *b, int32_t y);
static void BuildingDrawhouseinfo(const DebugBuildingContext *s, const DebugBuilding *b, int32_t y);
static void BuildingDrawbuildingstock(const DebugBuildingContext *s, const DebugBuilding *b, int32_t y);
static int32_t BuildingShowsrawmaterials(int32_t type);
static void BuildingNum(const DebugBuildingContext *s, int32_t value, const char *label, int32_t x, int32_t y, int32_t color);
static void BuildingHousemodelvalue(const DebugBuildingContext *s, int32_t value, int32_t x, int32_t y);
static void BuildingLabel(const DebugBuildingContext *s, const char *text, int32_t x, int32_t y, int32_t color);
void DebugBuildingDraw(const DebugBuildingContext *s);

static void BuildingDrawnobuildinginfo(const DebugBuildingContext *s, int32_t y)
{
    const DebugInfoText *const c = s->text;
    BuildingTitle(s, "Not over a building", y + 120, (*c->smallImage), DebugColorValue);
    BuildingNum(s, (*s->selectedGrid), " = over ptr", DebugColumnLeft, y + 140, DebugColorLabel);
    UiTextDrawCenteredLanguage(c->ui,c->smallFont,
        16, (*s->gridOverlay), DebugColumnLeft, y + 160, DebugPanelWidth, (*c->smallImage), DebugColorLabel, (*c->originX), (*c->originY));
    BuildingNum(s, (*s->undoReady), " = undo_ready", DebugColumnLeft, y + 180, DebugColorLabel);
    BuildingNum(s, (*s->undoAvailable), " = undo_valid", DebugColumnLeft, y + 200, DebugColorLabel);
    BuildingNum(s, (*s->undoCount), " = undo_buildings", DebugColumnLeft, y + 220, DebugColorLabel);
    BuildingNum(s, s->buildings[s->undoIds[0]].state, " = alive", DebugColumnLeft, y + 240, DebugColorLabel);
    BuildingNum(s, s->undoBuildings[0].state, " = alive", DebugColumnRight, y + 240, DebugColorLabel);
    *c->ui->drawing->cursorX = 0;
    for (int32_t direction = WalkerDirectionTop; direction < 8; direction++) {
        BuildingNum(s, s->waterRouting[(*s->selectedGrid) + s->directionDeltas[direction]], ",", *c->ui->drawing->cursorX + 8, y + 260, DebugColorValue);
    }
    BuildingNum(s, (*s->redraw), " = redraw", DebugColumnRight, y + 280, DebugColorLabel);
}

static void BuildingTitle(const DebugBuildingContext *s, const char *text, int32_t y, int32_t font, int32_t color)
{
    const DebugInfoText *const c = s->text;
    Center(c, text, 0, y, DebugPanelWidth, font, color);
}

static void BuildingDrawgoods(const DebugBuildingContext *s, const int16_t *inventory, int32_t y)
{
    const DebugInfoText *const c = s->text;
    *c->ui->drawing->cursorX = 0;
    BuildingNum(s, inventory[0], " ,", DebugColumnLeft, y, DebugColorValue);
    BuildingNum(s, inventory[9], " ,", *c->ui->drawing->cursorX + 8, y, DebugColorValue);
    BuildingNum(s, inventory[11], " ,", *c->ui->drawing->cursorX + 8, y, DebugColorValue);
    BuildingNum(s, inventory[10], " ,", *c->ui->drawing->cursorX + 8, y, DebugColorValue);
    BuildingNum(s, inventory[8], " goods", *c->ui->drawing->cursorX + 8, y, DebugColorValue);
}

static void BuildingDrawentertainmentinfo(const DebugBuildingContext *s, const DebugBuilding *b, int32_t y)
{
    const DebugInfoText *const c = s->text;
    BuildingNum(s, b->data.entertainment.numShows, " shows", DebugColumnLeft, y, DebugColorValue);
    *c->ui->drawing->cursorX = 0;
    BuildingNum(s, b->data.entertainment.showDaysLeft[0], ", ", DebugColumnRightWide, y, DebugColorValue);
    BuildingNum(s, b->data.entertainment.showDaysLeft[1], "  ", *c->ui->drawing->cursorX + DebugColumnRightWide, y, DebugColorValue);
    BuildingNum(s, b->data.entertainment.showDaysLeft[2], "  ", *c->ui->drawing->cursorX + DebugColumnRightWide, y, DebugColorValue);
}

static void BuildingDrawhouseinfo(const DebugBuildingContext *s, const DebugBuilding *b, int32_t y)
{
    const DebugInfoText *const c = s->text;
    const DebugBuildingHouse *house = &b->data.house;
    int32_t servicesY = y + 192;
    *c->ui->drawing->cursorX = 0;
    BuildingNum(s, house->juggler, "th", DebugColumnLeft, servicesY, DebugColorValue);
    *c->ui->drawing->cursorX = 0;
    BuildingNum(s, house->musician, ",", DebugHouseColumn2, servicesY, DebugColorValue);
    *c->ui->drawing->cursorX = 0;
    BuildingNum(s, house->dancer, " ", DebugColumnRight, servicesY, DebugColorValue);
    *c->ui->drawing->cursorX = 0;
    BuildingNum(s, house->senet, "hi", DebugHouseColumn4, servicesY, DebugColorValue);
    *c->ui->drawing->cursorX = 0;
    BuildingNum(s, house->zoo, "hi", DebugHouseColumn5, servicesY, DebugColorValue);
    int32_t levelsY = y + 240;
    BuildingNum(s, house->entertainment, " en", DebugColumnLeft, levelsY, DebugColorValue);
    BuildingNum(s, house->education, " ed", DebugHouseColumn2, levelsY, DebugColorValue);
    BuildingNum(s, house->health, " he", DebugColumnRight, levelsY, DebugColorValue);
    BuildingNum(s, house->numGods, " re", DebugHouseColumn4, levelsY, DebugColorValue);
    int32_t modelY = y + 252;
    const HouseModel *model = &s->models[b->subtype];
    BuildingHousemodelvalue(s, model->entertainment, DebugColumnLeft, modelY);
    BuildingHousemodelvalue(s, model->education, DebugHouseColumn2, modelY);
    BuildingHousemodelvalue(s, model->religion, DebugColumnRight, modelY);
    BuildingHousemodelvalue(s, model->health, DebugHouseColumn4, modelY);
}

static void BuildingDrawbuildingstock(const DebugBuildingContext *s, const DebugBuilding *b, int32_t y)
{
    const DebugInfoText *const c = s->text;
    if (b->type == WaterLift) {
        *c->ui->drawing->cursorX = 0;
        BuildingLabel(s, "aqua links", DebugColumnLeft, y, DebugColorValue);
        for (int32_t i = 0; i < (int32_t) (sizeof(b->data.waterLift.aqueductLinks) / sizeof(b->data.waterLift.aqueductLinks[0])); i++) {
            BuildingNum(s, b->data.waterLift.aqueductLinks[i], " ", *c->ui->drawing->cursorX + 8, y, DebugColorValue);
        }
    } else if (b->type == Granary || b->type == GranaryUp) {
        *c->ui->drawing->cursorX = 0;
        BuildingLabel(s, "food", DebugColumnLeft, y, DebugColorValue);
        for (int32_t i = 0; i < 7; i++) {
            BuildingNum(s, b->data.granary.resourceStored[i], " ", *c->ui->drawing->cursorX + 8, y, DebugColorValue);
            *c->ui->drawing->cursorX = *c->ui->drawing->cursorX - 4;
        }
    } else if (BuildingShowsrawmaterials(b->type)) {
        *c->ui->drawing->cursorX = 0;
        BuildingLabel(s, "raw_materials", DebugColumnLeft, y, DebugColorValue);
        BuildingNum(s, b->loadsStored, " ", *c->ui->drawing->cursorX + 8, y, DebugColorValue);
    }
}

static int32_t BuildingShowsrawmaterials(int32_t type)
{
    if (type >= 110 && type <= Potter) {
        return 1;
    }
    switch (type) {
        case SenetHouse:
        case Mortuary:
        case ScribalSchool:
        case Library:
        case Shipwright:
        case Jeweler:
        case CarpentersGuild:
        case BricklayersGuild:
        case VillagePalaceUp:
        case TownPalaceUp:
        case CityPalace:
        case CattleRanch:
        case PapyrusMaker:
        case Brickworks:
        case ChariotMaker:
        case Zoo:
        case ArtisansGuild:
        case LampMaker:
        case PaintMaker:
            return 1;
        default:
            return 0;
    }
}

static void BuildingNum(const DebugBuildingContext *s, int32_t value, const char *label, int32_t x, int32_t y, int32_t color)
{
    const DebugInfoText *const c = s->text;
    Number(c,value, '@', label, x, y, (*c->smallImage), color, (*c->originX), (*c->originY));
}

static void BuildingHousemodelvalue(const DebugBuildingContext *s, int32_t value, int32_t x, int32_t y)
{
    const DebugInfoText *const c = s->text;
    Number(c,value, DebugNumberPrefixHouseModel, ")", x, y, (*c->smallImage), DebugColorValue, (*c->originX), (*c->originY));
}

static void BuildingLabel(const DebugBuildingContext *s, const char *text, int32_t x, int32_t y, int32_t color)
{
    const DebugInfoText *const c = s->text;
    Plain(c, text, x, y, (*c->smallImage), color);
}

void DebugBuildingDraw(const DebugBuildingContext *s)
{
    const DebugInfoText *const c = s->text;
    if ((*s->enabled) != 1) {
        return;
    }
    int32_t y = ((*c->originY) * 2) + DebugBuildingPanelY;
    PanelBlocksDraw(c->panel,6, 0, y, DebugPanelWidthBlocks, DebugBuildingPanelHeightBlocks, DebugPanelStyle);
    (*s->selectedGrid) = CityViewMouseToGridOffset(s->city->state,s->city->projection,s->hit,*s->mouseX,*s->mouseY);
    int32_t id = (*s->selectedGrid) == 0 ? 0 : s->buildingIds[(*s->selectedGrid)];
    BuildingTitle(s, "Building info (F4)", y + 6, (*c->normalImage), DebugColorLabel);
    if (id == 0) {
        BuildingDrawnobuildinginfo(s, y);
        return;
    }
    const DebugBuilding *b = &s->buildings[id];
    BuildingNum(s, id, " = building no", DebugColumnLeft, y + 24, b->state != BuildingStateInUse ? DebugColorWarning : DebugColorValue);
    BuildingNum(s, b->type, " = type", DebugColumnLeft, y + 60, DebugColorValue);
    BuildingNum(s, b->subtype, " = sub_type", DebugColumnRight, y + 60, DebugColorValue);
    BuildingDrawbuildingstock(s, b, y + 72);
    BuildingNum(s, b->housePopulation, " = pop", DebugColumnLeft, y + 84, DebugColorValue);
    BuildingNum(s, b->loadsStored, " = goods", DebugColumnRight, y + 84, DebugColorValue);
    BuildingNum(s, b->housesCovered, " = acc", DebugColumnLeft, y + 96, DebugColorValue);
    BuildingNum(s, b->percentageHousesCovered, " = rel", DebugColumnRight, y + 96, DebugColorValue);
    BuildingNum(s, b->immigrantWalkerId, " = immigrant", DebugColumnLeft, y + 108, DebugColorValue);
    if (b->walkerId2 != 0) {
        BuildingNum(s, b->walkerId2, " = SUB agent", DebugColumnRight, y + 108, DebugColorValue);
    } else if (b->walkerId != 0) {
        BuildingNum(s, b->walkerId, " = agent", DebugColumnRight, y + 108, DebugColorValue);
    }
    BuildingNum(s, b->distanceFromEntry, " = rome", DebugColumnLeft, y + 120, DebugColorValue);
    BuildingNum(s, b->roadNetworkId, " = roadnet", DebugColumnRight, y + 120, DebugColorValue);
    BuildingNum(s, b->housePopulationRoom, " = spare room", DebugColumnLeft, y + 132, DebugColorValue);
    BuildingNum(s, b->damageRisk, " = damage", DebugColumnRight, y + 132, DebugColorValue);
    if (b->hasWaterAccess != 0) {
        BuildingNum(s, b->hasWaterAccess, " = water sup", DebugColumnLeft, y + 144, DebugColorValue);
    } else if (b->hasWellAccess != 0) {
        BuildingNum(s, b->hasWellAccess, " = well sup", DebugColumnLeft, y + 144, DebugColorValue);
    } else {
        BuildingNum(s, 0, " = no water", DebugColumnLeft, y + 144, DebugColorValue);
    }
    BuildingNum(s, b->waterDependency, " = water dep", DebugColumnRight, y + 144, DebugColorValue);
    BuildingNum(s, b->unreachableTicks, " = no contact with rome", DebugColumnLeft, y + 156, DebugColorValue);
    BuildingNum(s, b->numWorkers, " = employees", DebugColumnRight, y + 168, DebugColorValue);
    BuildingNum(s, b->houseTaxCoverage, " = tax cvr", DebugColumnLeft, y + 180, DebugColorValue);
    BuildingNum(s, b->houseHighestPopulation, " = max pop", DebugColumnRight, y + 180, DebugColorValue);
    int32_t isHouse = b->houseSize != 0;
    if (isHouse) {
        BuildingDrawhouseinfo(s, b, y);
    } else {
        BuildingDrawentertainmentinfo(s, b, y + 192);
    }
    BuildingNum(s, (*s->selectedGrid), " = over ptr", DebugColumnLeft, y + 204, DebugColorLabel);
    if (isHouse) {
        BuildingDrawgoods(s, b->data.house.inventory, y + 220);
    } else if (b->type == Bazaar || b->type == BazaarUp) {
        BuildingDrawgoods(s, b->data.market.inventory, y + 220);
    }
}
