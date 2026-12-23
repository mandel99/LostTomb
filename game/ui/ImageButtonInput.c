#include "ui/ImageButtonInput.h"
#include <string.h>

static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static uint32_t Word(const uint8_t field[4])
{uint32_t value;memcpy(&value,field,sizeof(value));return value;}

/* Reused whole typed SmallButtonInput.c algorithm, native00425990 (159
 * instructions). Volatile absolute storage is replaced with explicit state;
 * the original post-table trigger read is retained as a caller-owned input. */
int32_t ImageButtonsHandleMouse(int32_t x,int32_t y,
    ImageButtonRecord *buttons,int32_t count,int16_t trailingTrigger,
    ImageButtonInputState *s)
{
    int32_t changed=0;
    ImageButtonsDecay(buttons,count,&s->redrawRequested);
    for(int32_t i=0;i<count;++i) {
        ImageButtonRecord *b=&buttons[i];
        if(b->pressed!=0 && --b->pressed==0) changed=1;
        if(b->enabled!=0) {
            const int32_t left=Add(x,b->x),top=Add(y,b->y);
            if(left<=s->cursorX && s->cursorX<Add(left,b->width) &&
               top<=s->cursorY && s->cursorY<Add(top,b->height)) {
                s->hitX=s->cursorX;s->hitY=s->cursorY;
                if(b->pressed==0) changed=1;
                b->pressed=2;
            }
        }
    }
    if(trailingTrigger==2 || trailingTrigger==4) {
        if(s->leftPressed==0 && s->rightPressed==0) return changed;
    } else if(trailingTrigger==6 && s->leftPressed==0 && s->leftDown==0) return changed;
    for(int32_t i=0;i<count;++i) {
        ImageButtonRecord *b=&buttons[i];
        if(b->enabled==0 || b->pressed==0) continue;
        if(b->trigger==2) ImageButtonsClearRadio(buttons,count,&s->redrawRequested);
        s->primaryParameter=Word(b->primaryParameter);s->secondaryParameter=Word(b->secondaryParameter);
        if(s->leftPressed!=0) {
            b->activationTicks=20;b->animation=0;
            s->dispatch(s->userData,Word(b->leftAction));
        } else if(s->rightPressed!=0) s->dispatch(s->userData,Word(b->rightAction));
        else if(b->trigger==6 && s->leftDown!=0) {
            b->activationTicks=20;s->dispatch(s->userData,Word(b->leftAction));
        }
        return i+1;
    }
    return changed;
}
