/* Window 0x11, the city message list, over the C owners 0x004E1870 (background),
   0x004E1A50 (foreground), 0x004E1E10 (input), 0x004E2090 (thumb drag) and the
   button handlers 0x004E2160/21B0/21D0/2290/2300 and 0x004EA760. */
#include "assets/ImageGroups.h"
#include "platform/WindowsMessageList.h"

#include "platform/WindowsCityUi.h"
#include "platform/WindowsGameInput.h"
#include "platform/WindowsSimulation.h"
#include "platform/WindowsStartupHost.h"
#include "scenario/MissionScene.h"
#include "ui/ButtonBorder.h"
#include "ui/CityPendingActions.h"
#include "ui/GenericButtonInput.h"
#include "ui/ImageButtonInput.h"
#include "ui/MessageListDraw.h"
#include "ui/PopupMessage.h"
#include "ui/SettingsActions.h"
#include "ui/WarningInputLive.h"
#include "ui/WindowDrawOperations.h"
#include "ui/WindowIds.h"

#include "platform/WindowsEventText.h"
#include <stdio.h>
#include <string.h>
#include "ui/CityMessageRecord.h"

enum {
    ListRows = 10,
    /* Image-button handler DWORDs of the pinned tables (dispatch tokens). */
    ActionNone = 0x0051f780, /* the empty native RET */
    ActionHelp = 0x004e21b0,
    ActionClose = 0x004ea760,
    ActionScroll = 0x004e2160,
    /* Report bits. */
    ReportUnbound = 1, ReportPhrases = 2, ReportDivide = 4, ReportFont = 8
};

typedef struct WindowsMessageList {
    WindowsStartupHost *host;
    uint8_t *window;
    MessageListLayout layout;   /* 0x00E950F4 */
    int32_t thumbDragged, thumbY;    /* 0x00E95118, 0x00E95114 */
    int32_t listFocus, closeFocus;   /* 0x007056C8, 0x007056C4 */
    ImageButtonRecord help[1], close[1], up[1], down[1]; /* 5C7E98 5C80F0 5C8118 5C8140 */
    GenericButton deleteRead[1], rows[ListRows];        /* 5C4810 5C4830 */
    GenericButtonFocusState focusHit;
    ImageButtonInputState imageInput;
    GenericButtonInputState genericInput;
    CityPendingMessageContext pending;
    PopupMessageOperations popup;
    WindowDrawOperations draw;
    MessageListOperations ops;
    MessageListState background;
    MessageListForegroundState foreground;
    ButtonBorderContext border;
    WarningScrollLive scroll;
    WarningInputLive input;
    /* Without EVENTMSG.TXT 0x00784F20 an empty table formats every phrase as
       the empty string, the native result for an unknown id. */
    TextPointerTable noPhrases;
    WindowsEventText *phrases;
    char numberScratch[256];
    uint32_t reported;
} WindowsMessageList;

static WindowsMessageList messageList;

static void ReportOnce(WindowsMessageList *l,uint32_t bit,const char *line)
{
    if((l->reported&bit)!=0) return;
    l->reported|=bit;
    WindowsDiagnosticLog(line);
}

static void ImageButton(ImageButtonRecord *b,int16_t width,int16_t height,
    int16_t trigger,int16_t group,int16_t offset,uint32_t action,uint32_t parameter)
{
    const uint32_t right=ActionNone;
    memset(b,0,sizeof(*b));
    b->width=width;b->height=height;b->trigger=trigger;
    b->imageGroup=group;b->imageOffset=offset;b->enabled=1;
    memcpy((uint8_t *)b+16,&action,4);memcpy((uint8_t *)b+20,&right,4);
    memcpy((uint8_t *)b+28,&parameter,4);
}

/* Generic-button actions: 0x004261D0 publishes the row's parameters in
   0x00D3B198/0x00D3B194 before it calls the handler. */
