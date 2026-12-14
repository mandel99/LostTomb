#include "ui/SidebarContent.h"
#include "ui/WindowIds.h"

static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}

/* Native0051EC90, existing Unit02345 algorithm. This is button drawing;
 * the minimap is the distinct0051EFB0 child. */
void SidebarDrawButtons(SidebarContent *c)
{
    c->commandButton->enabled=(uint8_t)(*c->commandA!=0 && *c->commandB!=0);
    if(*c->collapsed==0) {
        c->drawButtons(c->userData,*c->sidebarX,30,c->expandedControls,2);
        c->drawButtons(c->userData,*c->sidebarX,30,c->expandedBuildings,16);
        c->drawButtons(c->userData,*c->sidebarX,30,c->expandedExtra,2);
    } else if(*c->collapsed==1) {
        c->drawButtons(c->userData,*c->collapsedX,30,c->collapsedControl,1);
        c->drawButtons(c->userData,*c->collapsedX,30,c->collapsedBuildings,12);
    }
}

/* Native0051ED30; caption cache changes only when a visible draw is issued. */
void SidebarDrawCaption(SidebarContent *c,int32_t force,int32_t x)
{
    int32_t redraw=*c->caption==*c->previousCaption?force:1;
    if(*c->uiRedraw!=0) redraw=1;
    if(*c->collapsed==0 && redraw!=0) {
        *c->previousCaption=*c->caption;
        c->drawCenteredLanguage(c->userData,*c->caption==0?6:14,
            *c->caption==0?4:*c->caption,x,34,117,*c->bodyFont,65535,*c->originX,*c->originY);
    }
}

/* Native0051EDD0, exact category permutation from the original branches. */
void SidebarDrawCategory(SidebarContent *c,int32_t force,int32_t x)
{
    static const int32_t offsets[13]={0,1,9,5,10,4,7,11,3,8,6,12,2};
    if(force!=0 || *c->collapsed==0) {
        const int32_t Category=*c->category;
        const int32_t offset=(uint32_t)Category<13u?offsets[Category]:0;
        c->drawSprite(c->userData,Add(*c->categoryImageBase,offset),x,211);
    }
}

/* Native0051EFB0; consume dirty only while expanded, editor tests ==1
 * for invalidation and ==0 for normal placement are deliberately distinct. */
void SidebarDrawMinimap(SidebarContent *c,int32_t force)
{
    if(*c->collapsed!=0) return;
    int32_t redraw=*c->minimapDirty!=0;
    if(redraw) *c->minimapDirty=0;
    if(*c->editorActive==1 && *c->editorDirty!=0) redraw=1;
    if(*c->mapDirty!=0) redraw=1;
    if(force==0 && redraw==0) return;
    if(*c->editorActive==0) {
        c->drawMinimap(c->minimapUserData!=0?c->minimapUserData:c->userData,Add(*c->sidebarX,13),59,73,111);
        return;
    }
    c->drawMinimap(c->minimapUserData!=0?c->minimapUserData:c->userData,Add(*c->sidebarX,8),36,73,111);
    c->drawLine(c->userData,Add(*c->sidebarX,7),35,Add(*c->sidebarX,153),35,0x4208);
    c->drawLine(c->userData,Add(*c->sidebarX,7),36,Add(*c->sidebarX,7),147,0x4208);
    c->drawLine(c->userData,Add(*c->sidebarX,153),36,Add(*c->sidebarX,153),147,0xc618);
}

/* Complete Unit02350 controller0051F680. Count cache invalidation is exact:
 * changes to problemCount alone do not cause this function to redraw. */
void SidebarDrawMessageCount(SidebarContent *c,int32_t force)
{
    if(*c->editorActive==1 || *c->windowId!=WindowCity || *c->collapsed!=0 ||
       (*c->messageCount==*c->previousMessageCount && force==0)) return;
    *c->previousMessageCount=*c->messageCount;
    c->commandButton->enabled=(uint8_t)(*c->commandA!=0 && *c->commandB!=0);
    c->messageButton->enabled=(uint8_t)(*c->messageCount>0);
    c->problemButton->enabled=(uint8_t)(*c->problemCount>0);
    c->scenarioButton->enabled=(uint8_t)(*c->scenarioMode==0);
    if(*c->messageCount!=0) {
        c->drawNumberCentered(c->userData,*c->messageCount,'@',
            Add(*c->sidebarX,48),452,32,*c->smallFont,0);
        c->drawNumberCentered(c->userData,*c->messageCount,'@',
            Add(*c->sidebarX,47),453,32,*c->smallFont,65535);
    }
}

static void Buttons(void *p) {SidebarDrawButtons(p);}
static void Caption(void *p,int32_t force,int32_t x) {SidebarDrawCaption(p,force,x);}
static void Category(void *p,int32_t force,int32_t x) {SidebarDrawCategory(p,force,x);}
static void LocalMinimap(void *p,int32_t force) {SidebarDrawMinimap(p,force);}
static void Messages(void *p,int32_t force) {SidebarDrawMessageCount(p,force);}
void SidebarBindContent(SidebarBackgroundOperations *o,SidebarContent *c)
{
    o->drawButtons=Buttons;o->draw0051ed30=Caption;o->draw0051edd0=Category;
    o->draw0051efb0=LocalMinimap;o->draw0051f680=Messages;o->contentUserData=c;
}
