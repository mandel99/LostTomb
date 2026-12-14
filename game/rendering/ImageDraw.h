#pragma once
#include "assets/SpriteLibraries.h"
#include "assets/SpriteFetchRows.h"
#include "rendering/Primitives.h"

typedef union ImageDrawCursor {
    const uint8_t *pixels;
    uint32_t offset;
} ImageDrawCursor;

typedef struct ImageDrawState {
    int32_t image, x, y;
    int32_t cropX, cropY, cropWidth, cropHeight;
    uint8_t drawType;
    ImageDrawCursor source;
} ImageDrawState;

typedef struct ImageDrawContext {
    const SpriteImageRecordContext *images;
    const uint8_t *const *imagePixels;
    const int32_t *imageCount;
    const SpriteLibrary *libraries;
    ImageDrawState *state;
    SpriteClipState *clip;
    uint8_t *surfacePixels;
    int32_t pitchBytes;
    const uint16_t *tint, *solidColor;
    const int32_t *screenWidth, *screenHeight, *specialImage, *pixelMode;
    const uint8_t *windowId;
    uint32_t terrainSourceBias;
    const FileReadPartContext *files;
    const SpritePixelLoadContext *pixelMemory;
    uint8_t **externalPixels;
    char *bitmapNameScratch; /* native persistent filename scratch */
} ImageDrawContext;

struct BitmapFont;
typedef struct ImageGlyphDrawBinding {
    ImageDrawContext *drawing;
    uint16_t *color; /* actual native 0x00D3B51C, shared with text drawing */
} ImageGlyphDrawBinding;
/* Concrete0053E590 endpoint for004CCA60; uses the already locked target. */
void ImageBindBitmapFont(struct BitmapFont *,ImageGlyphDrawBinding *);

/* Complete native0053E590 behavior with explicit assets, pixels and IO state.
 * Metadata links, image buffers and bitmap indices must be valid native data. */
int32_t ImageDraw(ImageDrawContext *context,
    int32_t image,int32_t x,int32_t y);
/* Whole Native0053FA40, explicit reflected entry; same actual asset/state views. */
int32_t ImageDrawMirrored(ImageDrawContext *context,
    int32_t image,int32_t x,int32_t y);
/* Native0053F4F0; imagePixels must contain the actual resident pointers. */
int32_t ImageDrawMasked(ImageDrawContext *context,
    int32_t image, int32_t x, int32_t y, uint32_t mask);
struct CityGroundOperations;
void CityGroundBindImageDraw(struct CityGroundOperations *operations,
    ImageDrawContext *context);
void CityGroundBindSpriteDraw(struct CityGroundOperations *operations,
    ImageDrawContext *context);
