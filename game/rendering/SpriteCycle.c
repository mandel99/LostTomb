#include "rendering/SpriteCycle.h"
#include "rendering/DebugSprite.h"
#include "core/X87Numeric.h"

#include <math.h>
#include <string.h>

static uint16_t ReadU16(const void *source)
{
    uint16_t value;
    memcpy(&value, source, sizeof(value));
    return value;
}

static float CycleLength(const SpriteCycle *cycle)
{
    return (float)ReadU16(cycle->variant + 2);
}

static uint16_t CycleRepeatCount(const SpriteCycle *cycle)
{
    const uint32_t shift = (cycle->descriptor[0] & 7u) == 4u;
    return (uint16_t)((uint32_t)cycle->descriptor[3] << shift);
}

/* Returns the native x87 C0 bit: set for less-than and unordered. */
static uint32_t CycleLess(const SpriteCycle *cycle, float limit)
{
#if defined(_MSC_VER) && defined(_M_IX86)
    uint16_t status;
    __asm {
        mov eax, cycle
        fld dword ptr [eax+48h]
        fcomp limit
        fnstsw status
    }
    return (uint32_t)(status & 0x100u);
#else
    return (uint32_t)(isnan(cycle->frame) || isnan(limit) ||
        cycle->frame < limit) << 8;
#endif
}

/* Stores binary32 but compares the still-extended x87 result, as native. */
static uint32_t CycleSum(SpriteCycle *cycle, float step,
    int subtract, float limit)
{
#if defined(_MSC_VER) && defined(_M_IX86)
    uint16_t status;
    if (subtract != 0) {
        __asm {
            mov eax, cycle
            fld dword ptr [eax+48h]
            fsub step
            fst dword ptr [eax+48h]
            fcomp limit
            fnstsw status
        }
    } else {
        __asm {
            mov eax, cycle
            fld step
            fadd dword ptr [eax+48h]
            fst dword ptr [eax+48h]
            fcomp limit
            fnstsw status
        }
    }
    return (uint32_t)(status & 0x100u);
#else
    const float result = subtract != 0 ? cycle->frame - step :
        cycle->frame + step;
    cycle->frame = result;
    return (uint32_t)(isnan(result) || isnan(limit) || result < limit) << 8;
#endif
}

static void CycleSetLastFrame(SpriteCycle *cycle, float countValue)
{
#if defined(_MSC_VER) && defined(_M_IX86)
    static const float one = 1.0f;
    __asm {
        mov eax, cycle
        fld countValue
        fsub dword ptr one
        fstp dword ptr [eax+48h]
    }
#else
    cycle->frame = countValue - 1.0f;
#endif
}

/* Each native procedure stays a separate call, as in the EXE. */
__declspec(noinline) uint32_t SpriteCycleAddForward(
    SpriteCycle *cycle, float step)
{
    return CycleSum(cycle, step, 0, CycleLength(cycle)) == 0u;
}

__declspec(noinline) uint32_t SpriteCycleAddReverse(
    SpriteCycle *cycle, float step)
{
    return CycleSum(cycle, step, 0, 0.0f) != 0u;
}

__declspec(noinline) uint32_t SpriteCycleWrapForward(SpriteCycle *cycle)
{
    const float length = CycleLength(cycle);
    uint32_t finished = 0;

    while (CycleLess(cycle, length) == 0u && finished == 0u) {
        const uint32_t less = CycleSum(cycle, length, 1, length);
        if (cycle->repeatsRemaining != 0u) {
            --cycle->repeatsRemaining;
            if (cycle->repeatsRemaining == 0u) {
                if (less == 0u) CycleSetLastFrame(cycle, length);
                cycle->repeatsRemaining = CycleRepeatCount(cycle);
                finished = 1;
            }
        }
    }
    return finished;
}

__declspec(noinline) uint32_t SpriteCycleWrapReverse(SpriteCycle *cycle)
{
    const float length = CycleLength(cycle);
    uint32_t finished = 0;

    while (CycleLess(cycle, 0.0f) != 0u && finished == 0u) {
        const uint32_t less = CycleSum(cycle, length, 0, 0.0f);
        if (cycle->repeatsRemaining != 0u) {
            --cycle->repeatsRemaining;
            if (cycle->repeatsRemaining == 0u) {
                if (less != 0u) cycle->frame = 0.0f;
                cycle->repeatsRemaining = CycleRepeatCount(cycle);
                finished = 1;
            }
        }
    }
    return finished;
}

