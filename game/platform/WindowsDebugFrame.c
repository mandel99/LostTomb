#include "platform/WindowsDebugFrame.h"
#include "core/X87Numeric.h"
#include "rendering/SpriteRleBlit.h"

#include <windows.h>
#include <mmsystem.h>
#include <string.h>

typedef struct DebugDrawMethods {
    uint32_t reserved00[6];
    /* Native thiscall: ECX self, two stack arguments the method pops. The
       fastcall form passes self in ECX and an unused EDX. */
    void (__fastcall *draw)(SpriteCycle *self, int32_t unusedEdx,
        int32_t x, int32_t y);
} DebugDrawMethods;

typedef struct DebugDrawFrame {
    uint8_t reserved00, hasOffset;
    int16_t width, height;
    uint8_t reserved06[2];
    union { int16_t x; const int16_t *offset; } origin;
    const uint8_t *pixels;
} DebugDrawFrame;

_Static_assert(sizeof(DebugDrawFrame) == 16 &&
    offsetof(DebugDrawFrame, origin) == 8 &&
    offsetof(DebugDrawFrame, pixels) == 12 &&
    offsetof(DebugDrawMethods, draw) == 0x18,
    "native debug drawing views");

static void ClockAdjust(float *rate, int subtract)
{
    static const float one = 1.0f, minimum = 10.0f, maximum = 80.0f;
    uint16_t status;
    /* Keep the extended intermediate after the native binary32 store. */
    if (subtract) {
        __asm {
            mov eax, rate
            fld dword ptr [eax]
            fsub one
            fst dword ptr [eax]
            fcomp minimum
            fnstsw status
        }
        if (status & 0x100u) *rate = minimum;
    } else {
        __asm {
            mov eax, rate
            fld dword ptr [eax]
            fadd one
            fst dword ptr [eax]
            fcomp maximum
            fnstsw status
        }
        if ((status & 0x4100u) == 0) *rate = maximum;
    }
}

static int16_t FrameIndex(float value)
{
    Float80 extended;
    __asm {
        fld value
        fstp tbyte ptr extended
    }
    return (int16_t)(uint16_t)X87Truncate80(&extended);
}

void WindowsDebugFrameUpdate(const WindowsDebugFrameContext *c)
{
    const uint32_t now = c->currentTimeMs();
    const uint32_t previous = *c->previousTime;
    *c->currentTime = now;
    *c->previousTime = now;
    const uint32_t enabled = *c->keysEnabled;
    *c->clock->elapsed = now - previous;
    if (enabled != 0) {
        if (((uint16_t)GetAsyncKeyState(VK_F2) & 0x8001u) == 0x8001u)
            *c->clock->timedMode = *c->clock->timedMode == 0;
        if (((uint16_t)GetAsyncKeyState(VK_F5) & 0x8001u) == 0x8001u)
            ClockAdjust(c->clock->framesPerSecond, 1);
        if (((uint16_t)GetAsyncKeyState(VK_F6) & 0x8001u) == 0x8001u)
            ClockAdjust(c->clock->framesPerSecond, 0);
    }
    if (*c->objectSprite != NULL) {
        (void)SpriteCycleDispatch(*c->objectSprite, c->clock);
        SpriteCycle *const self = *c->objectSprite;
        const DebugDrawMethods *methods;
        memcpy(&methods, self, sizeof(methods));
        methods->draw(self, 0, 350, 300);
    }
    SpriteCycle *sprite = *c->frameSprite;
    if (sprite == NULL || sprite->source == NULL || sprite->source->data == NULL)
        return;
    (void)SpriteCycleDispatch(sprite, c->clock);
    sprite = *c->frameSprite;
    const DebugDrawFrame *const frames =
        (const void *)sprite->currentVariant->images;
    const DebugDrawFrame *const frame = &frames[FrameIndex(sprite->frame)];
    const int16_t dx = frame->hasOffset ? frame->origin.offset[1] : frame->origin.x;
    SpriteClipState *const clip = c->drawing->clip;
    clip->imageWidth = frame->width;
    clip->imageHeight = frame->height;
    clip->drawX = (int32_t)dx + 450;
    clip->drawY = 300;
    GraphicsClipSpriteHorizontal(clip);
    GraphicsClipSpriteVertical(clip);
    if (clip->verticalClip == 5) return;
    const SpriteRleBlitTarget target = {
        c->drawing->surfacePixels, c->drawing->pitchBytes,
        clip->drawX, clip->drawY, clip->imageWidth, clip->visibleHeight,
        clip->clippedTop, clip->destinationRowSkip, clip->clippedLeft * 2,
        clip->clippedRight, *c->drawing->solidColor
    };
    if (clip->horizontalClip == 1)
        ImageBlitCompressedLeft(&target, frame->pixels);
    else if (clip->horizontalClip == 2)
        ImageBlitCompressedRight(&target, frame->pixels);
    else ImageBlitCompressed(&target, frame->pixels);
}
