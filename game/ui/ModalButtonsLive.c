#include "ui/ModalButtonsLive.h"
int32_t ModalButtonsDrawLive(const ModalButtonsLive *c,const uint8_t *title,const uint8_t *message,uint32_t mode)
{
    const WindowGlobals *w=c->window;const WindowDrawOperations *d=c->draw;void *u=d->userData;
    int32_t cx=*w->screenWidth/2,cy=*w->screenHeight/2,titleFont=w->fonts[10];
    int32_t mw=c->textWidth(u,message,w->fonts[0]);
    int32_t tw=c->textWidth(u,title,titleFont);
    int32_t total=(mw<tw?c->textWidth(u,title,w->fonts[10]):c->textWidth(u,message,w->fonts[0]))+20;
    int32_t x=cx-total/2,y=cy-50;
    d->panel(u,x,y,total/16+1,7);
    d->innerPanel(u,x+8,y+5,total/16,2,*w->originX,*w->originY);
    static const int32_t labels[6][3]={{3,0,0},{3,2,0},{10,9,11},{1,0,2},{1,0,0},{9,2,0}};
    static const int32_t codes[6][3]={{1,0,0},{1,2,0},{3,4,5},{6,7,2},{6,7,0},{4,2,0}};
    static const int32_t counts[6]={1,2,3,3,2,2};
    mode&=15;if(mode>5)mode=0;
    int32_t n=counts[mode];*c->count=n;
    c->rawCentered(u,title,x+16,y+10,total,w->fonts[12],0);
    c->rawCentered(u,message,x+5,y+48,total-10,w->fonts[0],0);
    int32_t bw=total/3,by=y+70; x=cx-(bw/2)*n;
    for(int32_t i=0;i<n;i++){
        d->centered(u,18,labels[mode][i],x,by+8,bw,w->fonts[0],0,*w->originX,*w->originY);
        d->border(u,0,x,by,bw,25,*w->focus==i+1?0xf800:0,*w->originX,*w->originY);
        int16_t *r=c->buttons[i].bounds;r[0]=(int16_t)x;r[1]=(int16_t)by;r[2]=(int16_t)(x+bw);r[3]=(int16_t)(by+25);
        x+=bw;
    }
    /* The original assumes that the input handler supplies a valid index. */
    return *c->confirmed?codes[mode][*c->selected]:-1;
}
