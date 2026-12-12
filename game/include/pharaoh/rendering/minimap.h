#ifndef PHARAOH_RENDERING_MINIMAP_H
#define PHARAOH_RENDERING_MINIMAP_H
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/rendering/primitives.h"

typedef struct PharaohMinimap {
    const PharaohCityViewState *view;
    const PharaohCityProjectionLookup *projection; /* 0x0070E40C */
    PharaohSpriteClipState *clip;
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *buildings,*walkers; /* 0x00B4E6FC, 0x00B350DC */
    const uint8_t *edges,*random,*extra; /* 0x00B67D1C, 0x00ACF85C, 0x00ADC36C */
    const int32_t *pixel_mode,*overlay,*editor_active,*editor_view; /* 0x00E92DFC, 0x00E94E0C, 0x00605A3C, 0x006FDC50 */
    const uint8_t *color_variant,*show_all; /* 0x00784CB0, 0x00775680; BYTE tests */
    const int32_t *screen_width,*screen_height; /* 0x00E38DB0, 0x00E38DAC */
    /* Group first-image DWORDs of the sprite tags. */
    const int32_t *land,*rock,*trees,*water,*road,*building,*overlay_image,*garden,*black,*special; /* 0x00F56884, 0x00F5688C, 0x00F56894, 0x00F568A4, 0x00F568AC, 0x00F568B4, 0x00F568C4, 0x00F568D4, 0x00F568DC, 0x00F56B14 */
    const int32_t *terrain_02000000_image; /*0x00F56AB4, distinct from roadF568AC*/
    int32_t origin_x; /* native 0x0070E3DC */
    int32_t origin_y; /* native 0x0070E3D8 */
    int32_t scan_x;   /* native 0x0070E480 */
    int32_t scan_y;   /* native 0x0070E47C */
    int32_t left;     /* native 0x0070E3D4 */
    int32_t right;    /* native 0x0070E3CC */
    int32_t top;      /* native 0x0070E3D0 */
    int32_t bottom;   /* native 0x0070E3C8 */
    uint32_t tile;    /* native 0x0070E488 */
    int32_t pixel_x; /* native 0x00D3B5E0 */
    int32_t pixel_y; /* native 0x00D3B5DC */
    void *user_data;
    int32_t (*walker_land_kind)(void *,int32_t walker); /*0043EE10*/
    int32_t (*walker_ship_kind)(void *,int32_t walker); /*0043EEB0*/
    int32_t (*walker_other_kind)(void *,int32_t walker); /*0043E790*/
    int32_t (*draw_building)(void *,int32_t building,int32_t x,int32_t y); /*00439980*/
    void (*draw_image)(void *,int32_t image,int32_t x,int32_t y); /*0053F4A0*/
    void (*draw_pair)(void *,uint32_t color_pair,int32_t x,int32_t y); /*0040FC10*/
    void (*draw_view_rect)(void *,int32_t x,int32_t y,int32_t width,int32_t height,uint32_t color); /*004CD680*/
    void *walker_user_data,*pair_user_data; /*NULL retains user_data*/
    void *image_user_data; /*NULL retains user_data*/
    void *building_user_data; /*NULL retains user_data*/
} PharaohMinimap;
void pharaoh_minimap_draw(PharaohMinimap *,int32_t x,int32_t y,int32_t width,int32_t height);
struct PharaohSidebarContent;
void pharaoh_sidebar_bind_minimap(struct PharaohSidebarContent *,PharaohMinimap *);
#endif
