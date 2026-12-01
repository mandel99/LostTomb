#ifndef PHARAOH_SPRITE_MANAGER_LIFECYCLE_LIVE_H
#define PHARAOH_SPRITE_MANAGER_LIFECYCLE_LIVE_H
#include <stddef.h>
#include <stdint.h>
#include "pharaoh/runtime/crt_eh_vector.h"
#include "pharaoh/runtime/lifecycle_guard_live.h"
/* Raw Win32 receiver layout. The existing normalized SpriteLibrary type has
   a different layout; the bridge must not cast this record to that type. */
typedef struct PharaohSpriteManagerLibraryLive {
    uint8_t name_first_byte;
    uint8_t reserved_01[0xcc24-1];
    uint32_t allocation_word;
    uint32_t native_cc28,native_cc2c,native_cc30;
    uint8_t reserved_cc34[8];
} PharaohSpriteManagerLibraryLive;
typedef struct PharaohSpriteManagerLive {
    uint8_t reserved_00[0x1f40];
    PharaohSpriteManagerLibraryLive libraries[30];
    uint8_t reserved_180e48[0x30f5c0-0x180e48];
    uint32_t scratch_pixel_word, alternate_pixel_word;
} PharaohSpriteManagerLive;
_Static_assert(sizeof(PharaohSpriteManagerLibraryLive)==0xcc3c,"native library stride");
_Static_assert(offsetof(PharaohSpriteManagerLibraryLive,allocation_word)==0xcc24,"pixel allocation");
_Static_assert(offsetof(PharaohSpriteManagerLive,libraries)==0x1f40,"native library offset");
_Static_assert(offsetof(PharaohSpriteManagerLive,scratch_pixel_word)==0x30f5c0,"scratch pixel pointer");
_Static_assert(offsetof(PharaohSpriteManagerLive,alternate_pixel_word)==0x30f5c4,"alternate pixel pointer");
typedef struct PharaohSpriteManagerLifecycleLive {
    const PharaohCrtEhVectorHost *vector;
    const PharaohLifecycleGuardLive *guard;
    void *user_data;
    /* 0x0053DB60: bind to pharaoh_sprite_libraries_reset with live native
       layout conversion. Must preserve reset side effects on the receiver. */
    void (*reset_libraries)(void *user_data, PharaohSpriteManagerLive *object);
    /* 0x00561A2B: bridge native pointer word to pharaoh_crt_free. */
    void (*release_allocation)(void *user_data, uint32_t allocation_word);
} PharaohSpriteManagerLifecycleLive;
PharaohSpriteManagerLive *pharaoh_sprite_manager_construct_live(
    const PharaohSpriteManagerLifecycleLive *c, PharaohSpriteManagerLive *object); /* 0x0053DA90 */
void pharaoh_sprite_manager_destroy_live(
    const PharaohSpriteManagerLifecycleLive *c, PharaohSpriteManagerLive *object); /* 0x0053DB00 */
#endif
