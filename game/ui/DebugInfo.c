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
static const char evolveInfoText[] = "Evolve info (F3)";
static const char barbariansText[] = " = barb";
static const char everText[] = " = ever";
static const char evolveErrorText[] = " = evolve error";
static const char lastBuildingText[] = " = last building";
static const char monthText[] = " = month";
static const char connectsText[] = " = no of connects";
static const char routingsText[] = " = routings";
static const char tickText[] = " = tick";
static const char totalConnectionsText[] = " = total connections";
static const char weekText[] = " = week";
static const char yearText[] = " = year";
static const char commaText[] = ",";
static const char positionText[] = "x,y";
static const char walkersText[] = " Figs";
static const char walkerInfoText[] = "Figure info (F1)";
static const char notWatchingWalkerText[] = "Not watching a figure";
static const char agentForText[] = " = agent_for ";
static const char dockersText[] = " = dockers ";
static const char walkerNumberText[] = " = figure no";
static const char ghostText[] = " = ghost ";
static const char immigrantToText[] = " = immigrant_to ";
static const char peopleText[] = " = people ";
static const char rulerText[] = " = ruler";
static const char freeRouteSlotsText[] = " free route slots";
static const char mapPositionText[] = " map x,y";
static const char positionBitsText[] = "x,y bits";