/* The already-owned 55D290/2E0/300/750 methods operate on this same native
 * object. Keep their canonical owners and use the established typed overlay. */
_Static_assert(offsetof(SpriteCycle, currentAction) ==
    offsetof(DebugSprite, animation) &&
    offsetof(SpriteCycle, currentVariant) ==
    offsetof(DebugSprite, direction) &&
    offsetof(SpriteCycle, frame) == offsetof(DebugSprite, frame) &&
    sizeof(SpriteCycleVariant) == sizeof(DebugSpriteDirection),
    "shared debug sprite member view");

/* These small arithmetic boundaries retain native inherited x87 PC/RC,
 * extended intermediates and the two intentional binary32 ratio spills. */
static const float directionFullTurn = 360.0f;
static const float directionHalfTurn = 180.0f;
static const float directionUnmirroredOrigin = 225.0f;
static const float directionMirroredOrigin = 135.0f;
static const float directionHalf = 0.5f;
static const float directionOne = 1.0f;
static const float directionZero = 0.0f;

static void DirectionOrigin(Float80 *value, int32_t sectorOffset,
    float angle, int mirrored)
{
    __asm { fild sectorOffset }
    __asm { fld angle }
    if (mirrored != 0) { __asm { fsub directionMirroredOrigin } }
    else { __asm { fadd directionUnmirroredOrigin } }
    __asm { fsubr directionFullTurn }
    __asm { faddp st(1), st(0) }
    __asm { mov eax, value }
    __asm { fstp tbyte ptr [eax] }
}

static uint16_t DirectionCompare(const Float80 *value, float limit)
{
    uint16_t status;
    __asm {
        mov eax, value
        fld tbyte ptr [eax]
        fcomp limit
        fnstsw status
    }
    return status;
}

static void DirectionAdjust(Float80 *value, int subtract)
{
    __asm { mov eax, value }
    __asm { fld tbyte ptr [eax] }
    if (subtract != 0) { __asm { fsub directionFullTurn } }
    else { __asm { fadd directionFullTurn } }
    __asm { mov eax, value }
    __asm { fstp tbyte ptr [eax] }
}

static uint16_t DirectionMirroredHalf(const Float80 *value,
    int32_t steps, float *stepSize, float *roundedRatio)
{
    uint16_t status;
    __asm {
        mov eax, value
        fld tbyte ptr [eax]
        fild steps
        fld directionFullTurn
        fdiv st(0), st(1)
        mov eax, stepSize
        fstp dword ptr [eax]
        fld st(1)
        fdiv dword ptr [eax]
        mov eax, roundedRatio
        fst dword ptr [eax]
        fxch st(1)
        fmul directionHalf
        fxch st(1)
        fcompp
        fnstsw status
        fstp st(0)
    }
    return status;
}

static void DirectionReflectedRatio(Float80 *result,
    const Float80 *value, float stepSize)
{
    __asm {
        mov eax, value
        fld tbyte ptr [eax]
        fld directionFullTurn
        fsub st(0), st(1)
        fdiv stepSize
        fadd directionOne
        mov eax, result
        fstp tbyte ptr [eax]
        fstp st(0)
    }
}

static void DirectionUnmirroredRatio(Float80 *result,
    const Float80 *value, int32_t count)
{
    __asm {
        mov eax, value
        fld tbyte ptr [eax]
        fild count
        fdivr directionFullTurn
        fdivr st(0), st(1)
        mov eax, result
        fstp tbyte ptr [eax]
        fstp st(0)
    }
}

static void DirectionFloat80(Float80 *result, float value)
{
    __asm {
        fld value
        mov eax, result
        fstp tbyte ptr [eax]
    }
}

