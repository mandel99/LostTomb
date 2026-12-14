#pragma once
#include <stddef.h>
#include <stdint.h>

enum TooltipCommandKind { TooltipBox,TooltipText,
    TooltipNumber,TooltipRichText };
typedef struct TooltipCommand { enum TooltipCommandKind kind;
    int32_t group,text,value,x,y,width,height; } TooltipCommand;
typedef struct TooltipWalker { int32_t type,nextId;uint8_t resourceId; } TooltipWalker;
typedef struct TooltipContext {
    int32_t mouseX,mouseY,uiOriginX,uiOriginY,screenWidth,screenHeight;
    int32_t boxX,boxY,boxWidth,boxHeight,lineCount;
    int32_t type,textId,windowId,redrawRequest,tooltipsEnabled;
    int32_t currentTime,lastTime,selectedWalker,mapFlagType;
    int32_t overlayType,senateType,luxuryType,walkerGoodsType;
    int32_t windowCity,windowAdvisors,windowLabor,windowDonate;
    int32_t windowFestival,windowHoldFestival,windowBuilding;
    int32_t windowEmpire,windowEditorEmpire,windowTradePrices;
    int32_t focusButton,arrowFocus,donateExit,donateAction;
    int32_t priorityRemove,priorityTextRemove,priorityTextLevel;
    int32_t unemployment,culture,prosperity,monument,kingdom,tax;
    const char *composedText;
    const TooltipWalker *walkers;size_t walkerCount;
    const int32_t *luxuryKinds;size_t luxuryKindCount;
    int32_t (*measureText)(void *,int32_t,int32_t);
    int32_t (*windowHover)(void *,int32_t,int32_t);
    int32_t (*empireText)(void *,int32_t,uint8_t *);
    int32_t (*finish)(void *,int32_t,int32_t);
    void (*emit)(void *,const TooltipCommand *);
    void *userData;
} TooltipContext;

int32_t TooltipHandleHover(TooltipContext *);
void TooltipDrawActive(TooltipContext *);
void TooltipDrawComposedTextBox(TooltipContext *);
void TooltipDrawSenate(TooltipContext *);
void TooltipDrawWalkerGoods(TooltipContext *);
void TooltipDrawLuxuryGoods(TooltipContext *);
