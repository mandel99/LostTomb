#include "rendering/MinimapImage.h"

/* Whole21-instruction0053F4A0, reused mixed Unit02526 RestoreMinimapCell.
 * Invalid requested IDs leave all drawing globals untouched. A valid ID
 * beyond the loaded count falls back to record0 before the source test.
 * Pointer positivity is the original signed Win32 address test; no invented
 * image metadata, decompression, color key or clip test belongs here. */
void MinimapDrawImage(MinimapImage *c,int32_t Image,int32_t x,int32_t y)
{
    if(Image<=0 || Image>=25500) return;
    if(Image>=*c->imageCount) Image=0;
    *c->sourceCursor=c->imagePixels[Image];
    if((intptr_t)*c->sourceCursor<=0) return;
    *c->drawX=x;*c->drawY=y;
    GraphicsCopyPixelPairRaw(c->target,x,y,
        (const uint16_t *)(const void *)*c->sourceCursor);
}
static void Image(void *data,int32_t id,int32_t x,int32_t y)
{MinimapDrawImage(data,id,x,y);}
void MinimapBindImages(Minimap *m,MinimapImage *c)
{m->drawImage=Image;m->imageUserData=c;}
