#pragma once
#include <stdint.h>
#include <stddef.h>

#include <stdint.h>
typedef struct PreviewBindings {
    void (*drawTiles)(void *receiver,const void *table,int32_t count); /* 0x00545FC0 */
    void (*constructBase)(void *receiver); /* 0x004E5210 */
    uintptr_t vtable; /* 0x005701A0 */
} PreviewBindings;
typedef struct ObjectStaticBindings {
    void *objectA; /* 0x00E92BF8 */
    void *spriteObject; /* 0x00F55BB0 */
    uintptr_t (*constructA)(void *); /* 0x0055E38B */
    void *(*constructSprite)(void *); /* 0x0053DA90 */
} ObjectStaticBindings;

/* 0x005456E0 */
void PreviewDrawTilesA7(const PreviewBindings *c,void *receiver);
/* 0x00558B80 */
void PreviewDrawTiles9e(const PreviewBindings *c,void *receiver);
/* 0x00555E20 */
void PreviewDrawTiles1b5(const PreviewBindings *c,void *receiver);
/* 0x0054F410 */
void PreviewDrawTiles201(const PreviewBindings *c,void *receiver);
/* 0x00545F80 */
void *PreviewConstruct(const PreviewBindings *c,void *receiver);
/* 0x004CDF80 */
uintptr_t StaticConstructObjectA(const ObjectStaticBindings *c);
/* 0x0053DA60 */
void *StaticConstructSpriteObject(const ObjectStaticBindings *c);
