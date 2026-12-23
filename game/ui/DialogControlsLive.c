#include "ui/DialogControlsLive.h"

#include "ui/WindowIds.h"

#include <string.h>
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Blocks(int32_t n){return (int32_t)((uint32_t)n*16u);}
static const DialogPageControls *Page(const DialogControlsLive *c){return c->pages+*c->page;}
static ImageButtonRecord *Category(const DialogControlsLive *c,int32_t n){return c->categoryButtons[(n>=1 && n<=7)?n:0];}
static int32_t PageY(const DialogControlsLive *c,int32_t offset){return Add(Add(*c->y,Blocks(Page(c)->height)),offset);}
static int32_t DismissX(const DialogControlsLive *c){return Add(Add(*c->x,Blocks(Page(c)->width)),-0x26);}
static int32_t ScrollX(const DialogControlsLive *c){return Add(Add(*c->panelX,Blocks(*c->panelW)),-1);}
static int32_t DownY(const DialogControlsLive *c){return Add(Add(*c->panelY,Blocks(*c->panelH)),-0x1a);}
static int Extra(const DialogControlsLive *c){int16_t t=Page(c)->subtype;return t==1 || t==7;}
static int Special(const DialogControlsLive *c,int32_t n){return n==8 && *c->specialFlag!=0;}
static void Draw(const DialogControlsLive *c,int32_t x,int32_t y,ImageButtonRecord *b){ImageButtonsDraw(x,y,b,1,c->draw);}
static int32_t Mouse(const DialogControlsLive *c,int32_t x,int32_t y,ImageButtonRecord *b){return c->imageMouse(c->user,x,y,b,1);}
static void Tip(const DialogControlsLive *c,int32_t x,int32_t y,ImageButtonRecord *b,int32_t id){c->tooltip(c->user,x,y,b,1,id);}
static int32_t SpecialMouse(const DialogControlsLive *c){
    *c->focus=c->specialFocus(c->user,*c->x,*c->y,3);
    return c->specialMouse(c->user,*c->x,*c->y,3);
}
/* 004C7340: mode is captured before any rendering callbacks. */
void MessageDialogDrawControlsLive(const DialogControlsLive *c){
    int32_t n=*c->category;
    *c->drawActive=1;
    int mode=Special(c,n);
    if(*c->video){
        if(mode)c->specialDraw(c->user);
        else{
            Draw(c,Add(*c->x,0x10),Add(*c->y,0x198),Category(c,n));
            Draw(c,Add(*c->x,0x1b4),Add(*c->y,0x19a),c->dismiss);
        }
        *c->forceRefresh=0;
        return;
    }
    if(Page(c)->type==0 && *c->historyCount>0){
        Draw(c,Add(*c->x,0x10),PageY(c,-0x24),c->back);
        BitmapTextDrawSelectionNative(c->font,c->text,c->selection,12,0,Add(*c->x,0x34),PageY(c,-0x1f),*c->fontId,0);
        n=*c->category;
    }
    if(Page(c)->type==2){
        if(mode)c->specialDraw(c->user);
        else{
            Draw(c,Add(*c->x,0x10),PageY(c,-0x28),Category(c,n));
            if(Extra(c))Draw(c,Add(*c->x,0x40),Add(*c->panelY,0x24),c->extra);
        }
    }
    Draw(c,DismissX(c),PageY(c,-0x24),c->dismiss);
    if(*c->showScroll){
        Draw(c,ScrollX(c),*c->panelY,c->up);
        Draw(c,ScrollX(c),DownY(c),c->down);
    }
}
/* 004C7770: the branch at 004C7BE2..004C7DA1 is recovered from the PE. */
void MessageDialogHandleControlsLive(const DialogControlsLive *c){
    int32_t n=*c->category;
    int mode=Special(c,n);
    if(*c->closeRequested && !mode){MessageDialogCloseLive(c->close);return;}
    if(*c->video){
        if(mode){*c->forceRefresh=0;(void)SpecialMouse(c);return;}
        if(Mouse(c,Add(*c->x,0x10),Add(*c->y,0x198),Category(c,n)))return;
        if(Mouse(c,Add(*c->x,0x1b4),Add(*c->y,0x19a),c->dismiss))return;
        *c->forceRefresh=0;
        return;
    }
    if(Page(c)->type==0){
        Tip(c,Add(*c->x,0x10),PageY(c,-0x24),c->back,10);
        if(Mouse(c,Add(*c->x,0x10),PageY(c,-0x24),c->back))return;
        n=*c->category;
    }
    if(Page(c)->type==2){
        if(mode){if(SpecialMouse(c))return;}
        else{
            if(Mouse(c,Add(*c->x,0x10),PageY(c,-0x24),Category(c,n)))return;
            if(Extra(c)){
                Tip(c,Add(*c->x,0x40),Add(*c->panelY,0x24),c->extra,15);
                if(Mouse(c,Add(*c->x,0x40),Add(*c->panelY,0x24),c->extra))return;
            }
        }
    }
    if(!mode){
        Tip(c,DismissX(c),PageY(c,-0x24),c->dismiss,11);
        if(Mouse(c,DismissX(c),PageY(c,-0x24),c->dismiss))return;
    }
    Tip(c,ScrollX(c),*c->panelY,c->up,12);
    if(Mouse(c,ScrollX(c),*c->panelY,c->up))return;
    Tip(c,ScrollX(c),DownY(c),c->down,13);
    if(Mouse(c,ScrollX(c),DownY(c),c->down))return;
    if(c->scrollbar(c->user) || mode)return;
    int32_t destination=c->linkHit(c->user);
    if(destination<0)return;
    int32_t i=*c->historyCount;
    if(i<199){
        c->historyPage[i]=*c->page;
        c->historyScroll[i]=*c->scroll;
        *c->historyCount=Add(i,1);
    }
    *c->page=destination;
    *c->scroll=0;*c->drag=0;*c->linkState=0;
    RichTextResetLinks(c->rich);
    *c->redraw=1;
}

