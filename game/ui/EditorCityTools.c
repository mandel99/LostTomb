#include "ui/EditorCityTools.h"
#include "ui/WindowIds.h"
#include <limits.h>

static uint32_t SubmenuFor(uint32_t action)
{
    switch(action){
    case 8:return 14;case 2:return 27;case 14:return 15;
    case 13:return 17;case 32:return 37;case 7:return 16;
    case 17:return 18;case 20:return 19;case 24:return 26;
    case 5:return 0;default:return UINT32_MAX;
    }
}
static int32_t ToolFor(uint32_t action,int32_t current)
{
    switch(action){
    case 0:return 0x74;case 1:return 0x75;case 3:return 0x77;
    case 4:return 0x78;case 6:return 0x7a;case 10:return 5;
    case 13:return 0x7e;case 26:return 0x86;default:return current;
    }
}

void EditorCityPreviewSelect(const EditorCityToolsContext *c)
{
    *c->construction->tool=0;
    *c->previewMode=*c->buttonParameter;
    *c->construction->redraw=1;
}

void EditorCityToolSelect(const EditorCityToolsContext *c)
{
    uint32_t action;
    if(*c->buttonParameter!=8){
        (void)ConstructionCancelLive(c->construction);
        action=*c->buttonParameter;
    }else action=8;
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
    if(*c->construction->tool==5)MapRoutingInitializeCitizen(c->routing);
    *c->construction->redraw=1;
}
