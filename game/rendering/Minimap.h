#pragma once
#include "runtime/CityView.h"
#include "rendering/Primitives.h"

typedef struct Minimap {
    const CityViewState *view;
    const CityProjectionLookup *projection; /* 0x0070E40C */
    SpriteClipState *clip;
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *buildings,*walkers; /* 0x00B4E6FC, 0x00B350DC */
    const uint8_t *edges,*random,*extra; /* 0x00B67D1C, 0x00ACF85C, 0x00ADC36C */
    const int32_t *pixelMode,*overlay,*editorActive,*editorView; /* 0x00E92DFC, 0x00E94E0C, 0x00605A3C, 0x006FDC50 */
    const uint8_t *colorVariant,*showAll; /* 0x00784CB0, 0x00775680; BYTE tests */
    const int32_t *screenWidth,*screenHeight; /* 0x00E38DB0, 0x00E38DAC */
    /* Group first-image DWORDs of the sprite tags. */
    const int32_t *land,*rock,*trees,*water,*road,*building,*overlayImage,*garden,*black,*special; /* 0x00F56884, 0x00F5688C, 0x00F56894, 0x00F568A4, 0x00F568AC, 0x00F568B4, 0x00F568C4, 0x00F568D4, 0x00F568DC, 0x00F56B14 */
    const int32_t *terrain02000000Image; /*0x00F56AB4, distinct from roadF568AC*/
    int32_t originX; /* native 0x0070E3DC */
    int32_t originY; /* native 0x0070E3D8 */
    int32_t scanX;   /* native 0x0070E480 */
    int32_t scanY;   /* native 0x0070E47C */
    int32_t left;     /* native 0x0070E3D4 */
    int32_t right;    /* native 0x0070E3CC */
    int32_t top;      /* native 0x0070E3D0 */
    int32_t bottom;   /* native 0x0070E3C8 */
    uint32_t tile;    /* native 0x0070E488 */
    int32_t pixelX; /* native 0x00D3B5E0 */
    int32_t pixelY; /* native 0x00D3B5DC */
    void *userData;
    int32_t (*walkerLandKind)(void *,int32_t walker); /*0043EE10*/
    int32_t (*walkerShipKind)(void *,int32_t walker); /*0043EEB0*/
    int32_t (*walkerOtherKind)(void *,int32_t walker); /*0043E790*/
    int32_t (*drawBuilding)(void *,int32_t building,int32_t x,int32_t y); /*00439980*/
    void (*drawImage)(void *,int32_t image,int32_t x,int32_t y); /*0053F4A0*/
    void (*drawPair)(void *,uint32_t colorPair,int32_t x,int32_t y); /*0040FC10*/
    void (*drawViewRect)(void *,int32_t x,int32_t y,int32_t width,int32_t height,uint32_t color); /*004CD680*/
    void *walkerUserData,*pairUserData; /*NULL retains userData*/
    void *imageUserData; /*NULL retains userData*/
    void *buildingUserData; /*NULL retains userData*/
} Minimap;
void MinimapDraw(Minimap *,int32_t x,int32_t y,int32_t width,int32_t height);
struct SidebarContent;
void SidebarBindMinimap(struct SidebarContent *,Minimap *);
