#include "ui/AdditionalDrawLeaves.h"
#include "scenario/PlayerRecord.h"
#include <stddef.h>
#include "religion/GodIds.h"

/* 0x00516020 */
void InfoDrawPrimaryBorder(const AdditionalBorderBindings *c)
{
    const ScenarioPlayerRuntime *p=
        (const ScenarioPlayerRuntime *)(const void *)c->players+*c->currentPlayer;
    if (p->festivalSize!=FestivalNone) return;
    const int16_t enabled=p->festivalSquarePlaced;
    int32_t flags=(enabled!=0 && *c->flag==1);
    int32_t x=*c->xA,y=*c->yA;
    InfoLayoutDrawBorder(c->border,0,(int32_t)((uint32_t)x+82u),(int32_t)((uint32_t)y+153u),300,20,flags,x,y);
}

/* 0x005292B0 */
void InfoDrawSecondaryBorder(const AdditionalBorderBindings *c)
{
    if (*c->redrawCount<=5) return;
    const ScenarioPlayerRuntime *p=
        (const ScenarioPlayerRuntime *)(const void *)c->players+*c->currentPlayer;
    if (p->festivalSize!=FestivalNone) return;
    const int16_t enabled=p->festivalSquarePlaced;
    int32_t flags=(enabled!=0 && *c->flag==1);
    int32_t x=*c->xB,y=*c->yB;
    InfoLayoutDrawBorder(c->border,0,(int32_t)((uint32_t)x+102u),(int32_t)((uint32_t)y+348u),300,20,flags,*c->originX,*c->originY);
}

/* 0x0052F850 */
void UiDrawRaisedLanguageButton(const RaisedButtonBindings *c)
{
    int32_t y=(int32_t)((uint32_t)*c->height-34u);
    *c->textFlag=0;
    GraphicsDrawRaisedRect(c->graphics,231,y,150,20);
    int32_t nextY=(int32_t)((uint32_t)*c->height-30u);
    UiTextDrawCenteredLanguage(c->text,c->font,44,204,231,nextY,120,*c->fontId,0,*c->originX,*c->originY);
}
