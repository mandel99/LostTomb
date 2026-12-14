#include "rendering/DebugSprite.h"

#include <stddef.h>

_Static_assert(sizeof(DebugSpriteDirection) == 8 &&
    offsetof(DebugSpriteDirection, frameCount) == 2,
    "debug sprite direction layout");
_Static_assert(offsetof(DebugSpriteAnimation, directions) == 0x0c,
    "debug sprite animation layout");
_Static_assert(offsetof(DebugSprite, animation) == 0x40 &&
    offsetof(DebugSprite, direction) == 0x44 &&
    offsetof(DebugSprite, frame) == 0x48,
    "debug sprite field layout");

/* Complete C translation of Pharaoh.exe 0x0055D290. */
void DebugSpriteSetFrame(DebugSprite *sprite, int32_t input)
{
    int16_t frame = (int16_t)input;
    if (sprite->direction == NULL) return;
    const uint16_t count = sprite->direction->frameCount;
    while (frame < 0) frame = (int16_t)((uint16_t)frame + count);
    while ((int32_t)count <= (int32_t)frame) {
        frame = (int16_t)((int32_t)frame % (int32_t)count);
    }
    sprite->frame = (float)(int32_t)frame;
}

/* Complete C translation of Pharaoh.exe 0x0055D2E0. */
void DebugSpriteSetDirection(
    DebugSprite *sprite, uint32_t direction)
{
    if (sprite->animation != NULL) {
        sprite->direction = sprite->animation->directions +
            (direction & UINT32_C(0xffff));
    }
}

/* Complete C translation of Pharaoh.exe 0x0055D300. */
void DebugSpriteSetDirectionFrame(
    DebugSprite *sprite, uint32_t direction, int32_t input)
{
    if (sprite->animation != NULL) {
        DebugSpriteSetDirection(sprite, direction);
        sprite->frame = (float)(int32_t)(int16_t)input;
    }
}

/* Complete C translation of Pharaoh.exe 0x0055D750. */
int16_t DebugSpriteFirstFrame(void)
{
    return 0;
}
