#include "ui/SelectionListLive.h"
#include <stddef.h>
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
_Static_assert(sizeof(EmpireHitObject)==0x62,"native empire stride");
static int32_t Label(const SelectionListLive *c,int32_t index,int32_t empire,int32_t special){
    int32_t entry=c->entries[index];
    if(special&&*c->specialMode==1&&*c->group==23&&entry==19){
        /* Native byte +0x19, not the low byte of expandedX. */
        return c->specialEntries[c->empireObjects[empire].reserved18[1]][0];
    }
    return Add(*c->baseEntry,entry);
}
static void Row(const SelectionListLive *c,int32_t i,int32_t px,int32_t py,uint16_t color,int32_t entry){
    const ScenarioPanelDrawLive *d=&c->draw;
    c->centeredRect(d->user,*c->group,entry,&c->entryButtons[i].bounds.left,*d->normalFont,color,px,py,*d->originX,*d->originY);
}
void UiSelectionListLive(const SelectionListLive *c,int32_t x,int32_t y,int32_t split){
    const ScenarioPanelDrawLive *d=&c->draw;
    int32_t n=*c->count,empire=*c->empireIndex;
    int32_t width=split<n?Mul(*c->columns,13):13;
    int32_t height=Add(Mul(split<n?split:n,split<n?20:21),24)/16;
    d->panel(d->user,x,y,width,height);
    if(*c->hasFooter){
        n=*c->count;
        int32_t fy=Add(Add(y,-25),Mul(split<n?split:n,20));
        int32_t fx=Add(Add(x,-218),Mul(*c->columns,208));
        GenericButton *b=c->footerButton;
        b->bounds.top=(int16_t)fy;b->leftAction=c->footerOn;b->bounds.bottom=(int16_t)Add(fy,30);
        b->bounds.left=(int16_t)fx;b->bounds.right=(int16_t)Add(fx,200);
        if(!*c->footerEntry)b->leftAction=c->footerOff;
        int32_t focused=c->focusButton(d->user,0,0,b,1,*d->originX,*d->originY);
        int32_t selected=c->layoutButton(d->user,0,0,b,1,focused);
        if(c->handleButton(d->user,0,0,b,1))return;
        c->border(d->user,1,fx,fy,200,30,selected==1,*d->originX,*d->originY);
        d->centered(d->user,304,*c->footerEntry,fx,Add(fy,8),200,*d->normalFont,0,*d->originX,*d->originY);
    }
    int32_t px=Sub(x,*d->originX),py=Sub(y,*d->originY);
    n=*c->count;
    if(split<n){
        for(int32_t i=0;i<split;++i){int32_t f=*d->focus;uint16_t color=f==i+1?0x2bf:0;if(*c->suppressHighlight&&f==1)color=0;
            Row(c,i,px,py,color,Label(c,i,empire,1));}
        for(int32_t j=0;j<Sub(*c->count,split);++j){int32_t i=Add(split,j),f=*d->focus;uint16_t color=f==Add(i,1)?0x2bf:0;
            if(*c->suppressHighlight&&f==Add(split,1))color=0;
            Row(c,i,px,py,color,Label(c,i,empire,1));}
    }else{
        for(int32_t i=0;i<*c->count;++i){int32_t f=*d->focus;uint16_t color=f==i+1?0x2bf:0;
            if(*c->suppressHighlight&&(f==1||f==split))color=0;
            Row(c,i,px,py,color,Label(c,i,empire,0));}
    }
}
