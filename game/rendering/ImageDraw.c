#include "rendering/ImageDraw.h"
#include "ui/WindowIds.h"
#include "ui/BitmapFont.h"
#include "assets/SpritePixelConversion.h"
#include "rendering/SpriteRawBlit.h"
#include "rendering/SpriteRleBlit.h"
#include "rendering/TerrainDiamond.h"
#include "rendering/CityGround.h"
#include "rendering/UpperSpriteDraw.h"
#include "runtime/FileExtensionOperations.h"
#include "runtime/PlatformMeasureSpeed.h"
#include <string.h>
#include "assets/ImageDrawTypeIds.h"

_Static_assert(offsetof(SpriteImageRecordContext, linkedImageOffset)==0x10 &&
    offsetof(SpriteImageRecordContext, hasLinkedVariant)==0x3e,
    "native linked image metadata");

static int32_t Add(int32_t a,int32_t b) {return (int32_t)((uint32_t)a+(uint32_t)b);}
static void DrawBitmapGlyph(void *data,uint32_t image,int32_t x,int32_t y,uint16_t color)
{
    ImageGlyphDrawBinding *const binding=data;
    *binding->color=color;
    (void)ImageDraw(binding->drawing,(int32_t)image,x,y);
}
void ImageBindBitmapFont(BitmapFont *font,ImageGlyphDrawBinding *binding)
{
    binding->drawing->solidColor=binding->color;
    font->userData=binding;
    font->drawGlyph=DrawBitmapGlyph;
}
static int32_t Lookup(const ImageDrawContext *c,int32_t image)
{return image>=*c->imageCount?0:image;}
static uint32_t SkipBytes(const SpriteClipState *s)
{return ((uint32_t)s->imageWidth*(uint32_t)s->clippedTop+(uint32_t)s->clippedLeft)*2u;}
static SpriteRawBlitTarget RawTarget(const ImageDrawContext *c,int clipped)
{
    const SpriteClipState *s=c->clip;
    return (SpriteRawBlitTarget){c->surfacePixels,c->pitchBytes,
        s->drawX,s->drawY,clipped?s->visibleWidth:s->imageWidth,
        s->visibleHeight,s->sourceRowSkip,s->destinationRowSkip};
}
static SpriteRleBlitTarget RleTarget(const ImageDrawContext *c)
{
    const SpriteClipState *s=c->clip;
    return (SpriteRleBlitTarget){c->surfacePixels,c->pitchBytes,
        s->drawX,s->drawY,s->imageWidth,s->visibleHeight,s->clippedTop,
        s->destinationRowSkip,s->clippedLeft*2,s->clippedRight,*c->solidColor};
}
static void Raw(const ImageDrawContext *c,const uint8_t *pixels,int mirror)
{
    const int side=c->clip->horizontalClip;
    const SpriteRawBlitTarget t=RawTarget(c,side==1 || side==2);
    if(mirror) {
        if(side==1 || side==2)SpriteRawBlitMirroredClipped(&t,pixels);
        else SpriteRawBlitMirrored(&t,pixels);
    } else {
        if(side==1 || side==2)SpriteRawBlitKeyedClipped(&t,pixels);
        else SpriteRawBlitKeyed(&t,pixels);
    }
}
static void Rle(const ImageDrawContext *c,const uint8_t *pixels,int mirror)
{
    const int side=c->clip->horizontalClip;
    const SpriteRleBlitTarget t=RleTarget(c);
    if(mirror) {
        if(side==1)ImageBlitCompressedMirroredLeft(&t,pixels);
        else if(side==2)ImageBlitCompressedMirroredRight(&t,pixels);
        else ImageBlitCompressedMirrored(&t,pixels);
    } else {
        if(side==1)(void)ImageBlitCompressedLeft(&t,pixels);
        else if(side==2)(void)ImageBlitCompressedRight(&t,pixels);
        else ImageBlitCompressed(&t,pixels);
    }
}
static void Mask(const ImageDrawContext *c,const uint8_t *pixels,int compressed)
{
    if(*c->tint==0)return;
    const int side=c->clip->horizontalClip;
    if(compressed) {
        const SpriteRleBlitTarget t=RleTarget(c);
        if(side==1)ImageBlitCompressedMaskLeft(&t,pixels,*c->tint);
        else if(side==2)ImageBlitCompressedMaskRight(&t,pixels,*c->tint);
        else ImageBlitCompressedMask(&t,pixels,*c->tint);
    } else {
        const SpriteRawBlitTarget t=RawTarget(c,side==1 || side==2);
        if(side==1 || side==2)SpriteRawMaskClipped(&t,pixels,*c->tint);
        else SpriteRawMask(&t,pixels,*c->tint);
    }
}
static const char *Bitmap(const ImageDrawContext *c,int32_t original)
{
    const SpriteImageRecordContext *s=&c->images[Lookup(c,original)];
    return c->libraries[s->libraryIndex].bitmapNames[s->bitmapId];
}
static void Opaque(const ImageDrawContext *c,const uint8_t *pixels)
{
    const SpriteRawBlitTarget t=RawTarget(c,1);
    SpriteRawBlitClipped(&t,pixels);
}
static void GroundImage(void *data,int32_t image,int32_t x,int32_t y)
{
    (void)ImageDraw(data,image,x,y);
}
void CityGroundBindImageDraw(CityGroundOperations *ops,
    ImageDrawContext *context)
{
    ops->drawImage=GroundImage;
    ops->imageUserData=context;
}
static void GroundTop(void *data,int32_t image,int32_t x,int32_t y)
{
    ImageDrawContext *c=data;
    const UpperSpriteDrawContext top={c->images,c->imagePixels,
        *c->imageCount,c->clip,c->surfacePixels,c->pitchBytes,*c->tint,
        &c->state->source.pixels};
    (void)ImageDrawIsometricTop(&top,image,x,y);
}
void CityGroundBindSpriteDraw(CityGroundOperations *ops,
    ImageDrawContext *context)
{
    CityGroundBindImageDraw(ops,context);
    ops->drawTop=GroundTop;ops->topUserData=context;
}

