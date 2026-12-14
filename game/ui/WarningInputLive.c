#include "ui/WarningInputLive.h"
#include "ui/WindowIds.h"
static void Coordinates(const WarningInputLive *c,int32_t n,int32_t *x,int32_t *y){
    const WarningScrollLive *s=c->scroll;
    if(n==0){*x=*c->outerX+16;*y=*c->outerY+*c->outerHeight*16-42;}
    else if(n==1){*x=*c->outerX+*c->outerWidth*16-38;*y=*c->outerY+*c->outerHeight*16-36;}
    else {*x=*s->x+*s->widthBlocks*16;*y=*s->y+(n==3?*s->heightBlocks*16-26:0);}
}
void WarningWindowInputLive(const WarningInputLive *c){
    for(int32_t i=0;i<4;++i){int32_t x,y;Coordinates(c,i,&x,&y);c->tooltip(c->user,x,y,c->imageButtons[i],1,i<2?10+i:12);
        Coordinates(c,i,&x,&y);if(c->imageMouse(c->user,x,y,c->imageButtons[i],1))return;}
    *c->listFocus=c->focus(c->user,*c->scroll->x,*c->scroll->y+4,c->listButtons,10);
    if(c->genericMouse(c->user,*c->scroll->x,*c->scroll->y+4,c->listButtons,10))return;
    *c->closeFocus=c->focus(c->user,*c->outerX+(*c->outerWidth*16)/2-140,*c->outerY+*c->outerHeight*16-40,c->closeButton,1);
    if(c->genericMouse(c->user,*c->outerX+(*c->outerWidth*16)/2-140,*c->outerY+*c->outerHeight*16-40,c->closeButton,1))return;
    if(WarningScrollDragLive(c->scroll))return;
    if(*c->escapePressed){*c->window=WindowCity;*c->redraw=1;}
}
