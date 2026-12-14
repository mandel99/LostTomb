#pragma once

#include <stddef.h>
#include <stdint.h>
#include "map/OrientationIds.h"

typedef struct SpriteCycleImage {
    uint16_t reserved00;
    uint16_t extent;
    uint16_t anchor;
} SpriteCycleImage;

typedef struct SpriteCycleVariant {
    uint16_t reserved00;
    uint16_t frameCount;
    const SpriteCycleImage *images;
} SpriteCycleVariant;

typedef struct SpriteCycleAction {
    uint8_t mode, flags, rate, repeats, nextAction;
    uint8_t reserved05[6];
    uint8_t directions;
    const SpriteCycleVariant *variants;
} SpriteCycleAction;

typedef struct SpriteCycleSourceData {
    uint8_t reserved00[0x1a];
    uint16_t actionCount;
    const SpriteCycleAction *actions;
} SpriteCycleSourceData;

typedef struct SpriteCycleSource {
    uint8_t reserved00[8];
    const SpriteCycleSourceData *data;
} SpriteCycleSource;

typedef struct SpriteCycleOrientation SpriteCycleOrientation;
typedef struct SpriteCycleOrientationMethods {
    float (*angle)(SpriteCycleOrientation *orientation);
} SpriteCycleOrientationMethods;

/* Native embedded subobject at cycle+4; the C virtual interface passes an
 * explicit receiver (it is not a binary-compatible native method table).
 * The native first virtual method returns ST0.
 * Actual implementations must provide this method; no default is supplied. */
struct SpriteCycleOrientation {
    const SpriteCycleOrientationMethods *methods;
};

/* The native animation clock cells; the debug frame 0x004E61F0 writes them. */
typedef struct SpriteCycleClockView {
    uint32_t *timedMode;       /* 0x006044B0 */
    uint32_t *elapsed;          /* 0x012651A0, unsigned */
    float *framesPerSecond;   /* 0x006044AC, binary32 */
} SpriteCycleClockView;

typedef struct SpriteDirection {
    uint16_t index;
    uint32_t mirrored;
} SpriteDirection;

typedef struct SpriteCycle {
    uint32_t reserved00;
    SpriteCycleOrientation orientation;
    uint8_t reserved08[0x10];
    int32_t width, height, anchor;
    uint8_t reserved24[0x10];
    uint32_t flags;
    const SpriteCycleSource *source;
    uint16_t action;
    uint16_t reserved3e;
    union {
        const uint8_t *descriptor;
        const SpriteCycleAction *currentAction;
    };
    union {
        const uint8_t *variant;
        const SpriteCycleVariant *currentVariant;
    };
    float frame;
    float playbackRate;
    float actionRate;
    uint8_t reserved54[0x24];
    uint16_t repeatsRemaining;
} SpriteCycle;

_Static_assert(offsetof(SpriteCycle, descriptor) == 0x40 &&
    offsetof(SpriteCycle, variant) == 0x44 &&
    offsetof(SpriteCycle, frame) == 0x48 &&
    offsetof(SpriteCycle, repeatsRemaining) == 0x78,
    "native sprite cycle layout");
_Static_assert(sizeof(SpriteCycleAction) == 16 &&
    offsetof(SpriteCycleAction, directions) == 11 &&
    sizeof(SpriteCycleVariant) == 8 &&
    offsetof(SpriteCycleSourceData, actions) == 0x1c &&
    offsetof(SpriteCycle, width) == 0x18 &&
    offsetof(SpriteCycle, orientation) == 4,
    "native sprite controller data layout");

/* Native 0x0055D330/460. frame=1000 keeps the existing frame. The unused
 * native middle argument and private by-value argument-slot writes are absent. */
void SpriteCycleSelectAction(SpriteCycle *cycle,
    uint16_t action, int16_t frame);
void SpriteCycleSetAction(SpriteCycle *cycle,
    uint16_t action);
/* Native 0x0055D4F0/6D0/760/780/7B0/810. */
uint32_t SpriteCycleTick(SpriteCycle *cycle,
    const SpriteCycleClockView *clock);
uint32_t SpriteCycleDispatch(SpriteCycle *cycle,
    const SpriteCycleClockView *clock);
uint32_t SpriteCycleFinished(SpriteCycle *cycle,
    const SpriteCycleClockView *clock);
uint32_t SpriteCycleStopWhenFinished(SpriteCycle *cycle,
    const SpriteCycleClockView *clock);
uint32_t SpriteCycleHoldLastFrame(SpriteCycle *cycle,
    const SpriteCycleClockView *clock);
uint32_t SpriteCycleNextAction(SpriteCycle *cycle,
    const SpriteCycleClockView *clock);
/* Native 0x0055D840/9C0. Only the logical WORD index and mirror flag are
 * exposed; native private stack padding is outside these interfaces. */
uint16_t SpriteCycleDirection(SpriteCycle *cycle);
SpriteDirection *SpriteDirectionFromAngle(
    SpriteDirection *output, const SpriteCycleAction *action,
    float angle);

/* Native entries 0x0055D480, 0x0055D4C0, 0x0055D590 and 0x0055D630. */
uint32_t SpriteCycleAddForward(
    SpriteCycle *cycle, float step);
uint32_t SpriteCycleAddReverse(
    SpriteCycle *cycle, float step);
uint32_t SpriteCycleWrapForward(SpriteCycle *cycle);
uint32_t SpriteCycleWrapReverse(SpriteCycle *cycle);