/* Reused Unit02524 algorithm. Native source pointer/temporary offset overlay
 * is a typed union; loaded image pointers are supplied separately from SG3
 * file offsets. The native metadata-linked variant is a horizontal mirror. */
static int32_t ImageDrawDispatch(ImageDrawContext *c,int32_t imageId,int32_t x,int32_t y,int explicitMirror)
{
    ImageDrawState *const d=c->state;
    SpriteClipState *const s=c->clip;
    d->image=imageId;d->x=x;d->y=y;
    if(imageId<1 || imageId>0x639b)return 0;
    int32_t index=Lookup(c,imageId);
    const SpriteImageRecordContext *image=&c->images[index];
    int mirror=explicitMirror;
    if(!explicitMirror && image->hasLinkedVariant!=0) {
        index=Lookup(c,Add(imageId,image->linkedImageOffset));
        image=&c->images[index];mirror=1;
    }
    d->source.offset=image->pixelOffset;
    if((int32_t)image->pixelOffset<1)return 0;
    if(image->isExternal==0) {
        d->source.pixels=c->imagePixels[index];
        if(d->source.pixels==NULL)return 0;
    }
    s->imageWidth=image->width;s->imageHeight=image->height;
    d->drawType=image->drawType;s->drawX=x;s->drawY=y;
    s->visibleWidth=image->width;
    if(image->isExternal!=0 && image->width<=s->windowWidth) {
        char path[260];memcpy(path,"data\\",5);
        const char *const name=Bitmap(c,imageId);
        memcpy(path+5,name,strlen(name)+1);
        FileChangeExtension(c->files->mediaRoot->pathState,path,"555");
        SpriteReleasePixels(c->pixelMemory,c->externalPixels,0);
        *c->externalPixels=c->pixelMemory->sharedPixelBuffer;
        if(FileReadPart(c->files,path,*c->externalPixels,
            (int32_t)image->pixelBytes,(int32_t)(image->pixelOffset-1u))==0)return 0;
        if(image->isCompressed==0)
            SpriteConvertRaw555To565(*c->pixelMode,*c->externalPixels,(int32_t)image->pixelBytes);
        else SpriteConvertCompressed555To565(*c->pixelMode,*c->externalPixels,(int32_t)image->pixelBytes);
        GraphicsClipSpriteHorizontal(s);GraphicsClipSpriteVertical(s);
        if(s->verticalClip==5)return 0;
        if(d->drawType==ImageDrawPlain && image->isCompressed!=0)
            Rle(c,*c->externalPixels,mirror);
        else {
            d->source.offset=SkipBytes(s);
            Raw(c,*c->externalPixels+d->source.offset,mirror);
        }
        return s->imageWidth;
    }
    if(image->isExternal!=0) {
        d->cropWidth=*c->screenWidth;s->visibleWidth=*c->screenWidth;
        d->cropY=(int32_t)(768u-(uint32_t)*c->screenHeight)/2;
        d->cropX=(int32_t)(1024u-(uint32_t)*c->screenWidth)/2;
        d->cropHeight=*c->screenHeight;s->visibleHeight=*c->screenHeight;
        const uint32_t offset=((uint32_t)s->imageWidth*(uint32_t)d->cropY+(uint32_t)d->cropX)*2u;
        const char *const name=Bitmap(c,imageId);memcpy(c->bitmapNameScratch,name,strlen(name)+1);
        SpriteReleasePixels(c->pixelMemory,c->externalPixels,0);
        *c->externalPixels=c->pixelMemory->sharedPixelBuffer;s->drawX=0;s->drawY=0;
        const SpriteFetchRowsContext fetch={c->files,(int16_t)s->imageWidth,c->pixelMode,c->externalPixels};
        (void)SpriteFetchRows(&fetch,c->bitmapNameScratch,*c->externalPixels,
            (int32_t)((uint32_t)s->visibleWidth*2u),s->visibleHeight,(int32_t)offset);
        s->sourceRowSkip=0;s->destinationRowSkip=0;Opaque(c,*c->externalPixels);
        return s->visibleWidth;
    }
    if((*c->windowId==WindowWorldMap || *c->windowId==WindowEditorEmpireMap) && imageId==*c->specialImage) {
        s->visibleHeight=d->cropHeight;
        s->destinationRowSkip=(int32_t)(((uint32_t)s->windowWidth-(uint32_t)d->cropWidth)*2u);
        s->sourceRowSkip=(int32_t)(((uint32_t)s->imageWidth-(uint32_t)d->cropWidth)*2u);
        s->visibleWidth=d->cropWidth;
        const uint32_t offset=((uint32_t)s->imageWidth*(uint32_t)d->cropY+(uint32_t)d->cropX)*2u;
        Opaque(c,d->source.pixels+offset);return s->visibleWidth;
    }
    if(d->drawType==ImageDrawIsometric) {
        if(s->imageWidth==58)s->imageHeight=30;
        else if(s->imageWidth==26)s->imageHeight=14;
        else if(s->imageWidth==10)s->imageHeight=6;
        else if(s->imageWidth==118 || s->imageWidth==178 || s->imageWidth==238 || s->imageWidth==298 || s->imageWidth==358) {
            TerrainFootprintContext t={s,d->source.pixels+c->terrainSourceBias,c->surfacePixels,c->pitchBytes,*c->tint};
            switch(s->imageWidth) {
            case 118:return TerrainFootprintDraw2(&t);
            case 178:return TerrainFootprintDraw3(&t);
            case 238:return TerrainFootprintDraw4(&t);
            case 298:return TerrainFootprintDraw5(&t);
            default:return TerrainFootprintDraw6(&t);
            }
        }
    }
    GraphicsClipSpriteHorizontal(s);GraphicsClipSpriteVertical(s);
    if(s->verticalClip==5)return 0;
    if(d->drawType==ImageDrawPlain) {
        if(image->isCompressed==0) {d->source.pixels+=SkipBytes(s);Raw(c,d->source.pixels,mirror);}
        else Rle(c,d->source.pixels,mirror);
        /* Native53FA40 skips tint for raw type0; compressed tint remains. */
        if(!explicitMirror || image->isCompressed!=0)
            Mask(c,d->source.pixels,image->isCompressed!=0);
        return s->visibleWidth;
    }
    if(d->drawType==ImageDrawIsometric) {
        if(s->imageWidth==26 || s->imageWidth==10) {
            ActorWalkingNoOperation();return s->visibleWidth;
        }
        if(s->imageWidth==58) {
            const TerrainRasterTarget t={c->surfacePixels,c->pitchBytes,s->drawX,s->drawY,*c->tint};
            if(s->horizontalClip==1)TerrainDiamondDrawLeft(&t,d->source.pixels,s->verticalClip);
            else if(s->horizontalClip==2)TerrainDiamondDrawRight(&t,d->source.pixels,s->verticalClip);
            else TerrainDiamondDraw(&t,d->source.pixels,s->verticalClip);
        } else Raw(c,d->source.pixels,s->horizontalClip==1?0:1);
        return s->visibleWidth;
    }
    const SpriteRawBlitTarget target=RawTarget(c,1);
    if(s->horizontalClip!=0 && (d->drawType==ImageDrawSquare16 || d->drawType==ImageDrawSquare24 || d->drawType==ImageDrawSquare32 || d->drawType==ImageDrawLPixel)) {
        if(d->drawType==ImageDrawSquare16)SpriteRawBlitSquare16(&target,d->source.pixels);
        else if(d->drawType==ImageDrawSquare24)SpriteRawBlitSquare24(&target,d->source.pixels);
        else if(d->drawType==ImageDrawSquare32)SpriteRawBlitSquare32(&target,d->source.pixels);
        else {
            GraphicsPrimitives p={0};p.rgb565Pixels=(uint16_t *)(void *)c->surfacePixels;p.rgb565PitchBytes=c->pitchBytes;
            GraphicsBlitLPixelRaw(&p,s->drawX,s->drawY,(const uint16_t *)(const void *)d->source.pixels);
        }
        return s->visibleWidth;
    }
    if(d->drawType==ImageDrawCompressedColor) {
        const SpriteRleBlitTarget t=RleTarget(c);
        if(s->horizontalClip==1)(void)ImageBlitCompressedColorLeft(&t,d->source.pixels);
        else if(s->horizontalClip==2)(void)ImageBlitCompressedColorRight(&t,d->source.pixels);
        else ImageBlitCompressedColor(&t,d->source.pixels);
        return s->visibleWidth;
    }
    d->source.pixels+=SkipBytes(s);
    if(!mirror) {
        if(s->horizontalClip==1 || s->horizontalClip==2 || s->verticalClip!=0)Raw(c,d->source.pixels,0);
        else Opaque(c,d->source.pixels);
    } else Raw(c,d->source.pixels,1);
    return s->visibleWidth;
}