__declspec(noinline) SpriteDirection *SpriteDirectionFromAngle(
    SpriteDirection *output, const SpriteCycleAction *action,
    float angle)
{
    Float80 value, ratio;
    uint16_t index = 0, status;
    uint32_t mirrored = 0;
    int32_t count = action->directions, steps;
    float stepSize, roundedRatio;

    if (count <= 1) {
        DirectionFloat80(&value, angle);
        mirrored = (DirectionCompare(&value, directionHalfTurn) & 0x100u) == 0;
    } else if ((action->flags & 0x80u) != 0) {
        steps = count * 2 - 2;
        DirectionOrigin(&value, 360 / (steps * 2), angle, 1);
        while ((DirectionCompare(&value, directionZero) & 0x100u) != 0)
            DirectionAdjust(&value, 0);
        while ((DirectionCompare(&value, directionFullTurn) & 0x100u) == 0)
            DirectionAdjust(&value, 1);
        status = DirectionMirroredHalf(&value, steps, &stepSize,
            &roundedRatio);
        if ((status & 0x4100u) != 0) {
            DirectionFloat80(&ratio, roundedRatio);
        } else {
            DirectionReflectedRatio(&ratio, &value, stepSize);
            mirrored = 1;
        }
        index = (uint16_t)(uint32_t)X87Truncate80(&ratio);
    } else {
        DirectionOrigin(&value, 360 / (count * 2), angle, 0);
        /* Native performs one correction here, unlike the mirrored loops. */
        if ((DirectionCompare(&value, directionZero) & 0x100u) != 0)
            DirectionAdjust(&value, 0);
        else if ((DirectionCompare(&value, directionFullTurn) & 0x100u) == 0)
            DirectionAdjust(&value, 1);
        DirectionUnmirroredRatio(&ratio, &value, count);
        index = (uint16_t)(uint32_t)X87Truncate80(&ratio);
    }
    output->index = index;
    output->mirrored = mirrored;
    return output;
}

__declspec(noinline) uint16_t SpriteCycleDirection(SpriteCycle *cycle)
{
    const SpriteCycleAction *action;
    SpriteDirection output;
    volatile float angle;

    if (cycle->source == NULL || cycle->source->data == NULL) return 0;
    action = cycle->currentAction;
    /* The real embedded object's virtual method is called. Its extended ST0
     * result crosses the native binary32 spill before the direction mapper. */
    angle = cycle->orientation.methods->angle(&cycle->orientation);
    SpriteDirectionFromAngle(&output, action, angle);
    if (output.mirrored != 0) cycle->flags |= 1u;
    else cycle->flags &= ~1u;
    return output.index;
}

static uint16_t CycleCountCompare(uint32_t count,
    const SpriteCycle *cycle)
{
    uint16_t status;
    __asm {
        fild count
        mov eax, cycle
        fcomp dword ptr [eax+48h]
        fnstsw status
    }
    return status;
}

static void CycleActionRate(SpriteCycle *cycle, uint32_t rate)
{
    __asm {
        fild rate
        mov eax, cycle
        fstp dword ptr [eax+50h]
    }
}

__declspec(noinline) void SpriteCycleSelectAction(SpriteCycle *cycle,
    uint16_t action, int16_t frame)
{
    const SpriteCycleSourceData *data;
    const SpriteCycleAction *descriptor;
    const SpriteCycleVariant *variants;
    const SpriteCycleImage *first, *middle;
    uint16_t variant, status;
    uint32_t count, directions;

    if (cycle->source == NULL) return;
    if (action != 0) {
        data = cycle->source->data;
        if (action >= data->actionCount)
            action = (uint16_t)(data->actionCount - 1u);
    }
    cycle->flags &= ~0x100u;
    cycle->action = action;
    data = cycle->source != NULL ? cycle->source->data : NULL;
    cycle->currentAction = data->actions + action;
    variant = SpriteCycleDirection(cycle);
    if (frame == 1000)
        DebugSpriteSetDirection((DebugSprite *)(void *)cycle,
            variant);
    else
        DebugSpriteSetDirectionFrame(
            (DebugSprite *)(void *)cycle, variant, frame);

    descriptor = cycle->currentAction;
    cycle->repeatsRemaining = (uint16_t)((uint32_t)descriptor->repeats <<
        ((descriptor->mode & 7u) == 4u));
    if (frame == 0)
        DebugSpriteSetFrame((DebugSprite *)(void *)cycle,
            DebugSpriteFirstFrame());
    count = cycle->currentVariant->frameCount;
    status = CycleCountCompare(count, cycle);
    if ((status & 0x4100u) != 0)
        DebugSpriteSetFrame((DebugSprite *)(void *)cycle,
            (int16_t)(count - 1u));
    descriptor = cycle->currentAction;
    CycleActionRate(cycle, descriptor->rate);
    directions = descriptor->directions;
    if (directions > 1u) {
        variants = descriptor->variants;
        directions = descriptor->directions;
        middle = variants[directions >> 1].images;
        first = variants[0].images;
        cycle->width = first->extent;
        cycle->height = middle->extent;
        cycle->anchor = (int32_t)middle->anchor - cycle->width / 2;
    }
}

