#pragma once

#include <stdint.h>

typedef struct DebugSpriteDirection {
    uint16_t imageIndex;
    uint16_t frameCount;
    const void *frames;
} DebugSpriteDirection;

typedef struct DebugSpriteAnimation {
    uint8_t reserved00[12];
    const DebugSpriteDirection *directions;
} DebugSpriteAnimation;

typedef struct DebugSprite {
    uint8_t reserved00[0x40];
    const DebugSpriteAnimation *animation;
    const DebugSpriteDirection *direction;
    float frame;
} DebugSprite;

void DebugSpriteSetFrame(DebugSprite *sprite, int32_t frame);
void DebugSpriteSetDirection(
    DebugSprite *sprite, uint32_t direction);
void DebugSpriteSetDirectionFrame(
    DebugSprite *sprite, uint32_t direction, int32_t frame);
int16_t DebugSpriteFirstFrame(void);