/* The two Native entries share the complete decoded-asset/clip/blit pipeline.
 * 53FA40 forces reflection without following metadata links and does not tint
 * raw type0 images. No raster kernel is replaced or duplicated. */
int32_t ImageDraw(ImageDrawContext *c,int32_t image,int32_t x,int32_t y)
{ return ImageDrawDispatch(c,image,x,y,0); }
int32_t ImageDrawMirrored(ImageDrawContext *c,int32_t image,int32_t x,int32_t y)
{ return ImageDrawDispatch(c,image,x,y,1); }

/* Complete native0053F4F0 over resident image pointers and existing mask kernels.
   The raw source remains unadjusted after clipping, exactly as native. */
int32_t ImageDrawMasked(ImageDrawContext *c,
    int32_t imageId, int32_t x, int32_t y, uint32_t maskValue)
{
    if (imageId < 1 || imageId > 0x639b) return 0;
    const int32_t index = Lookup(c, imageId);
    const SpriteImageRecordContext *const image = &c->images[index];
    SpriteClipState *const clip = c->clip;
    c->state->source.pixels = c->imagePixels[index];
    if ((int32_t)(uint32_t)(uintptr_t)c->state->source.pixels < 1) return 0;
    clip->imageWidth = image->width;
    clip->imageHeight = image->height;
    c->state->drawType = image->drawType;
    clip->drawX = x;
    clip->visibleWidth = clip->imageWidth;
    clip->drawY = y;
    GraphicsClipSpriteHorizontal(clip);
    GraphicsClipSpriteVertical(clip);
    if (clip->verticalClip == 5) return 0;
    const uint16_t value = (uint16_t)maskValue;
    const uint8_t *const pixels = c->state->source.pixels;
    if (image->isCompressed == 0) {
        const int clipped = clip->horizontalClip == 1 || clip->horizontalClip == 2;
        const SpriteRawBlitTarget target = RawTarget(c, clipped);
        if (clipped) SpriteRawMaskClipped(&target, pixels, value);
        else SpriteRawMask(&target, pixels, value);
    } else {
        const SpriteRleBlitTarget target = RleTarget(c);
        if (clip->horizontalClip == 1)
            ImageBlitCompressedMaskLeft(&target, pixels, value);
        else if (clip->horizontalClip == 2)
            ImageBlitCompressedMaskRight(&target, pixels, value);
        else ImageBlitCompressedMask(&target, pixels, value);
    }
    return clip->visibleWidth;
}