__declspec(noinline) void SpriteCycleSetAction(SpriteCycle *cycle,
    uint16_t action)
{
    SpriteCycleSelectAction(cycle, action, 0);
}

/* Native constants at 0x005702A8/AC: bits 447A0000/392EC33E. */
static const float cycleMilliseconds = 1000.0f;
static const float cycleStepScale = 0.000166666664881631731987f;

static uint32_t CycleScaledStep(const SpriteCycle *cycle,
    const SpriteCycleClockView *clock, float *output)
{
    Float80 delta, ratio;
    uint64_t elapsed;
    int32_t divisor;
    float step, fps;
    uint16_t status;

    __asm {
        mov eax, cycle
        fld dword ptr [eax+50h]
        fmul dword ptr [eax+4ch]
        fmul cycleStepScale
        fst dword ptr step
        fstp tbyte ptr delta
    }
    if (*clock->timedMode != 0) {
        elapsed = *clock->elapsed;
        fps = *clock->framesPerSecond;
        __asm {
            fld cycleMilliseconds
            fdiv fps
            fstp tbyte ptr ratio
        }
        /* FTOL returns signed64; FIDIV consumes its signed low DWORD. */
        divisor = (int32_t)(uint32_t)X87Truncate80(&ratio);
        __asm {
            fld tbyte ptr delta
            fild qword ptr elapsed
            fidiv divisor
            fmulp st(1), st(0)
            fstp tbyte ptr delta
        }
    }
    __asm {
        fld tbyte ptr delta
        fst dword ptr step
        fcomp directionZero
        fnstsw status
    }
    *output = step;
    return (status & 0x100u) != 0;
}

__declspec(noinline) uint32_t SpriteCycleTick(SpriteCycle *cycle,
    const SpriteCycleClockView *clock)
{
    float step;
    const uint32_t negative = CycleScaledStep(cycle, clock, &step);
    if (negative != 0) {
        if (SpriteCycleAddReverse(cycle, step) != 0)
            return SpriteCycleWrapReverse(cycle);
    } else if (SpriteCycleAddForward(cycle, step) != 0) {
        return SpriteCycleWrapForward(cycle);
    }
    return 0;
}

__declspec(noinline) uint32_t SpriteCycleFinished(SpriteCycle *cycle,
    const SpriteCycleClockView *clock)
{
    return SpriteCycleTick(cycle, clock) != 0;
}

__declspec(noinline) uint32_t SpriteCycleStopWhenFinished(SpriteCycle *cycle,
    const SpriteCycleClockView *clock)
{
    if (SpriteCycleTick(cycle, clock) == 0) return 0;
    cycle->flags |= 8u;
    return 1;
}

__declspec(noinline) uint32_t SpriteCycleHoldLastFrame(SpriteCycle *cycle,
    const SpriteCycleClockView *clock)
{
    Float80 frame80;
    int32_t frame;
    DirectionFloat80(&frame80, cycle->frame);
    frame = (int16_t)(uint32_t)X87Truncate80(&frame80);
    if (frame == (int32_t)cycle->currentVariant->frameCount - 1) {
        cycle->flags |= 0x100u;
        return 1;
    }
    if (SpriteCycleTick(cycle, clock) == 0) return 0;
    DebugSpriteSetFrame((DebugSprite *)(void *)cycle,
        (int16_t)(cycle->currentVariant->frameCount - 1u));
    return 1;
}

__declspec(noinline) uint32_t SpriteCycleNextAction(SpriteCycle *cycle,
    const SpriteCycleClockView *clock)
{
    if (SpriteCycleTick(cycle, clock) == 0) return 0;
    SpriteCycleSetAction(cycle, cycle->currentAction->nextAction);
    return 1;
}

uint32_t SpriteCycleDispatch(SpriteCycle *cycle,
    const SpriteCycleClockView *clock)
{
    uint32_t result;
    if (cycle->source == NULL) return 0;
    switch (cycle->currentAction->mode & 7u) {
    case 0:
    case 4:
        result = SpriteCycleFinished(cycle, clock);
        break;
    case 1:
        /* Native returns directly without the common completion-flag store. */
        return SpriteCycleHoldLastFrame(cycle, clock);
    case 2:
        result = SpriteCycleStopWhenFinished(cycle, clock);
        break;
    case 3:
        result = SpriteCycleNextAction(cycle, clock);
        break;
    default:
        result = 0;
        break;
    }
    if (result != 0) cycle->flags |= 0x100u;
    else cycle->flags &= ~0x100u;
    return result;
}
