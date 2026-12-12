#ifndef PHARAOH_ASSETS_IMAGE_DRAW_TYPE_IDS_H
#define PHARAOH_ASSETS_IMAGE_DRAW_TYPE_IDS_H
/* The sprite image record draw type (PharaohSpriteImageRecord.draw_type),
   as the image draw 0x0053E590 dispatches it: 0 is a plain sprite (raw
   with the F81F key, or run-length when compressed); a clipped 10, 12 or
   13 goes to the raw 16, 24 or 32 pixel square blits (0x00410FB0 and its
   neighbours) and a clipped 2 to the three-pixel L blit 0x00410F70; 20 is
   a compressed colour image (0x00410B10) and 30 an isometric tile drawn
   as a terrain diamond (0x00427A20) or footprint. Type 1 has no own path
   and stays numeric. */
typedef enum PharaohImageDrawType {
    ImageDrawPlain = 0,
    ImageDrawLPixel = 2,
    ImageDrawSquare16 = 10,
    ImageDrawSquare24 = 12,
    ImageDrawSquare32 = 13,
    ImageDrawCompressedColor = 20,
    ImageDrawIsometric = 30
} PharaohImageDrawType;
#endif
