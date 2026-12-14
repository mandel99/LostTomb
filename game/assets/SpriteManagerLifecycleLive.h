#pragma once
#include <stddef.h>
#include <stdint.h>
#include "runtime/CrtEhVector.h"
#include "runtime/LifecycleGuardLive.h"
/* Raw Win32 receiver layout. The existing normalized SpriteLibrary type has
   a different layout; the bridge must not cast this record to that type. */
typedef struct SpriteManagerLibraryLive {
    uint8_t nameFirstByte;
    uint8_t reserved01[0xcc24-1];
    uint32_t allocationWord;
    uint32_t nativeCc28,nativeCc2c,nativeCc30;
    uint8_t reservedCc34[8];
} SpriteManagerLibraryLive;
typedef struct SpriteManagerLive {
    uint8_t reserved00[0x1f40];
    SpriteManagerLibraryLive libraries[30];
    uint8_t reserved180e48[0x30f5c0-0x180e48];
    uint32_t scratchPixelWord, alternatePixelWord;
} SpriteManagerLive;
_Static_assert(sizeof(SpriteManagerLibraryLive)==0xcc3c,"native library stride");
_Static_assert(offsetof(SpriteManagerLibraryLive,allocationWord)==0xcc24,"pixel allocation");
_Static_assert(offsetof(SpriteManagerLive,libraries)==0x1f40,"native library offset");
_Static_assert(offsetof(SpriteManagerLive,scratchPixelWord)==0x30f5c0,"scratch pixel pointer");
_Static_assert(offsetof(SpriteManagerLive,alternatePixelWord)==0x30f5c4,"alternate pixel pointer");
typedef struct SpriteManagerLifecycleLive {
    const CrtEhVectorHost *vector;
    const LifecycleGuardLive *guard;
    void *userData;
    /* 0x0053DB60: bind to SpriteLibrariesReset with live native
       layout conversion. Must preserve reset side effects on the receiver. */
    void (*resetLibraries)(void *userData, SpriteManagerLive *object);
    /* 0x00561A2B: bridge native pointer word to CrtFree. */
    void (*releaseAllocation)(void *userData, uint32_t allocationWord);
} SpriteManagerLifecycleLive;
SpriteManagerLive *SpriteManagerConstructLive(
    const SpriteManagerLifecycleLive *c, SpriteManagerLive *object); /* 0x0053DA90 */
void SpriteManagerDestroyLive(
    const SpriteManagerLifecycleLive *c, SpriteManagerLive *object); /* 0x0053DB00 */
