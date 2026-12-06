#ifndef PHARAOH_RENDERING_PREVIEW_WRAPPERS_H
#define PHARAOH_RENDERING_PREVIEW_WRAPPERS_H
#include <stdint.h>
#include <stddef.h>

#include <stdint.h>
typedef struct PharaohPreviewBindings {
    void (*draw_tiles)(void *receiver,const void *table,int32_t count); /* 0x00545FC0 */
    void (*construct_base)(void *receiver); /* 0x004E5210 */
    uintptr_t vtable; /* 0x005701A0 */
} PharaohPreviewBindings;
typedef struct PharaohObjectStaticBindings {
    void *object_a; /* 0x00E92BF8 */
    void *sprite_object; /* 0x00F55BB0 */
    uintptr_t (*construct_a)(void *); /* 0x0055E38B */
    void *(*construct_sprite)(void *); /* 0x0053DA90 */
} PharaohObjectStaticBindings;

/* 0x005456E0 */
void pharaoh_preview_draw_tiles_a7(const PharaohPreviewBindings *c,void *receiver);
/* 0x00558B80 */
void pharaoh_preview_draw_tiles_9e(const PharaohPreviewBindings *c,void *receiver);
/* 0x00555E20 */
void pharaoh_preview_draw_tiles_1b5(const PharaohPreviewBindings *c,void *receiver);
/* 0x0054F410 */
void pharaoh_preview_draw_tiles_201(const PharaohPreviewBindings *c,void *receiver);
/* 0x00545F80 */
void *pharaoh_preview_construct(const PharaohPreviewBindings *c,void *receiver);
/* 0x004CDF80 */
uintptr_t pharaoh_static_construct_object_a(const PharaohObjectStaticBindings *c);
/* 0x0053DA60 */
void *pharaoh_static_construct_sprite_object(const PharaohObjectStaticBindings *c);
#endif