/* Complete existing C reuse: native00534DF0. */
void DebugEvolutionDraw(const DebugEvolutionContext *s)
{
  const DebugInfoText *const c=s->text;
  int32_t panelY;
  int32_t errorColor;

  if ((*s->enabled) == 1) {
    panelY = (*c->originY) * 2;
    PanelBlocksDraw(c->panel,6,0,panelY + 0xdc,0xc,0xf,1);
    Center(c,evolveInfoText,0,panelY + 0xe2,0xc0,(*c->normalImage),0xffff);
    Number(c,(*s->tick),0x40,tickText,8,panelY + 0xf6,(*c->smallImage),0x3efa,(*c->originX)
                 ,(*c->originY));
    Number(c,(*s->day),0x40,weekText,0x6e,panelY + 0xf6,(*c->smallImage),0x3efa,
                 (*c->originX),(*c->originY));
    Number(c,(*s->month),0x40,monthText,8,panelY + 0x104,(*c->smallImage),0x3efa,
                 (*c->originX),(*c->originY));
    Number(c,(*s->year),0x40,yearText,0x6e,panelY + 0x104,(*c->smallImage),0x3efa,
                 (*c->originX),(*c->originY));
    Number(c,(*s->buildingBound),0x40,lastBuildingText,8,panelY + 0x112,(*c->smallImage),0x3efa,
                 (*c->originX),(*c->originY));
    Number(c,(*s->buildingsEver),0x40,everText,0x6e,panelY + 0x112,(*c->smallImage),0x3efa,
                 (*c->originX),(*c->originY));
    Number(c,(*s->connectionCount) + -1,0x40,connectsText,8,panelY + 0x120,(*c->smallImage),
                 0x3efa,(*c->originX),(*c->originY));
    Number(c,(*s->totalConnections),0x40,totalConnectionsText,8,panelY + 0x13c,(*c->smallImage),
                 0x3efa,(*c->originX),(*c->originY));
    errorColor = ((0u - (uint32_t)((*s->error) != 0)) & 0xb906) + 0x3efa;
    Number(c,(*s->error),0x40,evolveErrorText,8,panelY + 0x14a,(*c->smallImage),errorColor,
                 (*c->originX),(*c->originY));
    Number(c,(*s->routings),0x40,routingsText,8,panelY + 0x158,(*c->smallImage),errorColor,
                 (*c->originX),(*c->originY));
    Number(c,(*s->barbarians),0x40,barbariansText,8,panelY + 0x166,(*c->smallImage),errorColor,(*c->originX)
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
    Center(c,walkerInfoText,0,panelY+0xe2,192,*c->normalImage,0xffff);
    if (*s->watched == 0) {
        Center(c,notWatchingWalkerText,0,panelY+0xf4,192,
            *c->normalImage,0xffff);
        WalkerNumber(c,*s->count,walkersText,8,panelY+0x10c);
        WalkerNumber(c,*s->ever,everText,110,panelY+0x10c);
        const int32_t freeRoutes = MessageCountEmptySlots(s->routeSlots);
        WalkerNumber(c,freeRoutes,freeRouteSlotsText,8,panelY+0x118);
        return;
    }
    /* Native colours the walker number red unless the walker state is 1. */
    Number(c,*s->watched,'@',walkerNumberText,8,panelY+0xf4,*c->smallImage,
        s->walkers[*s->watched].state!=WalkerStateAlive?0xf800:0x3efa,*c->originX,*c->originY);
    WalkerNumber(c,s->walkers[*s->watched].owner,rulerText,110,panelY+0xf4);
    BitmapTextDrawState *const text = c->ui->drawing;
    *text->cursorX = 0;
    WalkerNumber(c,s->walkers[*s->watched].crossCountryX,
        commaText,8,panelY+0x10c);
    WalkerNumber(c,s->walkers[*s->watched].crossCountryY,
        positionText,*text->cursorX+8,panelY+0x10c);
    *text->cursorX = 0;
    WalkerNumber(c,s->walkers[*s->watched].x,commaText,100,panelY+0x10c);
    WalkerNumber(c,s->walkers[*s->watched].y,mapPositionText,
        *text->cursorX+100,panelY+0x10c);
    *text->cursorX = 0;
    WalkerNumber(c,(uint8_t)s->walkers[*s->watched].crossCountryX & 15,
        commaText,8,panelY+0x124);
    WalkerNumber(c,(uint8_t)s->walkers[*s->watched].crossCountryY & 15,
        positionBitsText,*text->cursorX+8,panelY+0x124);
    *text->cursorX = 0;
    WalkerNumber(c,s->walkers[*s->watched].buildingId,
        agentForText,8,panelY+0x130);
    WalkerNumber(c,s->walkers[*s->watched].relatedBuildingId5c,
        immigrantToText,*text->cursorX+8,panelY+0x130);
    *text->cursorX = 0;
    WalkerNumber(c,s->walkers[*s->watched].reserved062[2],
        peopleText,8,panelY+0x13c);
    WalkerNumber(c,s->walkers[*s->watched].isGhost,
        ghostText,*text->cursorX+8,panelY+0x13c);
    int32_t dockers = 0;
    for (int32_t i=1; i<2000; ++i)
        if (s->walkers[i].state == WalkerStateAlive && s->walkers[i].type == Docker) ++dockers;
    *text->cursorX = 0;
    WalkerNumber(c,dockers,dockersText,8,panelY+0x148);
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

static const char populationText[] = "Pop is ";
static const char totalCapacityText[] = "  tot cap  ";
static const char spareCapacityText[] = "  spare cap  ";
static const char birthsText[] = "  births  ";
static const char deathsText[] = "  deaths  ";
static const char inHousesText[] = "  in houses ";
static const char dockCountText[] = "nof_docks=  ";
static const char docksListText[] = "docks_list=  ";
static const char wineSourcesText[] = "wine sources =  ";
static const char mapRotationText[] = " MAP ROTATION";
static const char mapStyleText[] = " map_style";
static const char nativesRestlessText[] = " natives_are_restless";
static const char missionInPlaceText[] = " mission_in_place";
static const char wasInIntText[] = " was_in_int";
static const char wasInSetText[] = " was_in_set";
static const char alertCountText[] = " alert_messages";
static const char lastAlertText[] = " last_alert_message_shown";
static const char removedTilesText[] = "Auto removed man mades tiles";
static const char testOneText[] = " test_value1a";
static const char testTwoText[] = " test_value2a";
static const char testThreeText[] = " test_value3a";
static const char testFourText[] = " test_value4a";
static const char mouseXText[] = " mouse_x";
static const char mouseYText[] = " mouse_y";
static const char mouseMovementText[] = " mouse_movement";
static const char sidebarXText[] = " side_panel_x1";
static const char buildingInProgressText[] = " building_in_progress";
static const char spaceText[] = " ";
static const char threeSpacesText[] = "   ";
static const char commaSpacesText[] = ",  ";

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
        Plain(c,populationText,8,iVar1,(*c->smallImage),0xffff);
        Number(c,player->population,'@',spaceText,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Plain(c,totalCapacityText,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff);
        Number(c,player->capacity,'@',spaceText,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff,(*c->originX),
                   (*c->originY));
        Plain(c,spareCapacityText,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff);
        Number(c,player->spareCapacity,'@',spaceText,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Plain(c,birthsText,8,y,(*c->smallImage),0xffff);
        Number(c,player->births,'@',spaceText,*c->ui->drawing->cursorX + 8,y,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Plain(c,deathsText,*c->ui->drawing->cursorX + 8,y,(*c->smallImage),0xffff);
        Number(c,player->deaths,'@',spaceText,*c->ui->drawing->cursorX + 8,y,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        iVar1 = HousePopulationCalculateTypes(s->buildings,*s->highestBuilding,&s->players[*s->currentPlayer].houses);
        if (iVar1 != player->population) {
          local4 = 0xf800;
        }
        Plain(c,inHousesText,*c->ui->drawing->cursorX + 8,y,(*c->smallImage),(uint16_t)local4);
        Number(c,iVar1,'@',spaceText,*c->ui->drawing->cursorX + 8,y,(*c->smallImage),(uint16_t)local4,
                   (*c->originX),(*c->originY));
        iVar1 = y + 0xe;
        *c->ui->drawing->cursorX = 0;
        Plain(c,dockCountText,8,iVar1,(*c->smallImage),0xffff);
        Number(c,(*s->dockCount),'@',threeSpacesText,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Plain(c,docksListText,*c->ui->drawing->cursorX + 8,iVar1,(*c->smallImage),0xffff);
        local4 = 0;
        do {
          Number(c,s->players[*s->currentPlayer].docks[local4],'@'
                     ,commaSpacesText,*c->ui->drawing->cursorX + 4,iVar1,(*c->smallImage),0xffff,(*c->originX),
                     (*c->originY));
          local4 = local4 + 1;
        } while (local4 < 10);
        *c->ui->drawing->cursorX = 0;
        Plain(c,wineSourcesText,8,y + 0x1c,(*c->smallImage),0xffff);
        Number(c,s->players[*s->currentPlayer].wineSources,'@',threeSpacesText,
                   *c->ui->drawing->cursorX + 8,y + 0x1c,(*c->smallImage),0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->orientation),'@',mapRotationText,8,y + 0x2a,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->mapStyle),'@',mapStyleText,8,y + 0x38,(*c->smallImage),0xffff,(*c->originX)
                   ,(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,s->players[*s->currentPlayer].nativesRestless,'@',
                   nativesRestlessText,8,y + 0x46,(*c->smallImage),0xffff,(*c->originX),
                   (*c->originY));
        Number(c,s->players[*s->currentPlayer].mission,'@',
                   missionInPlaceText,*c->ui->drawing->cursorX + 0x6c,y + 0x46,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->wasInInt),'@',wasInIntText,8,y + 0x54,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Number(c,(*s->wasInSet),'@',wasInSetText,*c->ui->drawing->cursorX + 0x6c,y + 0x54,(*c->smallImage),
                   0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->alertCount),'@',alertCountText,8,y + 0x62,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Number(c,(*s->lastAlert),'@',lastAlertText,*c->ui->drawing->cursorX + 0x6c,y + 0x62,
                   (*c->smallImage),0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->removedTiles),'@',removedTilesText,8,y + 0x70,(*c->smallImage),
                   0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->test1),'@',testOneText,8,y + 0x7e,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Number(c,(*s->test2),'@',testTwoText,*c->ui->drawing->cursorX + 0x6c,y + 0x7e,(*c->smallImage)
                   ,0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->test3),'@',testThreeText,8,y + 0x8c,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Number(c,(*s->test4),'@',testFourText,*c->ui->drawing->cursorX + 0x6c,y + 0x8c,(*c->smallImage)
                   ,0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->mouseX),'@',mouseXText,8,y + 0x9a,(*c->smallImage),0xffff,(*c->originX),
                   (*c->originY));
        Number(c,(*s->mouseY),'@',mouseYText,*c->ui->drawing->cursorX + 0x6c,y + 0x9a,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->mouseMovement),'@',mouseMovementText,8,y + 0xa8,(*c->smallImage),0xffff,
                   (*c->originX),(*c->originY));
        Number(c,(*s->sidebarX),'@',sidebarXText,*c->ui->drawing->cursorX + 0x6c,y + 0xa8,
                   (*c->smallImage),0xffff,(*c->originX),(*c->originY));
        *c->ui->drawing->cursorX = 0;
        Number(c,(*s->buildingInProgress),'@',buildingInProgressText,8,y + 0xb6,(*c->smallImage),0xffff,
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
