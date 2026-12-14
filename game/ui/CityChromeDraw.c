#include "ui/CityChromeDraw.h"
#include "runtime/TextLoading.h"
#include <stddef.h>
#include <string.h>

static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static const BitmapFont *Font(const CityChromeDrawContext *c,int32_t id)
{
    for(uint32_t i=0;i<c->fontCount;++i)
        if(c->fonts[i].firstImage==(uint32_t)id) return &c->fonts[i];
    return NULL; /* The native caller requires the actual loaded font. */
}

void CityMenuBarDraw(CityChromeDrawContext *c,
    MenuBarFocusRecord *record,int32_t count)
{
    BitmapTextDrawState *const state=c->text->drawing;
    TextSelection *const selection=c->text->selection;
    *c->menuRedrawMode=1;
    *c->menuRedraw=1;
    *state->cursorX=record->left;
    if(count<1) return;
    uint32_t index=1;
    do {
        const int32_t group=record->menuId;
        const int32_t y=record->top;
        record->left=(int16_t)*state->cursorX;
        const int32_t x=record->left;
        TextSelect(selection,group,0);
        /* Native fonts F56F84/F56F8C are tags634/635. The views retain
           their actual first-image IDs, not those tag indices. */
        const BitmapFont *const small=&c->fonts[0];
        const BitmapFont *const normal=&c->fonts[1];
        if(index==*c->selectedMenu) {
            *state->outline=1;
            (void)BitmapTextWidthNative(small,
                (const uint8_t *)selection->current,c->text->glyphMap,state->currentGlyph);
            BitmapTextDrawSelectionNative(normal,state,selection,
                group,0,x,y,(int32_t)normal->firstImage,0xfac1);
            *state->outline=0;
        } else BitmapTextDrawSelectionNative(normal,state,selection,
            group,0,x,y,(int32_t)normal->firstImage,0);
        record->right=(int16_t)*state->cursorX;
        *state->cursorX=Add(*state->cursorX,10);
        ++record;++index;
    } while((int32_t)index<=count);
}

void CityMenuButtonDraw(CityChromeDrawContext *c)
{
    const ImageButtonRecord *const b=c->menuButton;
    *c->drawX=b->x;
    *c->activeImage=(uint32_t)c->spriteGroupBases[b->imageGroup*2];
    *c->drawY=b->y;
    if(b->activationTicks!=0) {
        uint32_t variant;
        memcpy(&variant,b->primaryParameter,sizeof(variant)); /* native DWORD at+1C */
        if(b->activationTicks==20) *c->forceRefresh=1;
        *c->activeImage+=variant+4u;
    } else if(b->pressed!=0) {
        uint32_t variant;
        memcpy(&variant,b->primaryParameter,sizeof(variant));
        *c->activeImage+=variant+1u;
    }
    (void)ImageDraw(c->images,(int32_t)*c->activeImage,*c->drawX,*c->drawY);
}

void CityHeaderBackgroundDraw(CityChromeDrawContext *c)
{
    int32_t x;
    if(*c->screenWidth==640) x=-360;
    else if(*c->screenWidth==800) x=-240;
    else if(*c->screenWidth==1024) x=0;
    else return;
    (void)ImageDraw(c->images,Add(*c->headerImageBase,8),x,0);
}

static void Text(void *p,const char *s,int32_t x,int32_t y,int32_t id,int32_t color)
{
    CityChromeDrawContext *c=p;
    BitmapTextDrawNative(Font(c,id),c->text->drawing,
        (const uint8_t *)s,x,y,id,(uint16_t)color);
}
static void Background(void *p,int32_t x,int32_t width)
{(void)x;(void)width;CityHeaderBackgroundDraw(p);}
static void Buttons(void *p,MenuBarFocusRecord *records,int32_t count)
{CityMenuBarDraw(p,records,count);}
static void Language(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t id,int32_t color,int32_t ox,int32_t oy)
{
    CityChromeDrawContext *c=p;
    UiTextDrawLanguage(c->text,Font(c,id),group,entry,x,y,id,
        (uint16_t)color,ox,oy);
}
static void Number(void *p,int32_t value,int32_t prefix,const char *suffix,int32_t x,int32_t y,
    int32_t id,int32_t color,int32_t ox,int32_t oy)
{
    CityChromeDrawContext *c=p;
    UiTextDrawNumber(c->text,Font(c,id),value,(char)prefix,suffix,x,y,id,
        (uint16_t)color,ox,oy);
}
static void Year(void *p,int32_t mode,int32_t value,int32_t x,int32_t y,int32_t id,int32_t color)
{
    CityChromeDrawContext *c=p;
    BitmapTextDrawYearNative(Font(c,id),c->text->drawing,c->text->selection,
        c->text->numberText,mode,value,x,y,id,(uint16_t)color);
}
static void MenuButton(void *p) {CityMenuButtonDraw(p);}
void CityTopbarBindDrawing(CityTopbar *bar,CityChromeDrawContext *c)
{
    bar->menuButtonX=&c->menuButton->x;
    bar->textAdvance=c->text->drawing->cursorX;
    bar->screenWidth=c->screenWidth;
    bar->gameMenu=c->gameMenu;bar->editorMenu=c->editorMenu;bar->spaceText=" ";
    bar->userData=c;bar->drawText=Text;bar->drawBackground=Background;
    bar->drawButtons=Buttons;bar->drawLanguage=Language;bar->drawNumber=Number;
    bar->drawYear=Year;bar->drawMenuButton=MenuButton;
}

_Static_assert(sizeof(MenuBarFocusRecord)==16 &&
    offsetof(MenuBarFocusRecord,menuId)==6 &&
    offsetof(ImageButtonRecord,activationTicks)==25 &&
    offsetof(ImageButtonRecord,pressed)==26 &&
    offsetof(ImageButtonRecord,primaryParameter)==28,"native top-menu records");