/* Complete C translation of Pharaoh.exe 0x004C7E90: parameter 0 scrolls up
   a line and 1 down, within 0..maximum. */
void MessageDialogScrollLine(const DialogButtonActions *c)
{
    if (c->buttonParameter == 0) {
        if (*c->scroll > 0) --*c->scroll;
    } else if (c->buttonParameter == 1) {
        if (*c->scroll < *c->scrollMaximum) ++*c->scroll;
    }
    c->resetLinks(c->userData);
    *c->linkState = 0;
    *c->redraw = 2;
}

/* Complete C translation of Pharaoh.exe 0x004C7EE0: pop the page history. */
void MessageDialogBack(const DialogButtonActions *c)
{
    const int32_t count = *c->historyCount;
    if (count <= 0) return;
    *c->page = c->historyPage[count - 1];
    *c->historyCount = count - 1;
    *c->scroll = c->historyScroll[count - 1];
    c->resetLinks(c->userData);
    *c->drag = 0;
    *c->linkState = 0;
    *c->redraw = 1;
}

/* The page subtype whose go-to button locates the message's problem. */
enum { DialogPageProblem = 7, DialogMapCells = 228 * 228 };

/* Complete C translation of Pharaoh.exe 0x004E2380: centre the city on the
   message's tile; a problem page asks the problem group (parameter1) first. */
void MessageDialogGoTo(const DialogButtonActions *c)
{
    const CityMessageRecord *const message = &c->messages[c->currentMessage];
    int32_t tile = (int32_t)message->parameter2;
    if (c->pages[*c->page].subtype == DialogPageProblem) {
        const int32_t group = (int32_t)message->parameter1;
        const int32_t problem = c->problemTile(c->userData, group);
        if (problem > 0) tile = problem;
    }
    if (tile > 0 && tile < DialogMapCells) c->focusTile(c->userData, tile);
    *c->currentWindow = WindowCity;
    *c->redraw = 1;
}