static void PublishParameters(WindowsMessageList *l)
{
    l->host->buttonParameter=l->genericInput.selectedPrimaryParameter;
    l->host->buttonSecondaryParameter=l->genericInput.selectedSecondaryParameter;
}
static void HostActionNone(void *data) /* 0x0051F780 */
{(void)data;}
static void ActionDeleteRead(void *data)
{WindowsMessageList *l=data;PublishParameters(l);CityMessageListDeleteRead(&l->pending);}
static void ActionOpenRow(void *data)
{WindowsMessageList *l=data;PublishParameters(l);CityMessageListOpenRow(&l->pending);}
static void ActionDeleteRow(void *data)
{WindowsMessageList *l=data;PublishParameters(l);CityMessageListDeleteRow(&l->pending);}

static void BuildTables(WindowsMessageList *l)
{
    ImageButton(l->help,27,27,4,403,0,ActionHelp,0);     /* 5C7E98 */
    ImageButton(l->close,24,24,4,403,4,ActionClose,0);   /* 5C80F0 */
    ImageButton(l->up,39,26,6,365,8,ActionScroll,0);     /* 5C8118 */
    ImageButton(l->down,39,26,6,365,12,ActionScroll,1);  /* 5C8140 */
    memset(l->deleteRead,0,sizeof(l->deleteRead));
    l->deleteRead[0].bounds=(MenuRect){0,0,280,30};
    l->deleteRead[0].leftAction=ActionDeleteRead;
    l->deleteRead[0].rightAction=HostActionNone;
    l->deleteRead[0].trigger=GenericButtonTriggerPress;
    memset(l->rows,0,sizeof(l->rows));
    for(int32_t i=0;i<ListRows;++i) {
        GenericButton *const b=&l->rows[i];
        b->bounds=(MenuRect){0,(int16_t)(i*20),416,(int16_t)(i*20+18)};
        b->leftAction=ActionOpenRow;b->rightAction=ActionDeleteRow;
        b->trigger=GenericButtonTriggerRelease;
        b->primaryParameter=i;
    }
}

/* Image-button dispatch of 0x00425990 over the four tables. */
static void ImageDispatch(void *data,uint32_t action)
{
    WindowsMessageList *const l=data;
    WindowsStartupHost *const h=l->host;
    h->buttonParameter=(int32_t)l->imageInput.primaryParameter;
    h->buttonSecondaryParameter=(int32_t)l->imageInput.secondaryParameter;
    if(action==ActionHelp) CityMessageListHelp(&l->pending);
    else if(action==ActionScroll) CityMessageListScroll(&l->pending);
    else if(action==ActionClose) {
        SettingsActionState state={0};
        state.currentWindow=*l->window;state.redrawRequested=h->graphics.redrawRequested;
        SettingsReturnToCity(&state);
        *l->window=state.currentWindow;h->graphics.redrawRequested=state.redrawRequested;
    }
}
/* 0x00425990 reads the trigger after the counted record; each of these
   one-record tables is followed by storage whose trigger word is the value
   below, none of them 2, 4 or 6, so no press gating applies. */
