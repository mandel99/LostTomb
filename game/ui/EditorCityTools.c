#include "ui/EditorCityTools.h"
#include "ui/WindowIds.h"
#include <limits.h>
#include "building/BuildMenuIds.h"
#include "editor/EditorToolIds.h"

static uint32_t SubmenuFor(uint32_t action)
{
    switch(action){
    case EditorActionBrushSize:return MenuBrushSize;case EditorActionWater:return MenuWaterTerrain;case EditorActionEntryExit:return MenuEntryExit;
    case EditorActionInvasionPoint:return MenuInvasionPoints;case EditorActionPredators:return MenuPredatorPoints;case EditorActionElevation:return MenuElevation;
    case EditorActionRiver:return MenuRiverEntryExit;case EditorActionNatives:return MenuNatives;case EditorActionFishingPoint:return MenuAnimalPoints;
    case EditorActionRock:return MenuRocks;default:return UINT32_MAX;
    }
}
static int32_t ToolFor(uint32_t action,int32_t current)
{
    switch(action){
    case EditorActionClear:return EditorToolClear;case EditorActionTrees:return EditorToolTrees;case EditorActionEarthquakePoint:return EditorToolEarthquakePoint;
    case EditorActionShrub:return EditorToolShrub;case EditorActionMeadow:return EditorToolMeadow;case EditorActionRoad:return Road;
    case EditorActionInvasionPoint:return EditorToolInvasionPoint;case EditorActionFloodplain:return EditorToolFloodplain;default:return current;
    }
}

void EditorCityPreviewSelect(const EditorCityToolsContext *c)
{
    *c->construction->tool=BuildingNone;
    *c->previewMode=*c->buttonParameter;
    *c->construction->redraw=1;
}

void EditorCityToolSelect(const EditorCityToolsContext *c)
{
    uint32_t action;
    if(*c->buttonParameter!=EditorActionBrushSize){
        (void)ConstructionCancelLive(c->construction);
        action=*c->buttonParameter;
    }else action=EditorActionBrushSize;
    const uint32_t submenu=SubmenuFor(action);
    if(submenu!=UINT32_MAX){
        *c->construction->currentWindow=WindowCityBuildMenu;
        *c->menu->selectedCategory=(int32_t)submenu;
        const int32_t count=BuildMenuCountItems(c->menu);
        *c->popupCount=count;
        *c->popupYOffset=c->popupSizes[count].yOffset;
        *c->popupWidth=c->popupSizes[count].width;
        *c->construction->redraw=1;
        return;
    }
    *c->editorCategory=(int32_t)action;
    *c->construction->tool=ToolFor(action,*c->construction->tool);
    *c->construction->dragStarted=0;
    *c->construction->startX=0;*c->construction->endX=0;
    *c->construction->startY=0;*c->construction->endY=0;
    if(*c->construction->tool==Road)MapRoutingInitializeCitizen(c->routing);
    *c->construction->redraw=1;
}
