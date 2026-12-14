#include "runtime/CityWarning.h"
#include "core/MemoryFill.h"
#include "core/MemoryStrings.h"
#include "core/TextLength.h"

/* Completed prior MessageController C, native004E2970. */
void CityWarningPost(CityWarningContext *c,int32_t message)
{
    uint32_t slot;
    if (!*c->enabled || (message==2 && *c->editorActive==1) ||
        !*c->constructionEnabled) return;
    for (slot=0;slot<5;++slot) if (!c->warnings[slot].inUse) break;
    if (slot==5) return;
    CityWarning *const r=&c->warnings[slot];
    c->state[slot]=0;r->inUse=1;
    if (message==1) TextSelect(c->selection,17,(int32_t)*c->orientation);
    else TextSelect(c->selection,19,(int32_t)((uint32_t)message-2u));
    *c->redraw=1;r->warningId=(int16_t)message;
    r->boxWidth=(int16_t)BitmapTextWidthNative(c->font,
        (const uint8_t *)c->selection->current,c->glyphMap,c->currentGlyph);
    r->textLength=(int16_t)TextLength(c->selection->current);
    const int16_t width=r->boxWidth;
    r->boxWidth=width<=100?200:width<=200?300:width<=300?400:460;
    r->time=(int32_t)*c->time;
    uint8_t *const text=(uint8_t *)(void *)c->warnings+slot*sizeof(*r)+18u;
    MemoryFillBytes((uint32_t *)(void *)text,100,0);
    /* Possible original bug: no100-byte cap after the fixed100-byte clear.
       Keep native copy length; the resource/caller must supply valid storage. */
    MemoryCopyForward((const uint8_t *)c->selection->current,text,r->textLength);
}