static int16_t TrailingTrigger(const WindowsMessageList *l,
    const ImageButtonRecord *b)
{
    if(b==l->help) return 27;
    if(b==l->down) return 34;
    return 39; /* 5C80F0 and 5C8118 */
}
static int32_t InputImageMouse(void *data,int32_t x,int32_t y,
    ImageButtonRecord *b,int32_t count)
{
    WindowsMessageList *const l=data;
    WindowsStartupHost *const h=l->host;
    const MouseUpdateState *const m=&h->gameInput->mouse;
    l->imageInput.cursorX=m->logicalX;l->imageInput.cursorY=m->logicalY;
    l->imageInput.leftPressed=m->leftButtonPressed;      /* E38E03 */
    l->imageInput.rightPressed=m->rightButtonReleased;   /* E38DF8 */
    l->imageInput.leftDown=m->leftButtonDown;            /* E38E00 */
    l->imageInput.redrawRequested=0;
    l->imageInput.userData=l;l->imageInput.dispatch=ImageDispatch;
    const int32_t result=ImageButtonsHandleMouse(x,y,b,count,
        TrailingTrigger(l,b),&l->imageInput);
    if(l->imageInput.redrawRequested!=0) h->graphics.redrawRequested=1;
    return result;
}
static void InputTooltip(void *data,int32_t x,int32_t y,
    const ImageButtonRecord *b,int32_t count,int32_t first)
{
    WindowsMessageList *const l=data;
    WindowsCityUiImageTooltip(l->host,x,y,b,count,first); /* 0x00425BC0 */
}
static int32_t InputFocus(void *data,int32_t x,int32_t y,GenericButton *b,
    int32_t count)
{
    WindowsMessageList *const l=data;
    const MouseUpdateState *const m=&l->host->gameInput->mouse;
    return GenericButtonsGetFocus(x,y,b,count,m->logicalX,m->logicalY,
        &l->focusHit); /* 0x00426450 */
}
static int32_t InputGenericMouse(void *data,int32_t x,int32_t y,
    GenericButton *b,int32_t count)
{
    WindowsMessageList *const l=data;
    const MouseUpdateState *const m=&l->host->gameInput->mouse;
    l->genericInput=(GenericButtonInputState){.originX=x,.originY=y,
        .cursorX=m->logicalX,.cursorY=m->logicalY,
        .leftDown=m->leftButtonDown,.leftPressed=m->leftButtonPressed,
        .leftReleased=m->leftButtonReleased,.rightDown=m->rightButtonDown,
        .rightPressed=m->rightButtonPressed,.rightReleased=m->rightButtonReleased,
        .actionContext=l};
    return GenericButtonsHandleMouse(&l->genericInput,b,count); /* 0x004261D0 */
}
static void ScrollDivideFault(void)
{
    ReportOnce(&messageList,ReportDivide,
        "LostTomb: message list thumb drag 0x004E2090 divided by zero\n");
}

