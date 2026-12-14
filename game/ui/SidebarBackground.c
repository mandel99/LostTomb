#include "ui/SidebarBackground.h"

static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}

void SidebarDrawRightEdge800(const SidebarBackgroundState *s,
    const SidebarBackgroundOperations *o)
{o->drawSprite(o->userData,Add(*s->gameImageBase,3),760,0);}

void SidebarDrawRightEdge1024(const SidebarBackgroundState *s,
    const SidebarBackgroundOperations *o)
{o->drawSprite(o->userData,Add(*s->gameImageBase,2),1000,0);}

/* Typed reuse of Unit02344.c; live Ghidra0051E990 confirms branch order,
 * exact force arguments and editor's city redraw between fill and sprites.
 * Keep state pointer-backed: child calls share the original live globals. */
void SidebarDrawBackground(const SidebarBackgroundState *s,
    const SidebarBackgroundOperations *o)
{
    void *u=o->userData;
    void *content=o->contentUserData!=0?o->contentUserData:u;
    if(*s->screenWidth==1024) SidebarDrawRightEdge1024(s,o);
    else if(*s->screenWidth==800) SidebarDrawRightEdge800(s,o);
    const int32_t height=*s->screenWidth==1024?9:6;
    o->fillBottom(u,0,Add(*s->screenHeight,-height),*s->screenWidth,height,0);
    *s->uiRedraw=1;
    if(*s->editorActive==0) {
        int32_t image=*s->gameImageBase,x=*s->sidebarX;
        if(*s->collapsed!=0) {image=Add(image,1);x=*s->collapsedX;}
        o->drawSprite(u,image,x,30);
        o->drawButtons(content);
        o->draw0051ed30(content,1,Add(*s->sidebarX,11));
        o->draw0051edd0(content,0,Add(*s->sidebarX,11));
        o->draw0051efb0(content,1);
        if(*s->screenWidth==1024) {
            if(*s->collapsed==0) o->drawSprite(u,Add(*s->gameImageBase,4),*s->sidebarX,480);
            else if(*s->collapsed==1) o->drawSprite(u,Add(*s->gameImageBase,5),*s->collapsedX,480);
        } else if(*s->screenWidth==800) {
            if(*s->collapsed==0) o->drawSprite(u,Add(*s->gameImageBase,6),*s->sidebarX,480);
            else if(*s->collapsed==1) o->drawSprite(u,Add(*s->gameImageBase,7),*s->collapsedX,480);
        }
    } else {
        o->fillEditor(u,Add(*s->sidebarX,6),24,
            Add(Add(*s->screenWidth,-*s->sidebarX),-6),Add(*s->hitHeight,-24),0);
        o->drawCity(u);
        o->drawSprite(u,*s->editorImageBase,*s->sidebarX,24);
        if(*s->screenWidth==1024) o->drawSprite(u,Add(*s->editorImageBase,2),*s->sidebarX,480);
        else if(*s->screenWidth==800) o->drawSprite(u,Add(*s->editorImageBase,1),*s->sidebarX,480);
        o->drawEditor(u);
        o->drawEditorButtons(u,*s->sidebarX,24,15);
        o->draw0051efb0(content,1);
        o->drawLanguage(u,44,132,Add(*s->sidebarX,11),152,*s->bodyFont,0,*s->originX,*s->originY);
        o->drawLanguage(u,2,0,Add(*s->sidebarX,94),152,*s->bodyFont,0,*s->originX,*s->originY);
    }
    o->draw0051f0a0(o->topbarUserData!=0?o->topbarUserData:u,1);
    o->draw0051f680(content,1);
}