/* Background owners of 0x004E1870. */
static void OpCity(void *data)
{
    WindowsMessageList *const l=data;
    const SidebarBackgroundState *state;
    const SidebarBackgroundOperations *ops;
    if(!WindowsCityUiSidebar(l->host,&state,&ops)||ops->drawCity==NULL) return;
    ops->drawCity(ops->userData); /* 0x004DDDC0 */
}
static void OpPanel(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{WindowsMessageList *l=data;l->popup.panel(l->popup.userData,x,y,w,h);}
static void OpInner(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{WindowsMessageList *l=data;l->draw.innerPanel(l->draw.userData,x,y,w,h,0,0);}
static void OpCentered(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color)
{WindowsMessageList *l=data;l->popup.centered(l->popup.userData,group,entry,x,y,width,font,color);}
static void OpText(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,uint16_t color)
{WindowsMessageList *l=data;l->draw.text(l->draw.userData,group,entry,x,y,font,color,0,0);}
static void OpWrapped(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color)
{WindowsMessageList *l=data;l->popup.wrapped(l->popup.userData,group,entry,x,y,width,font,color);}

static int32_t Bind(WindowsMessageList *l,WindowsStartupHost *h,
    MissionScene *scene,WindowsSimulation *simulation,uint8_t *window)
{
    const CityPendingMessageContext *const pending=
        WindowsCityUiPendingMessages(h);
    const CityMessageQueueContext *const queue=
        WindowsSimulationMessageQueue(simulation);
    const CityMessageScenarioReset *const records=
        scene!=NULL?MissionSceneMessages(scene):NULL;
    ImageButtonDrawState *const buttons=WindowsCityUiImageButtonDraw(h);
    uint8_t *const uiRedraw=WindowsCityUiRedrawCell(h);
    if(pending==NULL||queue==NULL||queue->dialog==NULL||queue->currentMessage==NULL||
       records==NULL||records->currentId==NULL||records->shownIndex==NULL||
       buttons==NULL||uiRedraw==NULL||h->gameImageDraw==NULL||h->gameInput==NULL||
       *h->textCatalog.mediaText==NULL||
       !WindowsCityUiBindPopupMessage(h,&l->popup)||
       !WindowsCityUiBindWindowDraw(h,&l->draw)) return 0;
    /* Sprite groups and font ids: base F55BB4, two DWORDs a tag. */
    const int32_t *const groups=(const int32_t *)(const void *)&h->spriteTags[0].imageIndex;
#define GROUP(group) (groups+(group)*2)
    const BitmapFont *const white=WindowsCityUiFont(h,*GROUP(ImageGroupFontWhite));
    const BitmapFont *const red=WindowsCityUiFont(h,*GROUP(ImageGroupFontRed));
    if(white==NULL||red==NULL) {
        ReportOnce(l,ReportFont,"LostTomb: message list fonts 0x00F56F9C/0x00F56FA4 not loaded\n");
        return 0;
    }
    if(l->host==NULL) BuildTables(l);
    l->host=h;l->window=window;
    l->pending=*pending;
    l->pending.listSelected=records->currentId;  /* E951E8 */
    l->pending.selectedMessage=records->shownIndex; /* E951E4 */
    l->pending.thumbDragged=&l->thumbDragged;
    l->pending.queue=queue;
    l->pending.currentWindow=window;
    l->pending.redraw=&h->graphics.redrawRequested;
    l->pending.buttonParameter=(const uint32_t *)(const void *)&h->buttonParameter;
    l->ops=(MessageListOperations){.userData=l,.city=OpCity,.panel=OpPanel,
        .innerPanel=OpInner,.centered=OpCentered,.text=OpText,.wrapped=OpWrapped};
    l->background=(MessageListState){.layout=&l->layout,
        .originX=&h->graphics.uiOriginX,.originY=&h->graphics.uiOriginY, /* E38DA8/E38DA4 */
        .messageCount=l->pending.messageCount,
        .fontTitle=GROUP(ImageGroupFontTitle),.fontNormal=GROUP(ImageGroupFontBlack),
        .fontEmpty=GROUP(ImageGroupFontGreen)};
    l->border=(ButtonBorderContext){.drawing=h->gameImageDraw,
        .imageBase=GROUP(ImageGroupButtonBorder),.drawX=buttons->drawX,
        .drawY=buttons->drawY};
    l->noPhrases=(TextPointerTable){0};
    l->phrases=WindowsEventTextBind(h,MissionSceneStorage(scene),records);
    l->foreground=(MessageListForegroundState){.layout=&l->layout,
        .messages=records->messages,
        /* MM index E209A0: the 0x50 layouts start at E209B8, 0x18 bytes in. */
        .languageMessages=(const MessageLanguageRecord *)(const void *)
            TextCatalogMediaLayouts(&h->textCatalog),
        .languageMessageData=(const uint8_t *)*h->textCatalog.mediaText, /* E36C74 */
        .messageCount=l->pending.messageCount,.scrollPosition=l->pending.scrollLimit,
        .scroll=l->pending.scrollIndex,
        .thumbDragged=&l->thumbDragged,.thumbY=&l->thumbY,
        .focusPrimary=&l->listFocus,.focusSecondary=&l->closeFocus,
        .shownType=queue->currentMessage,.shownIndex=records->shownIndex, /* E951DC/E951E4 */
        .uiRedraw=uiRedraw, /* E38DC9 */
        .messageIconBase=GROUP(ImageGroupMessageIcons),.panelButtonBase=GROUP(ImageGroupPanelButton),
        .fontRed=GROUP(ImageGroupFontRed),.fontWhite=GROUP(ImageGroupFontWhite),
        .helpButton=l->help,.closeButton=l->close,
        .scrollUpButton=l->up,.scrollDownButton=l->down,
        .buttonDrawing=buttons,.imageDrawing=h->gameImageDraw,
        .buttonBorder=&l->border,.font=white,.focusedFont=red,
        .textDrawing=&h->textInput.drawing,.textSelection=&h->textSelection,
        .numberScratch256=l->numberScratch,
        .eventTexts=l->phrases!=NULL?WindowsEventTextTable(l->phrases):&l->noPhrases,
        .eventTokens=l->phrases!=NULL?WindowsEventTextTokens():NULL,
        .eventOperations=l->phrases!=NULL?WindowsEventTextOperations(l->phrases):NULL};
#undef GROUP
    const MouseUpdateState *const m=&h->gameInput->mouse;
    l->scroll=(WarningScrollLive){.count=l->pending.scrollLimit, /* E9511C */
        .x=&l->layout.innerX,.y=&l->layout.innerY,
        .widthBlocks=&l->layout.innerWidthBlocks,
        .heightBlocks=&l->layout.innerHeightBlocks,
        .mouseX=&m->logicalX,.mouseY=&m->logicalY,.mouseActive=&m->leftButtonDown,
        .scroll=l->pending.scrollIndex,.thumb=&l->thumbY,.dragging=&l->thumbDragged,
        .redraw=&h->graphics.redrawRequested,.divideFault=ScrollDivideFault};
    l->input=(WarningInputLive){.scroll=&l->scroll,
        .outerX=&l->layout.x,.outerY=&l->layout.y,
        .outerWidth=&l->layout.widthBlocks,.outerHeight=&l->layout.heightBlocks,
        .imageButtons={l->help,l->close,l->up,l->down},
        .listButtons=l->rows,.closeButton=l->deleteRead,
        .listFocus=&l->listFocus,.closeFocus=&l->closeFocus,
        .escapePressed=&m->rightButtonReleased, /* E38DF8 */
        .window=window,.redraw=&h->graphics.redrawRequested,.user=l,
        .tooltip=InputTooltip,.imageMouse=InputImageMouse,
        .focus=InputFocus,.genericMouse=InputGenericMouse};
    return 1;
}

/* Rows whose phrase id (record +0x12) is set format their title through the
   EVENTMSG table 0x00784F20: say so once when it could not be built. */
static void CheckPhrases(WindowsMessageList *l)
{
    const int32_t count=*l->foreground.messageCount;
    const int32_t shown=count<ListRows?count:ListRows;
    for(int32_t row=0;row<shown;++row) {
        const CityMessageRecord *const r=
            &l->foreground.messages[*l->foreground.scroll+row];
        if(r->phrases[1]>=0) {
            char line[200];
            (void)snprintf(line,sizeof(line),"LostTomb: message list row phrase %d needs "
                "EVENTMSG.TXT 0x00784F20, which could not be built; title left empty\n",
                (int)r->phrases[1]);
            ReportOnce(l,ReportPhrases,line);
            return;
        }
    }
}

int32_t WindowsMessageListFrame(WindowsStartupHost *h,
    MissionScene *scene,WindowsSimulation *simulation,uint8_t *window,
    uint8_t redraw)
{
    WindowsMessageList *const l=&messageList;
    if(h==NULL||window==NULL||*window!=WindowMessageList) return 0;
    if(!Bind(l,h,scene,simulation,window)) {
        ReportOnce(l,ReportUnbound,
            "LostTomb: message list window 0x11 owners not bound yet\n");
        return 0;
    }
    if(redraw!=0||h->graphics.redrawRequested!=0) {
        MessageListDrawBackground(&l->background,&l->ops); /* 0x004E1870 */
        h->graphics.redrawRequested=0;
    }
    if(l->phrases==NULL) CheckPhrases(l);
    MessageListDrawMessages(&l->foreground); /* 0x004E1A50 */
    WindowsCityUiTooltipInputPrefix(h);
    /* The host keeps a second copy of the native window byte E38DDA: the
       close and escape write the frame's byte, the dialog open 0x004C5BF0
       of the help and row buttons writes the copy. */
    h->currentWindowId=WindowMessageList;
    WarningWindowInputLive(&l->input); /* 0x004E1E10 */
    if(*window!=WindowMessageList) h->currentWindowId=*window;
    else *window=h->currentWindowId;
    return 1;
}
