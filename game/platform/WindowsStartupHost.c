#include "assets/ImageGroups.h"
#include "platform/WindowsStartupHost.h"
#include "ui/MenuModeIds.h"
#include "ui/WindowIds.h"
#include "ui/MapSelectionRating.h"
#include "platform/WindowsApplicationWindow.h"
#include "platform/WindowsDisplayMode.h"
#include "platform/WindowsGraphics.h"
#include "platform/WindowsStartup.h"
#include "platform/WindowsStatusLog.h"
#include "platform/WindowsVideoIo.h"
#include "assets/SpritePixelConversion.h"
#include "ui/MainMenu.h"
#include "ui/BitmapFont.h"
#include "rendering/ImageDraw.h"
#include "ui/PanelFrame.h"
#include "ui/FullscreenImages.h"
#include "ui/NoticeScreen.h"
#include "ui/MenuButtonFrame.h"
#include "ui/LoadSaveDialog.h"
#include "ui/FileMenuDrawLive.h"
#include "ui/TextCursorLive.h"
#include "runtime/TextInputState.h"
#include "platform/WindowsGameInput.h"
#include "ui/CampaignMenu.h"
#include "runtime/MediaFileLive.h"
#include "scenario/ScenarioMetadata.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ddraw.h>

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <share.h>
#include "assets/ImageDrawTypeIds.h"

enum {
    GeneralLibraryIndex = 3,
    GeneralSystemImageCount = 200,
    /* Pharaoh_General.sg3 group 401 / 402 after its 200 system images. */
    GeneralOuterPanelLocalImage = 302,
    GeneralInnerPanelLocalImage = 446,
    StartupLoadingFirstRuntimeImage = 509,
    StartupExpansionLogoRuntimeImage = 900,
    StartupSystemImageCount = 200,
    StartupReservedRuntimeImageCount = 1
};

static const int32_t startingFavorByDifficulty[] = {
    70, 60, 50, 50, 40
};

static const char *const startupSpriteLibraries[
    SpriteLibraryCount] = {
    "Pharaoh_Unloaded", "SprMain", "Hyksos", "Pharaoh_General",
    "Pharaoh_Terrain", "SPHINX1A", "SPHINX1B", "SPHINX1C", "SPHINX1D",
    "SPHINX_EXTRA", "TEMPLE_NILE", "empire", "SprAmbient", "Pharaoh_Fonts",
    "Egyptian", "SprMain2", "expansion", "PyramidDummy", "CaesareumDummy",
    "LtHouseDummy", "LibMainDummy", "LibMainDummy", "LibMainDummy",
    "LibExtra", "MausCarryoverDummy", "TombThutDummy", "AbuSimbelDummy",
    "TombTutDummy", "TombSetiDummy", "TombRamDummy"
};

static int32_t MessageBoxMeasureText(void *userData, const char *text,
    int32_t font);

static void *AllocateSpriteMemory(void *userData, uint32_t byteCount)
{
    (void)userData;
    return malloc(byteCount);
}

static void ReleaseSpriteMemory(void *userData, void *allocation)
{
    (void)userData;
    free(allocation);
}

static int32_t ReadExternalSpritePixels(WindowsStartupHost *host,
    const char *path, uint32_t offset, uint8_t *destination,
    uint32_t byteCount)
{
    const FileReadOperations *const files = &host->fileOperations;
    ReadOnlyFile *file;
    size_t fileSize;
    size_t readCount;

    if (path == NULL || destination == NULL || byteCount == 0 ||
        offset > INT32_MAX || files->open == NULL || files->size == NULL ||
        files->read == NULL || files->seek == NULL || files->close == NULL) {
        return 0;
    }
    file = files->open(host->files.userData, path);
    if (file == NULL) return 0;
    fileSize = files->size(host->files.userData, file);
    if ((size_t)offset > fileSize ||
        (size_t)byteCount > fileSize - (size_t)offset ||
        files->seek(host->files.userData, file, (int32_t)offset, 0) != 0) {
        files->close(host->files.userData, file);
        return 0;
    }
    readCount = files->read(host->files.userData, destination, 1,
        byteCount, file);
    files->close(host->files.userData, file);
    return readCount == byteCount;
}

static int32_t LoadStartupModelText(void *userData, const char *filename,
    void *destination, uint32_t capacity, int32_t skipBytes)
{
    WindowsStartupHost *const host = userData;
    (void)capacity;
    return LoadGameData(&host->gameData, filename, destination,
        skipBytes);
}

static uint32_t StartupModelTextLength(void *userData,
    const char *filename)
{
    WindowsStartupHost *const host = userData;
    const int32_t fileBytes = FileSize(&host->fileSize, filename);
    return fileBytes > 0 ? (uint32_t)fileBytes : 0;
}

static void *OpenCampaignFile(void *userData, const char *filename,
    const char *mode, uint32_t shareFlags)
{
    (void)userData;
    return _fsopen(filename, mode, (int)shareFlags);
}

/* The CRT state the campaign parser shares: strtok's position, the ",="
   delimiters and the CRT character-type table of the current locale. */
static ByteTokenizer campaignTokenizer;
static const char *const campaignDelimiters = ",=";
static int32_t campaignLocaleWidth = 1;
static const uint16_t *campaignCharacterTable;

static uint32_t ClassifyCampaignCharacter(int32_t ch, int32_t mask)
{
    return (uint32_t)_isctype(ch, mask);
}

static const CrtCharacterBindings campaignCharacters = {
    &campaignLocaleWidth, &campaignCharacterTable,
    ClassifyCampaignCharacter
};

static const CampaignTokenContext campaignTokens = {
    &campaignTokenizer, &campaignDelimiters, &campaignCharacters
};

static char *ReadCampaignLine(void *userData, char *buffer,
    int32_t bufferCapacity, void *stream)
{
    (void)userData;
    return fgets(buffer, bufferCapacity, (FILE *)stream);
}

static int32_t CloseCampaignFile(void *userData, void *stream)
{
    (void)userData;
    return fclose((FILE *)stream) == 0;
}

static void ReportCampaignMessage(void *userData, const char *message,
    int32_t firstArgument, int32_t secondArgument)
{
    WindowsStartupHost *const host = userData;
    (void)firstArgument;
    (void)secondArgument;
    StatusLogFormat(message, NULL, 0, &host->logFormatState,
        &host->logFormatOperations);
}

static const char *const buildingModelFilenames[5] = {
    "Pharaoh_Model_VeryEasy.txt", "Pharaoh_Model_Easy.txt",
    "Pharaoh_Model_Normal.txt", "Pharaoh_Model_Hard.txt",
    "Pharaoh_Model_Impossible.txt"
};

static const char *const figureModelFilenames[5] = {
    "Figure_model_VeryEasy.txt", "Figure_model_Easy.txt",
    "Figure_model_Normal.txt", "Figure_model_Hard.txt",
    "Figure_model_Impossible.txt"
};

static const char *const taxModelFilenames[5] = {
    "Tax_Sentiment_Model_VeryEasy.txt", "Tax_Sentiment_Model_Easy.txt",
    "Tax_Sentiment_Model_Normal.txt", "Tax_Sentiment_Model_Hard.txt",
    "Tax_Sentiment_Model_Impossible.txt"
};

static int32_t LoadStartupReasonText(void *userData, const char *filename,
    uint8_t *destination, int32_t mode)
{
    return LoadStartupModelText(userData, filename, (char *)destination,
        EventReasonTextBufferBytes, mode);
}

static int32_t StartupReasonTextSize(void *userData, const char *filename)
{
    return (int32_t)StartupModelTextLength(userData, filename);
}

static int32_t ShowStartupReasonPrompt(void *userData, void *ownerWindow,
    const char *message, const char *title, uint32_t type)
{
    (void)userData;
    return MessageBoxA((HWND)ownerWindow, message, title, type);
}

static void ReportStartupReasonStatus(void *userData, const char *message)
{
    WindowsStartupHost *const host = userData;
    StatusLogFormat(message, NULL, 0, &host->logFormatState,
        &host->logFormatOperations);
}

static void ReportSpriteTagMismatch(void *userData, const char *library,
    uint32_t actualTags, uint32_t expectedTags)
{
    WindowsStartupHost *const host = userData;
    (void)library;
    (void)expectedTags;
    StatusLogFormat("ERR: Sprite tag count mismatch", NULL,
        (int32_t)actualTags, &host->logFormatState,
        &host->logFormatOperations);
}

static void ClearVideoSurfaces(void *userData)
{
    WindowsStartupHost *const host = userData;
    (void)GraphicsSurfacesClear(&host->graphics,
        &host->graphicsOperations);
}

static void ReportBinkError(void *userData, const char *prefix,
    const char *detail, int32_t code)
{
    WindowsStartupHost *const host = userData;
    StatusLogFormat(prefix, detail, code, &host->logFormatState,
        &host->logFormatOperations);
}

static void ReportGraphicsStatus(void *userData, const char *message,
    int32_t unusedArgument, int32_t detail)
{
    WindowsStartupHost *const host = userData;
    (void)unusedArgument;
    StatusLogFormat(message, NULL, detail, &host->logFormatState,
        &host->logFormatOperations);
}

static void DispatchGraphicsMessage(void *userData, uint32_t message,
    int32_t argument1, int32_t argument2)
{
    WindowsStartupHost *const host = userData;
    if (host->windowStartup.window.window != NULL) {
        (void)PostMessageA((HWND)host->windowStartup.window.window, message,
            (WPARAM)argument1, (LPARAM)argument2);
    }
}

static int32_t GetCurrentWindowId(void *userData)
{
    const WindowsStartupHost *const host = userData;
    return host->currentWindowId;
}

static int32_t RefreshVideoScreenBounds(void *userData,
    GraphicsWindowRect *bounds)
{
    WindowsStartupHost *const host = userData;
    RECT clientRectangle;
    POINT clientOrigin = { 0, 0 };
    const HWND window = (HWND)host->windowStartup.window.window;

    if (GetClientRect(window, &clientRectangle) == 0 ||
        ClientToScreen(window, &clientOrigin) == 0) {
        return 0;
    }

    bounds->left = clientOrigin.x;
    bounds->top = clientOrigin.y;
    bounds->right = clientOrigin.x +
        clientRectangle.right - clientRectangle.left;
    bounds->bottom = clientOrigin.y +
        clientRectangle.bottom - clientRectangle.top;
    return 1;
}

int32_t WindowsStartupHostRefreshVideoBounds(
    WindowsStartupHost *host)
{
    return RefreshVideoScreenBounds(host, &host->videoScreenBounds);
}

static void *AllocateStartupPixels(void *userData, size_t byteCount)
{
    (void)userData;
    return malloc(byteCount);
}

static void CreateStartupDirectory(void *userData, const char *path,
    void *securityAttributes)
{
    (void)userData;
    (void)CreateDirectoryA(path, (LPSECURITY_ATTRIBUTES)securityAttributes);
}

static void ClearLoadingSurface(void *userData)
{
    WindowsStartupHost *const host = userData;
    (void)GraphicsSurfacesClear(&host->graphics,
        &host->graphicsOperations);
}

static void DrawSpritePixels(void *userData, uint32_t imageId,
    int32_t x, int32_t y, uint16_t maskColor)
{
    WindowsStartupHost *const host = userData;
    if (host->gameFrameLocked == 0) host->gameFrameStagingStale = 1;
    if (imageId == StartupExpansionLogoRuntimeImage) {
        const uint32_t expansionFirstImage =
            host->loadedLibraries->items[16].firstImage;
        const uint32_t expansionImageOffset =
            StartupExpansionLogoRuntimeImage -
            StartupSystemImageCount -
            StartupReservedRuntimeImageCount;
        if (expansionFirstImage == 0 ||
            expansionImageOffset >=
                host->loadedLibraries->items[16].imageCount ||
            expansionFirstImage + expansionImageOffset >=
                WindowsStartupImageCapacity) {
            return;
        }
        imageId = expansionFirstImage + expansionImageOffset;
    }
    SpriteImageRecordContext *image;
    SpriteLibrary *library;
    DDSURFACEDESC description;
    uint8_t *source;
    uint8_t *destination;
    uint8_t *externalPixels = NULL;
    uint8_t *opacity = NULL;
    uint32_t rowBytes;
    int32_t sourceX = 0;
    int32_t sourceY = 0;
    int32_t destinationX = x;
    int32_t destinationY = y;
    int32_t copyWidth;
    int32_t copyHeight;
    int32_t row;

    if (imageId >= WindowsStartupImageCapacity) {
        return;
    }
    image = &host->spriteImages[imageId];
    /* Native type 10 (00410FB0) copies an opaque 16x16 tile. General.sg3
       outer/inner panels use it; the normal raw path below is equivalent. */
    if (image->width <= 0 || image->height <= 0 ||
        (image->drawType != ImageDrawPlain && image->drawType != 1 && image->drawType != ImageDrawSquare16 && image->drawType != ImageDrawCompressedColor &&
         (image->drawType != ImageDrawIsometric || image->hasIsometricTop != 0)) ||
        image->libraryIndex >= SpriteLibraryCount) {
        return;
    }

    rowBytes = (uint32_t)(uint16_t)image->width * 2u;
    if (image->isCompressed == 0 &&
        (uint64_t)rowBytes * (uint16_t)image->height > image->pixelBytes) {
        return;
    }
    library = &host->loadedLibraries->items[image->libraryIndex];
    if (image->isExternal != 0) {
        const uint32_t bitmapIndex = image->bitmapId;
        const char *bitmapName;
        const char *extension;
        char pixelPath[GameDataPathBytes];
        char libraryPixelPath[GameDataPathBytes];
        int32_t pixelPathLength;
        int32_t libraryPathLength;
        uint32_t externalOffset;

        if ((image->drawType != ImageDrawPlain && image->drawType != 1) ||
            image->isCompressed != 0 || image->pixelOffset == 0 ||
            bitmapIndex >= SpriteLibraryBitmapCount ||
            image->pixelBytes > INT32_MAX) {
            return;
        }
        bitmapName = library->bitmapNames[bitmapIndex];
        extension = strrchr(bitmapName, '.');
        if (bitmapName[0] == '\0' || extension == NULL) {
            return;
        }
        pixelPathLength = snprintf(pixelPath, sizeof(pixelPath),
            "data\\%.*s.555", (int)(extension - bitmapName), bitmapName);
        if (pixelPathLength <= 0 ||
            (size_t)pixelPathLength >= sizeof(pixelPath)) {
            return;
        }
        libraryPathLength = snprintf(libraryPixelPath,
            sizeof(libraryPixelPath), "data\\%s.555", library->name);
        if (libraryPathLength <= 0 ||
            (size_t)libraryPathLength >= sizeof(libraryPixelPath)) {
            return;
        }
        /* External SG3 offsets are one-based, matching native
           ImageLoadExternalData(header->data - 1). */
        externalOffset = image->pixelOffset - 1u;
        externalPixels = host->spriteMemoryOperations.allocate(host,
            image->pixelBytes);
        if (externalPixels == NULL) return;
        if (ReadExternalSpritePixels(host, pixelPath, externalOffset,
                externalPixels, image->pixelBytes) == 0 &&
            ReadExternalSpritePixels(host, libraryPixelPath,
                externalOffset, externalPixels, image->pixelBytes) == 0) {
            host->spriteMemoryOperations.release(host, externalPixels);
            return;
        }
        SpriteConvertRaw555To565(
            host->spritePixels.pixelMode, externalPixels,
            (int32_t)image->pixelBytes);
        source = externalPixels;
    } else {
        if (library->pixels == NULL ||
            image->pixelOffset > library->pixelBytes ||
            image->pixelBytes > library->pixelBytes - image->pixelOffset) {
            return;
        }
        source = library->pixels + image->pixelOffset;
    }

    if (image->isCompressed != 0) {
        const uint8_t *cursor = source;
        const uint8_t *const end = source + image->pixelBytes;
        const size_t decodedBytes = (size_t)rowBytes * (uint16_t)image->height;
        externalPixels = host->spriteMemoryOperations.allocate(host,
            (uint32_t)(decodedBytes + decodedBytes / 2u));
        if (externalPixels == NULL) return;
        memset(externalPixels, 0, decodedBytes + decodedBytes / 2u);
        opacity = externalPixels + decodedBytes;
        for (int32_t line = 0; line < image->height; ++line) {
            int32_t column = 0;
            while (column < image->width) {
                if (cursor >= end) goto malformedSprite;
                uint32_t count = *cursor++;
                const int transparent = count == 255;
                if (transparent) {
                    if (cursor >= end) goto malformedSprite;
                    count = *cursor++;
                } else if (count < 1 || count > 16) {
                    count = 15; /* Native RLE dispatch default. */
                }
                if (count == 0 || count > (uint32_t)(image->width - column))
                    goto malformedSprite;
                if (!transparent) {
                    if ((size_t)(end - cursor) < count * 2u) goto malformedSprite;
                    uint8_t *const output = externalPixels + (size_t)line * rowBytes +
                        (size_t)column * 2u;
                    if (image->drawType == ImageDrawCompressedColor) {
                        for (uint32_t pixel = 0; pixel < count; ++pixel)
                            memcpy(output + pixel * 2u, &maskColor, sizeof(maskColor));
                    } else memcpy(output, cursor, count * 2u);
                    memset(opacity + (size_t)line * (uint16_t)image->width +
                        (size_t)column, 1, count);
                    cursor += count * 2u;
                }
                column += (int32_t)count;
            }
        }
        source = externalPixels;
    }

    const int32_t clipLeft = host->spriteClipEnabled ? host->spriteClipLeft : 0;
    const int32_t clipTop = host->spriteClipEnabled ? host->spriteClipTop : 0;
    const int32_t clipRight = host->spriteClipEnabled ?
        host->spriteClipRight : host->graphics.renderWidth;
    const int32_t clipBottom = host->spriteClipEnabled ?
        host->spriteClipBottom : host->graphics.renderHeight;
    if (destinationX < clipLeft) {
        sourceX = clipLeft - destinationX;
        destinationX = clipLeft;
    }
    if (destinationY < clipTop) {
        sourceY = clipTop - destinationY;
        destinationY = clipTop;
    }
    copyWidth = image->width - sourceX;
    copyHeight = image->height - sourceY;
    if (copyWidth > clipRight - destinationX)
        copyWidth = clipRight - destinationX;
    if (copyHeight > clipBottom - destinationY)
        copyHeight = clipBottom - destinationY;
    if (copyWidth <= 0 || copyHeight <= 0) {
        host->spriteMemoryOperations.release(host, externalPixels);
        return;
    }

    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    if (((LPDIRECTDRAWSURFACE)host->graphics.backBufferSurface)->lpVtbl->Lock(
            host->graphics.backBufferSurface, NULL, &description,
            DDLOCK_WAIT, NULL) != DD_OK) {
        host->spriteMemoryOperations.release(host, externalPixels);
        return;
    }
    const uint32_t destinationBits = description.ddpfPixelFormat.dwRGBBitCount;
    const uint32_t destinationPixelBytes = destinationBits / 8;
    if (destinationBits != 16 &&
        (destinationBits != 32 ||
         description.ddpfPixelFormat.dwRBitMask != 0x00ff0000u ||
         description.ddpfPixelFormat.dwGBitMask != 0x0000ff00u ||
         description.ddpfPixelFormat.dwBBitMask != 0x000000ffu)) {
        (void)((LPDIRECTDRAWSURFACE)host->graphics.backBufferSurface)->lpVtbl->Unlock(
            host->graphics.backBufferSurface, description.lpSurface);
        host->spriteMemoryOperations.release(host, externalPixels);
        return;
    }
    destination = (uint8_t *)description.lpSurface +
        description.lPitch * destinationY +
        (size_t)destinationX * destinationPixelBytes;
    for (row = 0; row < copyHeight; ++row) {
        const uint8_t *const sourceRow = source +
            rowBytes * (uint32_t)(sourceY + row) + (uint32_t)sourceX * 2u;
        uint8_t *const destinationRow = destination + description.lPitch * row;
        if (destinationBits == 16 && image->isCompressed == 0 &&
            image->drawType != ImageDrawPlain) {
            memcpy(destinationRow, sourceRow, (size_t)copyWidth * 2u);
        } else {
            /* SG3 payloads remain 555 unless the library reader converted
               them to 565. A windowed desktop surface may instead be XRGB. */
            const int32_t sourceIs565 = host->spritePixels.pixelMode ==
                SpritePixelModeRgb565;
            for (int32_t column = 0; column < copyWidth; ++column) {
                if (opacity != NULL && opacity[
                    (size_t)(sourceY + row) * (uint16_t)image->width +
                    (size_t)(sourceX + column)] == 0) continue;
                uint16_t pixel;
                memcpy(&pixel, sourceRow + (size_t)column * 2u, sizeof(pixel));
                /* Native raw keyed blits compare F81F before any conversion.
                   RLE transparency is carried by skip runs, not RGB values. */
                if (opacity == NULL && image->drawType == ImageDrawPlain && pixel == 0xf81f) continue;
                if (destinationBits == 16) {
                    memcpy(destinationRow + (size_t)column * 2u, &pixel, sizeof(pixel));
                    continue;
                }
                const uint32_t red = (pixel >> (sourceIs565 ? 11 : 10)) & 31u;
                const uint32_t green = (pixel >> 5) & (sourceIs565 ? 63u : 31u);
                const uint32_t blue = pixel & 31u;
                const uint32_t red8 = (red << 3) | (red >> 2);
                const uint32_t green8 = sourceIs565 ?
                    (green << 2) | (green >> 4) : (green << 3) | (green >> 2);
                const uint32_t blue8 = (blue << 3) | (blue >> 2);
                const uint32_t outputPixel =
                    (red8 << 16) | (green8 << 8) | blue8;
                memcpy(destinationRow + (size_t)column * 4u,
                    &outputPixel, sizeof(outputPixel));
            }
        }
    }
    (void)((LPDIRECTDRAWSURFACE)host->graphics.backBufferSurface)->lpVtbl->Unlock(
        host->graphics.backBufferSurface, description.lpSurface);
    host->spriteMemoryOperations.release(host, externalPixels);
    return;
malformedSprite:
    host->spriteMemoryOperations.release(host, externalPixels);
}

static void DrawLoadingSprite(void *data, uint32_t image, int32_t x, int32_t y)
{ DrawSpritePixels(data, image, x, y, 0); }

static void DrawMenuImage(void *data, int32_t image, int32_t x, int32_t y)
{ DrawLoadingSprite(data, (uint32_t)image, x, y); }

static void DrawFontGlyph(void *data, uint32_t image, int32_t x,
    int32_t y, uint16_t color)
{
    WindowsStartupHost *const host=data;
    if(host->gameImageDraw!=NULL) {
        *host->textInput.drawing.color=color;
        (void)ImageDraw(host->gameImageDraw,(int32_t)image,x,y);
        return;
    }
    DrawSpritePixels(data,image,x,y,color);
}

/* Rich-text inline images (@G) take the same in-game image pipeline as the
   glyphs once a mission owns the frame; the loading blit would draw them on
   a surface the game frame then replaces. */
static void DrawRichTextImage(void *data, uint32_t image, int32_t x, int32_t y)
{
    WindowsStartupHost *const host=data;
    if(host->gameImageDraw!=NULL) {
        const uint16_t color=*host->textInput.drawing.color;
        *host->textInput.drawing.color=0;
        (void)ImageDraw(host->gameImageDraw,(int32_t)image,x,y);
        *host->textInput.drawing.color=color;
        return;
    }
    DrawLoadingSprite(data,image,x,y);
}

static uint32_t MenuGroupImage(const WindowsStartupHost *host,
    uint32_t nativeGroup)
{
    if (nativeGroup >= host->loadedLibraries->nextTag) return 0;
    return host->spriteTags[nativeGroup].imageIndex;
}

static const BitmapFont *NativeFontView(WindowsStartupHost *host,
    int32_t tag)
{
    if (tag < 634 || tag > 641) return NULL;
    BitmapFont *const font = &host->bitmapFonts[tag - 634];
    font->images = host->spriteImages;
    font->imageCount = host->loadedLibraries->nextImage;
    font->firstImage = MenuGroupImage(host, (uint32_t)tag);
    font->measureSpace = tag == 634 ? 4 : tag >= 640 ? 10 : 6;
    font->drawSpace = tag == 634 ? 4 : tag >= 640 ? 8 : 6;
    font->measureGap = tag == 634 || tag >= 640 ? 1 : 0;
    font->drawGap = tag == 634 ? 1 : 0;
    font->baseline = tag == 634 ? 9 : tag == 640 ? 23 : tag == 641 ? 24 : 11;
    font->userData = host;
    font->currentGlyph = &host->bitmapCurrentGlyph;
    font->drawGlyph = DrawFontGlyph;
    host->textDrawGlobals.fontIdSmall = MenuGroupImage(host, 634);
    host->textDrawGlobals.fontIdLargeA = MenuGroupImage(host, 640);
    host->textDrawGlobals.fontIdLargeB = MenuGroupImage(host, 641);
    return font;
}

/* 0x004CC770 takes the font as its first image: a value that is none of
   the font groups' images (the flag numbers' literal image 107 of 0x00438E50)
   draws with the plain font's spacing (6, baseline 11). */
static const BitmapFont *ImageFontView(WindowsStartupHost *host,
    int32_t image)
{
    static BitmapFont font;
    if (image <= 0 || (uint32_t)image >= host->loadedLibraries->nextImage) return NULL;
    font = (BitmapFont){ .images = host->spriteImages,
        .imageCount = host->loadedLibraries->nextImage, .firstImage = (uint32_t)image,
        .measureSpace = 6, .drawSpace = 6, .baseline = 11, .userData = host,
        .currentGlyph = &host->bitmapCurrentGlyph, .drawGlyph = DrawFontGlyph };
    return &font;
}

const BitmapFont *WindowsStartupHostNativeFont(
    WindowsStartupHost *host,int32_t tag)
{
    return NativeFontView(host,tag);
}

static const BitmapFont *ResolveNativeFont(void *data, uint32_t image)
{
    WindowsStartupHost *const host = data;
    for (int32_t tag = 634; tag <= 641; ++tag) {
        const BitmapFont *const font = NativeFontView(host, tag);
        if (font->firstImage == image) return font;
    }
    return NULL; /* Caller requires a loaded native font asset. */
}

static int32_t GeneralImage(const WindowsStartupHost *host,
    int32_t image)
{
    return (int32_t)host->loadedLibraries->items[
        GeneralLibraryIndex].firstImage +
        image - GeneralSystemImageCount;
}

static int32_t GeneralLocalImage(const WindowsStartupHost *host,
    int32_t image)
{
    return (int32_t)host->loadedLibraries->items[
        GeneralLibraryIndex].firstImage + image - 1;
}

static void DrawMenuLanguage(void *data, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t width, int32_t tag, int32_t color)
{
    WindowsStartupHost *const host = data;
    const BitmapFont *const font = NativeFontView(host, tag);
    if (font == NULL || font->firstImage == 0) return;
    const BitmapTextCenteredNativeContext drawing = {
        font, &host->textInput.drawing, BitmapNativeGlyphMap(),
        &host->bitmapCenterOffset
    };
    const BitmapTextCatalogCenteredNativeContext catalog = {
        &host->textSelection, &drawing, &host->textSelection.current,
        host->textInput.drawing.resetFlag
    };
    BitmapTextDrawCatalogCenteredNative(&catalog, group, entry,
        x, y, width, (int32_t)font->firstImage, (uint16_t)color);
}

static void MainMenuDrawBorder(void *data, int32_t style, int32_t x,
    int32_t y, int32_t width, int32_t height, int32_t selected)
{
    const MenuButtonFrameOperations operations = {
        data, DrawMenuImage
    };
    (void)style;
    MenuButtonFrameDraw(&operations,
        (int32_t)MenuGroupImage(data, ImageGroupButtonBorder),
        x, y, width, height, selected);
}

/* Menu-side copies of the native draw cells 0x00D3B5E0/DC/C0 that the
   label strips leave behind. */
static struct {
    int32_t drawX, drawY, currentImage;
} menuLabelDrawCells;

static void DrawLargeLabelStatic(WindowsStartupHost *host,
    int32_t x, int32_t y, int32_t widthBlocks, int32_t style)
{
    int32_t animations[7] = { 0 };
    LabelRenderer labels = { 0 };
    animations[6] = 100;
    labels.openingFrames = labelOpeningFrames;
    labels.panelButtonImages =
        (int32_t)MenuGroupImage(host, ImageGroupPanelButton);
    labels.drawX = &menuLabelDrawCells.drawX;
    labels.drawY = &menuLabelDrawCells.drawY;
    labels.currentImage = &menuLabelDrawCells.currentImage;
    labels.animations = animations;
    labels.drawImage = DrawMenuImage;
    labels.userData = host;
    LargeLabelDrawAnimated(&labels, 6, x, y,
        widthBlocks, style);
}

static void MainMenuSoundUpdate(void *data, int32_t mode)
{
    (void)data;
    (void)mode;
}

static int32_t MainMenuSoundIsPlaying(void *data, int32_t channel)
{
    WindowsStartupHost *const host = data;
    return DigitalSoundStreamIsPlaying(&host->sound.state,
        (uint32_t)channel, &host->sound.streamOperations);
}

static void MainMenuSoundPlay(void *data, const char *path,
    int32_t channel, int32_t loops)
{
    WindowsStartupHost *const host = data;
    (void)DigitalSoundStreamPlay(&host->sound.state, path,
        (uint32_t)channel, (uint32_t)loops, &host->sound.streamOperations);
}

static int32_t HighScoreReadRecords(void *userData, const char *path,
    void *destination, size_t byteCount)
{
    WindowsStartupHost *const host = userData;
    const FileReadOperations *const files = &host->fileOperations;
    ReadOnlyFile *const file = files->open(host->files.userData, path);
    size_t readCount;
    if (file == NULL) return 0;
    readCount = files->read(host->files.userData, destination, 1,
        byteCount, file);
    files->close(host->files.userData, file);
    return readCount == byteCount;
}

static void HighScoreDrawPanel(void *userData, int32_t x, int32_t y,
    int32_t widthBlocks, int32_t heightBlocks)
{
    const PanelFrameOperations frame = {
        userData, DrawMenuImage,
        (int32_t)MenuGroupImage(userData,
            ImageGroupOuterPanel), 0
    };
    PanelFrameDraw(&frame, x, y, widthBlocks, heightBlocks);
}

static void HighScoreDrawInnerPanel(void *userData, int32_t x, int32_t y,
    int32_t widthBlocks, int32_t heightBlocks)
{
    const PanelFrameOperations frame = {
        userData, DrawMenuImage, 0,
        (int32_t)MenuGroupImage(userData,
            ImageGroupInnerPanel)
    };
    InnerPanelFrameDraw(&frame, x, y,
        widthBlocks, heightBlocks);
}

static void HighScoreDrawCenteredLanguage(void *userData, int32_t group,
    int32_t entry, int32_t x, int32_t y, int32_t width, int32_t font,
    int32_t color)
{
    DrawMenuLanguage(userData, group, entry, x, y, width, font, color);
}

static int32_t HighScoreDrawLanguage(void *data, int32_t group,
    int32_t entry, int32_t x, int32_t y, int32_t tag, int32_t color)
{
    WindowsStartupHost *const host = data;
    const BitmapFont *const font = NativeFontView(host, tag);
    if (font == NULL || font->firstImage == 0) return x;
    TextSelect(&host->textSelection, group, entry);
    if (host->textSelection.current == NULL) return x;
    /* 0x004CCBB0 callers continue at the drawing cursor 0x00E20778, which
       also takes the terminator's space; the measured width does not. */
    const int32_t start = *host->textInput.drawing.cursorX;
    BitmapTextDrawSelectionNative(font, &host->textInput.drawing,
        &host->textSelection, group, entry, x, y,
        (int32_t)font->firstImage, (uint16_t)color);
    return (int32_t)((uint32_t)x +
        (uint32_t)(*host->textInput.drawing.cursorX - start));
}

static void HighScoreDrawText(void *data, const char *text,
    int32_t x, int32_t y, int32_t tag, int32_t color)
{
    WindowsStartupHost *const host = data;
    const BitmapFont *const font = tag >= 634 && tag <= 641 ?
        NativeFontView(host, tag) : ImageFontView(host, tag);
    if (text == NULL || font == NULL || font->firstImage == 0) return;
    BitmapTextDrawNative(font, &host->textInput.drawing,
        (const uint8_t *)text, x, y, (int32_t)font->firstImage,
        (uint16_t)color);
}

static void HighScoreDrawCenteredText(void *data, const char *text,
    int32_t x, int32_t y, int32_t width, int32_t tag, int32_t color)
{
    WindowsStartupHost *const host = data;
    const BitmapFont *const font = NativeFontView(host, tag);
    if (text == NULL || font == NULL || font->firstImage == 0) return;
    const BitmapTextCenteredNativeContext drawing = {
        font, &host->textInput.drawing, BitmapNativeGlyphMap(),
        &host->bitmapCenterOffset
    };
    BitmapTextDrawCenteredNative(&drawing, (const uint8_t *)text,
        x, y, width, (int32_t)font->firstImage, (uint16_t)color);
}

static void HighScoreDrawWrappedText(void *userData, const char *text,
    int32_t x, int32_t y, int32_t width, int32_t font, int32_t color)
{
    WindowsStartupHost *const host = userData;
    BitmapFont bitmapFont = { 0 };
    if (text == NULL || font < 634 || font > 641) return;
    bitmapFont.images = host->spriteImages;
    bitmapFont.imageCount = host->loadedLibraries->nextImage;
    bitmapFont.firstImage = MenuGroupImage(host, (uint32_t)font);
    bitmapFont.measureSpace = font == 634 ? 4 :
        (font == 640 || font == 641) ? 10 : 6;
    bitmapFont.drawSpace = font == 634 ? 4 :
        (font == 640 || font == 641) ? 8 : 6;
    bitmapFont.measureGap = font == 634 || font >= 640 ? 1 : 0;
    bitmapFont.drawGap = font == 634 ? 1 : 0;
    bitmapFont.baseline = font == 634 ? 9 : font == 640 ? 23 :
        font == 641 ? 24 : 11;
    bitmapFont.userData = host;
    bitmapFont.currentGlyph = &host->bitmapCurrentGlyph;
    bitmapFont.drawGlyph = DrawFontGlyph;
    if (bitmapFont.firstImage != 0) {
        BitmapTextDrawWrapped(&bitmapFont,
            (const uint8_t *)text, x, y, width, (uint16_t)color);
    }
}

static void DrawLanguageNumberLanguage(WindowsStartupHost *host,
    int32_t value, int32_t prefixGroup, int32_t prefixEntry,
    int32_t suffixGroup, int32_t suffixEntry, int32_t x, int32_t y,
    int32_t width, int32_t font, int32_t color)
{
    char prefix[256];
    char suffix[256] = "";
    char text[768];

    TextSelect(&host->textSelection, prefixGroup, prefixEntry);
    if (host->textSelection.current == NULL) return;
    (void)strncpy_s(prefix, sizeof(prefix), host->textSelection.current,
        _TRUNCATE);
    if (suffixGroup >= 0) {
        TextSelect(&host->textSelection, suffixGroup, suffixEntry);
        if (host->textSelection.current != NULL) {
            (void)strncpy_s(suffix, sizeof(suffix),
                host->textSelection.current, _TRUNCATE);
        }
    }
    (void)snprintf(text, sizeof(text), "%s %d %s", prefix, value, suffix);
    HighScoreDrawCenteredText(host, text, x, y, width, font, color);
}

static void DrawTwoLanguages(WindowsStartupHost *host,
    int32_t firstGroup, int32_t firstEntry, int32_t secondGroup,
    int32_t secondEntry, int32_t x, int32_t y, int32_t width,
    int32_t font, int32_t color)
{
    char first[256];
    char second[256];
    char text[768];

    TextSelect(&host->textSelection, firstGroup, firstEntry);
    if (host->textSelection.current == NULL) return;
    (void)strncpy_s(first, sizeof(first), host->textSelection.current,
        _TRUNCATE);
    TextSelect(&host->textSelection, secondGroup, secondEntry);
    if (host->textSelection.current == NULL) return;
    (void)strncpy_s(second, sizeof(second), host->textSelection.current,
        _TRUNCATE);
    (void)snprintf(text, sizeof(text), "%s %s", first, second);
    HighScoreDrawCenteredText(host, text, x, y, width, font, color);
}

/* A colour fill of the back buffer: the 16-bit native colour, widened when
   the surface is 32-bit. */
static void FillBackBufferRect(WindowsStartupHost *host,
    RECT *rectangle, int32_t color)
{
    LPDIRECTDRAWSURFACE surface =
        (LPDIRECTDRAWSURFACE)host->graphics.backBufferSurface;
    DDSURFACEDESC description;
    DDBLTFX effects;
    if (surface == NULL) return;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    memset(&effects, 0, sizeof(effects));
    effects.dwSize = sizeof(effects);
    effects.dwFillColor = (DWORD)color;
    if (surface->lpVtbl->GetSurfaceDesc(surface, &description) == DD_OK &&
        description.ddpfPixelFormat.dwRGBBitCount == 32) {
        const uint32_t pixel = (uint16_t)color;
        const int32_t sourceIs565 = host->spritePixels.pixelMode ==
            SpritePixelModeRgb565;
        const uint32_t red = (pixel >> (sourceIs565 ? 11 : 10)) & 31u;
        const uint32_t green = (pixel >> 5) & (sourceIs565 ? 63u : 31u);
        const uint32_t blue = pixel & 31u;
        const uint32_t red8 = (red << 3) | (red >> 2);
        const uint32_t green8 = sourceIs565 ?
            (green << 2) | (green >> 4) : (green << 3) | (green >> 2);
        const uint32_t blue8 = (blue << 3) | (blue >> 2);
        effects.dwFillColor = (red8 << 16) | (green8 << 8) | blue8;
    }
    (void)surface->lpVtbl->Blt(surface, rectangle, NULL, NULL,
        DDBLT_COLORFILL | DDBLT_WAIT, &effects);
}

static void DrawNameInputCaret(void *userData, const char *text,
    int32_t x, int32_t y, int32_t font, int32_t color)
{
    WindowsStartupHost *const host = userData;
    BitmapFont bitmapFont = { 0 };
    LPDIRECTDRAWSURFACE surface =
        (LPDIRECTDRAWSURFACE)host->graphics.backBufferSurface;
    RECT rectangle;

    /* 0x00537140 alternates 200 ms hidden and 400 ms visible. */
    if (surface == NULL || GetTickCount() % 600u < 200u ||
        font < 634 || font > 641) {
        return;
    }
    bitmapFont.images = host->spriteImages;
    bitmapFont.imageCount = host->loadedLibraries->nextImage;
    bitmapFont.firstImage = MenuGroupImage(host, (uint32_t)font);
    bitmapFont.measureSpace = font == 634 ? 4 :
        (font == 640 || font == 641) ? 10 : 6;
    bitmapFont.measureGap = font == 634 || font >= 640 ? 1 : 0;
    rectangle.left = x + BitmapTextWidth(&bitmapFont,
        (const uint8_t *)text);
    rectangle.top = y;
    rectangle.right = rectangle.left + 4;
    rectangle.bottom = y + 2;
    FillBackBufferRect(host, &rectangle, color);
}

static int32_t HighScoreDrawNumberEnd(void *userData, int32_t value,
    int32_t prefix, int32_t x, int32_t y, int32_t font, int32_t color)
{
    WindowsStartupHost *const host = userData;
    BitmapFont bitmapFont = { 0 };
    char text[48];
    int32_t offset = 0;
    if (prefix != 0) text[offset++] = (char)prefix;
    const int32_t digits = snprintf(text + offset, sizeof(text) -
        (size_t)offset, "%d", value);
    if (digits < 0 || (size_t)digits >= sizeof(text) - (size_t)offset) return x;
    offset += digits;
    /* 0x004CCE00 receives 0x0057C048, the native one-space suffix. */
    if ((size_t)offset + 1u >= sizeof(text)) return x;
    text[offset++] = ' ';
    text[offset] = '\0';
    HighScoreDrawText(userData, text, x, y, font, color);
    if (font < 634 || font > 641) return x;
    bitmapFont.images = host->spriteImages;
    bitmapFont.imageCount = host->loadedLibraries->nextImage;
    bitmapFont.firstImage = MenuGroupImage(host, (uint32_t)font);
    bitmapFont.measureSpace = font == 634 ? 4 :
        (font == 640 || font == 641) ? 10 : 6;
    bitmapFont.drawSpace = font == 634 ? 4 :
        (font == 640 || font == 641) ? 8 : 6;
    bitmapFont.measureGap = font == 634 || font >= 640 ? 1 : 0;
    if (bitmapFont.firstImage == 0) return x;
    /* 0x004CC770 advances unmapped '@', the explicit suffix space, and
       one further space at the terminator; DAT_00E20778 includes all. */
    return x + BitmapTextDrawAdvance(&bitmapFont,
        (const uint8_t *)text) + bitmapFont.drawSpace;
}

static void HighScoreDrawNumber(void *userData, int32_t value,
    int32_t prefix, const char *suffix, int32_t x, int32_t y, int32_t font,
    int32_t color)
{
    /* The only caller passes the one-space suffix the helper appends. */
    (void)suffix;
    (void)HighScoreDrawNumberEnd(userData, value, prefix, x, y,
        font, color);
}

static void HighScoreDrawSprite(void *userData, int32_t image,
    int32_t x, int32_t y)
{
    DrawMenuImage(userData, image, x, y);
}

/* 0x00448370 replaces [playerName] in 293:<entry>; the caller then draws it
   centered with the title font 0x00F56FB4 (0x004CC720). */
static void DrawPlayerTitle(WindowsStartupHost *host,
    const char *playerName, int32_t entry, int32_t x, int32_t y,
    int32_t width)
{
    char titleTemplate[200];
    char title[200] = "";

    TextSelect(&host->textSelection, 293, entry);
    if (host->textSelection.current != NULL) {
        const char *token;
        (void)strncpy_s(titleTemplate, sizeof(titleTemplate),
            host->textSelection.current, _TRUNCATE);
        token = strstr(titleTemplate, "[player_name]");
        if (token != NULL) {
            const int32_t prefixLength = (int32_t)(token - titleTemplate);
            (void)snprintf(title, sizeof(title), "%.*s%s%s", prefixLength,
                titleTemplate, playerName != NULL ? playerName : "",
                token + 13);
        } else {
            (void)strncpy_s(title, sizeof(title), titleTemplate, _TRUNCATE);
        }
    }
    HighScoreDrawCenteredText(host, title, x, y, width, 640, 0);
}

void WindowsStartupHostBindHighScores(
    WindowsStartupHost *host, HighScoresOperations *operations)
{
    memset(operations, 0, sizeof(*operations));
    operations->userData = host;
    operations->readRecords = HighScoreReadRecords;
    operations->drawPanel = HighScoreDrawPanel;
    operations->drawInnerPanel = HighScoreDrawInnerPanel;
    operations->drawCenteredLanguage = HighScoreDrawCenteredLanguage;
    operations->drawLanguage = HighScoreDrawLanguage;
    operations->drawText = HighScoreDrawText;
    operations->drawNumber = HighScoreDrawNumber;
    operations->drawSprite = HighScoreDrawSprite;
}

void WindowsStartupHostDrawPlayerSelection(
    WindowsStartupHost *host,
    const PlayerSelectionState *selection, int32_t focusedButton)
{
    const int32_t originX = (host->graphics.renderWidth - 640) / 2;
    const int32_t originY = (host->graphics.renderHeight - 480) / 2;
    PlayerSelectionDrawOperations operations = { 0 };

    WindowsStartupHostDrawBootBackground(host, WindowPlayerSelection);
    operations.userData = host;
    operations.drawLanguage = DrawMenuLanguage;
    operations.drawText = HighScoreDrawText;
    operations.drawSprite = HighScoreDrawSprite;
    operations.panelImageBase = (int32_t)MenuGroupImage(host,
        ImageGroupOuterPanel);
    operations.innerPanelImageBase = (int32_t)MenuGroupImage(host,
        ImageGroupInnerPanel);
    operations.buttonImageBase = (int32_t)MenuGroupImage(host,
        ImageGroupButtonBorder);
    operations.arrowImageBase = (int32_t)MenuGroupImage(host, 365);
    operations.scrollbarThumbImage =
        (int32_t)MenuGroupImage(host, ImageGroupPanelButton) +
            0x27;
    operations.acceptImage = (int32_t)MenuGroupImage(host, 461);
    PlayerSelectionDraw(selection, &operations,
        originX, originY, focusedButton);
}

void WindowsStartupHostDrawPlayerNameInput(
    WindowsStartupHost *host,
    const PlayerSelectionState *selection,
    int32_t listButtonFocused)
{
    const int32_t originX = (host->graphics.renderWidth - 640) / 2;
    const int32_t originY = (host->graphics.renderHeight - 480) / 2;
    PlayerSelectionDrawOperations operations = { 0 };

    /* 0x00520B60 uses the state-zero background image (group 14). */
    WindowsStartupHostDrawBootBackground(host, WindowFrontMenu);
    operations.userData = host;
    operations.drawLanguage = DrawMenuLanguage;
    operations.drawText = HighScoreDrawText;
    operations.drawCaret = DrawNameInputCaret;
    operations.drawSprite = HighScoreDrawSprite;
    operations.panelImageBase = (int32_t)MenuGroupImage(host,
        ImageGroupOuterPanel);
    operations.innerPanelImageBase = (int32_t)MenuGroupImage(host,
        ImageGroupInnerPanel);
    operations.buttonImageBase = (int32_t)MenuGroupImage(host,
        ImageGroupButtonBorder);
    operations.acceptImage = (int32_t)MenuGroupImage(host, 461);
    PlayerNameInputDraw(selection, &operations,
        originX, originY, listButtonFocused);
    host->graphics.redrawRequested = 0;
}

void WindowsStartupHostDrawPlayerNameChoices(
    WindowsStartupHost *host,
    const PlayerSelectionState *selection, int32_t focusedButton)
{
    const int32_t originX = (host->graphics.renderWidth - 640) / 2;
    const int32_t originY = (host->graphics.renderHeight - 480) / 2;
    PlayerSelectionDrawOperations operations = { 0 };

    WindowsStartupHostDrawBootBackground(host, WindowFrontMenu);
    operations.userData = host;
    operations.drawLanguage = DrawMenuLanguage;
    operations.drawText = HighScoreDrawText;
    operations.drawSprite = HighScoreDrawSprite;
    operations.panelImageBase = (int32_t)MenuGroupImage(host,
        ImageGroupOuterPanel);
    operations.buttonImageBase = (int32_t)MenuGroupImage(host,
        ImageGroupButtonBorder);
    PlayerNameChoicesDraw(selection, &operations,
        originX, originY, focusedButton);
    host->graphics.redrawRequested = 0;
}

void WindowsStartupHostDrawFamilyMessage(
    WindowsStartupHost *host, int32_t textEntry,
    int32_t buttonCount, int32_t focusedButton)
{
    const int32_t originX = (host->graphics.renderWidth - 640) / 2;
    const int32_t originY = (host->graphics.renderHeight - 480) / 2;
    const int32_t panelX = originX + 80;
    const int32_t panelY = originY + 80;
    const PanelFrameOperations frame = {
        host, DrawMenuImage,
        (int32_t)MenuGroupImage(host, ImageGroupOuterPanel), 0
    };
    const char *body;
    /* Native table 0x005c8168 stores button style 4, image group 365,
       then image offsets 0 and 4.  The group field is not SG3 group 4. */
    const int32_t imageBase = (int32_t)MenuGroupImage(host, 365);

    PanelFrameDraw(&frame, panelX, panelY, 30, 10);
    DrawMenuLanguage(host, 5, textEntry, panelX, panelY + 20,
        480, 640, 0);
    TextSelect(&host->textSelection, 5, textEntry + 1);
    body = host->textSelection.current;
    if (body != NULL) {
        if (MessageBoxMeasureText(host, body, 635) < 420) {
            HighScoreDrawCenteredText(host, body, panelX,
                panelY + 60, 480, 635, 0);
        } else {
            HighScoreDrawWrappedText(host, body, panelX + 30,
                panelY + 60, 420, 635, 0);
        }
    }
    DrawMenuImage(host, imageBase + (focusedButton == 1),
        panelX + 256, panelY + 100);
    if (buttonCount == 2) {
        DrawMenuImage(host, imageBase + 4 + (focusedButton == 2),
            panelX + 192, panelY + 100);
    }
    host->graphics.redrawRequested = 0;
}

/* 0x00534540 clears the screen (0x004CF1C0), frames a 30x10 panel at the
   UI origin + (80,64) and wraps text 146:0 in the body font over 416 pixels
   (0x004D6160); 0x005345A0 draws the 160x32 border at + (240,176), focused
   when 0x007056C8 is 1, with text 18:3 centered 11 pixels down. */
void WindowsStartupHostDrawDisplayConfirmation(
    WindowsStartupHost *host, RichTextState *wordMetrics,
    int32_t focusedButton)
{
    enum { BodyFont = 635, MessageGroup = 146, ButtonGroup = 18, ButtonEntry = 3 };
    const int32_t originX = host->graphics.uiOriginX;
    const int32_t originY = host->graphics.uiOriginY;
    const int32_t panelX = originX + 80;
    const int32_t panelY = originY + 64;
    const BitmapFont *const font = NativeFontView(host, BodyFont);

    (void)host->graphicsOperations.fillSurface(host,
        host->graphics.backBufferSurface, DDBLT_COLORFILL | DDBLT_WAIT, 0);
    HighScoreDrawPanel(host, panelX, panelY, 30, 10);
    if (font != NULL && font->firstImage != 0) {
        wordMetrics->images = host->spriteImages;
        wordMetrics->imageCount = host->loadedLibraries->nextImage;
        const BitmapWrappedNativeContext drawing = {
            font, &host->textInput.drawing, wordMetrics,
            (uint8_t *)(void *)(host->bitmapTextBuffers + 256 + 100),
            &wordMetrics->maximumLineWidth
        };
        const BitmapTextCatalogWrappedNativeContext catalog = {
            &host->textSelection, &drawing, &host->textSelection.current
        };
        BitmapTextDrawCatalogWrappedNative(&catalog,
            MessageGroup, 0, panelX + 32, panelY + 30, 416,
            (int32_t)font->firstImage, 0);
    }
    MainMenuDrawBorder(host, 0, originX + 240, originY + 176, 160, 32,
        focusedButton == 1);
    DrawMenuLanguage(host, ButtonGroup, ButtonEntry, originX + 240,
        originY + 187, 160, BodyFont, 0);
    host->graphics.redrawRequested = 0;
}

/* The backgrounds 0x004D71C0 draws for the windows 0x37..0x3A: the
   full-screen pictures 0x00417E80/0x00417EB0/0x00417EE0 (sprite tags 6, 5
   and 4 at the UI origin over a cleared screen) and the notice 0x00417F10
   (tag 9 at the screen corner, a 28x10 panel at the UI origin + (96,160),
   text 62:8 centred in the title font and 62:9 wrapped in the body font).
   The fonts arrive as tags 640 and 635: the native cells 0x00F56FB4 and
   0x00F56F8C hold their first images, which the host resolves per tag. */
enum { EndNoticeTitleFont = 640, EndNoticeBodyFont = 635, EndNoticeBackgroundTag = 9,
       EndPicture1Tag = 6, EndPicture2Tag = 5, EndPicture3Tag = 4 };
static RichTextState endNoticeMetrics;

static void EndPictureClear(void *data) /* 0x004CF1C0 */
{
    WindowsStartupHost *const host = data;
    (void)host->graphicsOperations.fillSurface(host,
        host->graphics.backBufferSurface, DDBLT_COLORFILL | DDBLT_WAIT, 0);
}

static void EndNoticeCentered(void *data, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t width, int32_t fontTag, uint16_t color)
{
    DrawMenuLanguage(data, group, entry, x, y, width, fontTag, color);
}

static void EndNoticeWrapped(void *data, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t width, int32_t fontTag, uint16_t color)
{
    WindowsStartupHost *const host = data;
    const BitmapFont *const font = NativeFontView(host, fontTag);
    if (font == NULL || font->firstImage == 0) return;
    endNoticeMetrics.images = host->spriteImages;
    endNoticeMetrics.imageCount = host->loadedLibraries->nextImage;
    const BitmapWrappedNativeContext drawing = {
        font, &host->textInput.drawing, &endNoticeMetrics,
        (uint8_t *)(void *)(host->bitmapTextBuffers + 256 + 100),
        &endNoticeMetrics.maximumLineWidth
    };
    const BitmapTextCatalogWrappedNativeContext catalog = {
        &host->textSelection, &drawing, &host->textSelection.current
    };
    BitmapTextDrawCatalogWrappedNative(&catalog, group, entry,
        x, y, width, (int32_t)font->firstImage, color);
}

static const int32_t *SpriteTagImage(const WindowsStartupHost *host,
    uint32_t tag)
{
    return (const int32_t *)(const void *)&host->spriteTags[tag].imageIndex;
}

void WindowsStartupHostDrawEndPicture(
    WindowsStartupHost *host, uint8_t windowId)
{
    if (windowId == WindowEndNotice) {
        int32_t panelX, panelY, viewX, viewY, viewWidth, viewHeight;
        const int32_t titleFont = EndNoticeTitleFont, bodyFont = EndNoticeBodyFont;
        const NoticeScreenState state = {
            &host->graphics.uiOriginX, &host->graphics.uiOriginY,
            &host->graphics.renderWidth, &host->graphics.renderHeight,
            &panelX, &panelY, &viewX, &viewY, &viewWidth, &viewHeight,
            SpriteTagImage(host, EndNoticeBackgroundTag), &titleFont, &bodyFont
        };
        const NoticeScreenOperations operations = {
            host, DrawMenuImage, HighScoreDrawPanel,
            EndNoticeCentered, EndNoticeWrapped
        };
        NoticeScreenDraw(&state, &operations);
    } else {
        const FullscreenImageState state = {
            &host->graphics.uiOriginX, &host->graphics.uiOriginY,
            SpriteTagImage(host, EndPicture1Tag), SpriteTagImage(host, EndPicture2Tag),
            SpriteTagImage(host, EndPicture3Tag)
        };
        const FullscreenImageOperations operations = {
            host, EndPictureClear, DrawMenuImage
        };
        if (windowId == WindowEndPicture1) FirstEndPictureDraw(&state, &operations);
        else if (windowId == WindowEndPicture2) SecondEndPictureDraw(&state, &operations);
        else ThirdEndPictureDraw(&state, &operations);
    }
    host->graphics.redrawRequested = 0;
}

void WindowsStartupHostDrawCustomMapList(
    WindowsStartupHost *host, const char *playerName,
    const CustomMapSelectionState *selection, int32_t campaignMode,
    int32_t returnsToFrontMenu, int32_t mapMode,
    int32_t focusedButton, int32_t hoveredRow)
{
    const int32_t originX = (host->graphics.renderWidth - 640) / 2;
    const int32_t originY = (host->graphics.renderHeight - 480) / 2;
    const uint32_t background = MenuGroupImage(host,
        returnsToFrontMenu != 0 ? 15u : campaignMode != 0 ? 33u : 32u);
    const int32_t rows = campaignMode != 0 ? 13 : 15;
    const int32_t verticalShift = campaignMode != 0 ? 32 : 0;
    const PanelFrameOperations inner = {
        host, DrawMenuImage, 0,
        (int32_t)MenuGroupImage(host, ImageGroupInnerPanel)
    };
    const ScenarioMetadata *const metadata =
        (const ScenarioMetadata *)(const void *)selection->preview.metadata;

    (void)host->graphicsOperations.fillSurface(host,
        host->graphics.backBufferSurface, DDBLT_COLORFILL | DDBLT_WAIT, 0);
    DrawMenuImage(host, (int32_t)background,
        returnsToFrontMenu != 0 ? 0 : originX - 192,
        returnsToFrontMenu != 0 ? 0 : originY - 144);
    /* 0041F220 / 0041E1B0: list well and scrollbar well precede text. */
    InnerPanelFrameDraw(&inner, originX + 15,
        originY + 0xcd + verticalShift, 16, rows + 1);
    InnerPanelFrameDraw(&inner, originX + 0x11e,
        originY + 0xf2 + verticalShift, 2, rows - 3);
    for (int32_t row = 0; row < rows; ++row) {
        const int32_t index = selection->firstVisibleFile + row;
        /* 0x0041F220 reads the row through 0x0041E010: campaign rows name
           the campaign's mission, not a file. */
        const char *const name = MapSelectionEntryName(selection,
            index);
        if (name != NULL) {
            int32_t font;
            /* 0x0041F220: 637 marks the hovered row, or the retained
               selection while no generic button (row or tab, focus
               0x007056C8) is hovered.  Normal rows use 636 and
               unavailable kind-2 entries use 638. */
            if (row == hoveredRow ||
                (hoveredRow < 0 && focusedButton != 7 &&
                    focusedButton != 8 &&
                    index == selection->selectedFile)) {
                font = 637;
            } else if (MapSelectionEntryKind(selection,
                    index) == 2) {
                font = 638;
            } else {
                font = 636;
            }
            HighScoreDrawText(host, name, originX + 24,
                originY + 220 + verticalShift + row * 16, font, 0);
        }
    }
    if (campaignMode != 0) {
        DrawPlayerTitle(host, playerName, 6, originX + 20,
            originY + 17, 600);
        MainMenuDrawBorder(host, 0, originX + 32, originY + 208,
            160, 25, 1);
        DrawMenuLanguage(host, 294, 38, originX + 36, originY + 215,
            152, 635, 0);
        MainMenuDrawBorder(host, 0, originX + 195, originY + 208,
            93, 25, focusedButton == 8);
        DrawMenuLanguage(host, 294, 39, originX + 199, originY + 215,
            85, 635, 0);
        if (selection->files->count == 0) {
            TextSelect(&host->textSelection, 294, 0x28);
            HighScoreDrawWrappedText(host, host->textSelection.current,
                originX + 0x18, originY + 0xfc, 0xeb, 636, 0);
        }
    }
    if (selection->preview.valid != 0) {
        const int16_t previewImage = metadata->briefImage;
        int32_t mapSizeEntry;
        if (previewImage >= 0) {
            const uint32_t previewGroup = previewImage < 19 ? 28u : 748u;
            const int32_t imageOffset = previewImage < 19 ?
                previewImage : previewImage - 19;
            DrawMenuImage(host,
                (int32_t)MenuGroupImage(host, previewGroup) + imageOffset,
                originX + 78, originY + (campaignMode != 0 ? 56 : 36));
        }
        HighScoreDrawCenteredText(host, selection->selectedName,
            originX + 335, originY + 65, 260, 636, 0);
        HighScoreDrawCenteredText(host,
            metadata->title, originX + 335,
            originY + 85, 260, 637, 0);
        {
            const int16_t startYear = metadata->startYear;
            if (startYear < 0) {
                const int32_t endX = HighScoreDrawNumberEnd(host,
                    -(int32_t)startYear, 0x20, originX + 410,
                    originY + 105, 636, 0);
                (void)HighScoreDrawLanguage(host, 20, 0, endX - 8,
                    originY + 105, 636, 0);
            } else {
                const int32_t endX = HighScoreDrawLanguage(host, 20, 1,
                    originX + 410, originY + 105, 636, 0);
                HighScoreDrawNumber(host, startYear, 0x20, " ", endX,
                    originY + 105, 636, 0);
            }
        }
        if (mapMode == MapSelectionInfoObjectives) {
            MapSelectionRatingInput ratingInput;
            int32_t eventCount;
            int32_t rating;
            int32_t ratingEntry;
            int32_t invasionEntry;
            DrawMenuLanguage(host, 44, metadata->difficultyLevel + 0x4d,
                originX + 335, originY + 125, 260, 636, 0);
            switch (metadata->mapWidth) {
            case 0x38: mapSizeEntry = 0x79; break;
            case 0x54: mapSizeEntry = 0x7a; break;
            case 0x70: mapSizeEntry = 0x7b; break;
            case 0x8c: mapSizeEntry = 0x7c; break;
            case 0xaa: mapSizeEntry = 0x7d; break;
            default: mapSizeEntry = 0x7e; break;
            }
            DrawMenuLanguage(host, 44, mapSizeEntry, originX + 335,
                originY + 145, 260, 636, 0);
            invasionEntry = selection->previewInvasionCount < 1 ? 0x70 :
                selection->previewInvasionCount < 3 ? 0x71 :
                selection->previewInvasionCount < 5 ? 0x72 :
                selection->previewInvasionCount < 11 ? 0x73 : 0x74;
            DrawMenuLanguage(host, 44, invasionEntry, originX + 335,
                originY + 165, 260, 636, 0);

            memset(&ratingInput, 0, sizeof(ratingInput));
            memcpy(ratingInput.ratingTerms, metadata->ratingGoals,
                sizeof(ratingInput.ratingTerms));
            ratingInput.populationRatingEnabled =
                metadata->populationGoalEnabled;
            ratingInput.population = metadata->populationGoal;
            ratingInput.invasionCount = selection->previewInvasionCount;
            memcpy(&eventCount, selection->preview.events,
                sizeof(eventCount));
            if (eventCount < 0) eventCount = 0;
            if (eventCount > 150) eventCount = 150;
            ratingInput.events =
                (const ScenarioEvent *)(const void *)
                    (selection->preview.events + sizeof(int32_t));
            ratingInput.eventCount = eventCount;
            ratingInput.godSettings =
                (const int16_t *)(const void *)metadata->godStatus;
            rating = MapSelectionRating(&ratingInput);
            ratingEntry = rating < 101 ? 0 : rating < 201 ? 1 :
                rating < 401 ? 2 : rating < 601 ? 3 : rating < 901 ? 4 :
                rating < 1301 ? 5 : rating < 1701 ? 6 :
                rating < 2101 ? 7 : rating <= 2500 ? 8 : 9;
            DrawMenuLanguage(host, 32, ratingEntry + 0x16,
                originX + 335, originY + 185, 260, 636, 0);
            {
                /* Culture, prosperity, kingdom, population, houses,
                   deadline and survival goals. */
                const int32_t enabledValues[] = {
                    metadata->ratingGoalEnabled[0],
                    metadata->ratingGoalEnabled[1],
                    metadata->ratingGoalEnabled[3],
                    metadata->populationGoalEnabled, metadata->houseGoal,
                    metadata->deadlineMode, metadata->survivalMode
                };
                const int32_t goalValues[] = {
                    metadata->ratingGoals[0], metadata->ratingGoals[1],
                    metadata->ratingGoals[3], metadata->populationGoal,
                    metadata->houseGoal, metadata->deadlineYears,
                    metadata->survivalYears
                };
                static const int32_t labelEntries[] = {
                    0x81, 0x82, 0x84, 0x85, 0, 0x87, 0x86
                };
                static const int32_t rowOffsets[] = {
                    0xf5, 0x105, 0x115, 0x125, 0x135, 0x145, 0x145
                };
                if (metadata->kingdomFixed == 0) {
                    DrawMenuLanguage(host, 44, 0x7f, originX + 335,
                        originY + 0xd9, 260, 637, 0);
                    for (size_t index = 0;
                         index < sizeof(enabledValues) /
                            sizeof(enabledValues[0]); ++index) {
                        const int32_t enabled = enabledValues[index];
                        const int32_t value = goalValues[index];
                        int32_t endX;
                        if (enabled == 0)
                            continue;
                        endX = HighScoreDrawNumberEnd(host, value, 0x40,
                            originX + 410, originY + rowOffsets[index],
                            636, 0);
                        if (index == 4) {
                            (void)HighScoreDrawLanguage(host, 29,
                                (enabled < 2 ? 0 : 20) +
                                    (metadata->houseLevel & 0xff),
                                endX, originY + rowOffsets[index],
                                636, 0);
                        } else {
                            (void)HighScoreDrawLanguage(host, 44,
                                labelEntries[index], endX,
                                originY + rowOffsets[index], 636, 0);
                        }
                    }
                    for (size_t index = 0; index < 3; ++index) {
                        const int16_t textEntry =
                            metadata->goalDefinitionIds[index];
                        if (textEntry != 0) {
                            DrawMenuLanguage(host, 198, textEntry,
                                originX + 350,
                                originY + 0x155 + (int32_t)index * 16,
                                260, 636, 0);
                        }
                    }
                } else {
                    TextSelect(&host->textSelection, 145, 0);
                    HighScoreDrawWrappedText(host,
                        host->textSelection.current, originX + 345,
                        originY + 0xe1, 260, 636, 0);
                }
            }
            if (returnsToFrontMenu == 0) {
                const int32_t endX = HighScoreDrawLanguage(host, 44,
                    0xd8, originX + 410, originY + 392, 636, 0);
                (void)HighScoreDrawLanguage(host, 153,
                    host->settings.difficulty + 1, endX,
                    originY + 392, 636, 0);
            }
        } else if (campaignMode != 0) {
            const int32_t mission = selection->warningTextId;
            if (mission >= 0 && mission < CampaignIndexCapacity) {
                const CampaignMissionRecord *const record =
                    &host->campaign.missionRecords[mission];
                if (record->score == 0) {
                    TextSelect(&host->textSelection, 305, 0);
                    HighScoreDrawWrappedText(host,
                        host->textSelection.current, originX + 345,
                        originY + 125, 260, 636, 0);
                } else {
                    TextSelect(&host->textSelection, 297, mission);
                    HighScoreDrawWrappedText(host,
                        host->textSelection.current, originX + 345,
                        originY + 125, 270, 636, 0);
                    if (metadata->ratingGoalEnabled[0] != 0) {
                        DrawLanguageNumberLanguage(host,
                            record->ratingCulture, 298, 0, -1, 0,
                            originX + 345, originY + 285, 270, 636, 0);
                    }
                    if (metadata->ratingGoalEnabled[1] != 0) {
                        DrawLanguageNumberLanguage(host,
                            record->ratingProsperity, 298, 1, -1, 0,
                            originX + 345, originY + 301, 270, 636, 0);
                    }
                    if (metadata->ratingGoalEnabled[3] != 0) {
                        DrawLanguageNumberLanguage(host,
                            record->ratingKingdom, 298, 3, -1, 0,
                            originX + 345, originY + 317, 270, 636, 0);
                    }
                    {
                        if (metadata->populationGoalEnabled != 0) {
                            DrawLanguageNumberLanguage(host,
                                record->population, 298, 4, -1, 0,
                                originX + 345, originY + 333, 270, 636, 0);
                        }
                    }
                    DrawLanguageNumberLanguage(host, record->treasury,
                        298, 5, -1, 0, originX + 345, originY + 349,
                        270, 636, 0);
                    DrawTwoLanguages(host, 298, 7, 153,
                        record->difficulty + 1, originX + 335,
                        originY + 365, 270, 636, 0);
                    DrawLanguageNumberLanguage(host,
                        record->months / 12, 298, 6, 298, 9,
                        originX + 345, originY + 381, 270, 636, 0);
                    DrawLanguageNumberLanguage(host, record->score,
                        298, 8, -1, 0, originX + 345, originY + 397,
                        270, 637, 0);
                }
            }
        }
    }
    {
        int32_t position;
        if (MapSelectionScrollThumbOffset(
                selection, &position) != 0) {
        DrawMenuImage(host,
            (int32_t)MenuGroupImage(host, ImageGroupPanelButton) + 0x27,
            originX + 0x121, originY + 0xf5 + verticalShift + position);
        }
    }
    /* 0x57CC30/0x57CCC0 are the native four ImageButton records for
       scroll-up, scroll-down, back and start. Their second table moves the
       upper arrow down by 32 pixels in campaign mode. */
    DrawMenuImage(host,
        (int32_t)MenuGroupImage(host, 365) + 8 +
            (focusedButton == 1),
        originX + 282, originY + (campaignMode != 0 ? 247 : 215));
    DrawMenuImage(host,
        (int32_t)MenuGroupImage(host, 365) + 12 +
            (focusedButton == 2),
        originX + 282, originY + 435);
    DrawMenuImage(host,
        (int32_t)MenuGroupImage(host, 365) + 4 +
            (focusedButton == 3),
        originX + 335, originY + 440);
    if (MapSelectionImageButtonCount(selection) == 4) {
        DrawMenuImage(host,
            (int32_t)MenuGroupImage(host, 461) + (focusedButton == 4),
            originX + 600, originY + 440);
    }
    /* The custom-map table also exposes the native difficulty decrement and
       increment image buttons; campaign selection mode 2 suppresses them. */
    if (MapSelectionDifficultyButtonsVisible(
            returnsToFrontMenu, campaignMode, mapMode) != 0) {
        DrawMenuImage(host,
            (int32_t)MenuGroupImage(host, 481) + (focusedButton == 5),
            originX + 368,
            originY + 392);
        DrawMenuImage(host,
            (int32_t)MenuGroupImage(host, 285) + (focusedButton == 6),
            originX + 385,
            originY + 392);
    }
    if (MapSelectionEntryKind(selection,
            selection->selectedFile) == 2) {
        (void)HighScoreDrawLanguage(host, 44, 0x15,
            originX + 352, originY + 446, 636, 0);
    } else if (returnsToFrontMenu == 0) {
        if (campaignMode != 0) {
            MainMenuDrawBorder(host, 0, originX + 350,
                originY + 410, 250, 23, focusedButton == 9);
            (void)HighScoreDrawLanguage(host, 44, 0xd9,
                originX + 380, originY + 446, 635, 0);
            (void)HighScoreDrawLanguage(host, 44, 0xd7,
                originX + 460, originY + 446, 635, 0);
            DrawMenuLanguage(host, 44, mapMode != MapSelectionInfoObjectives ?
                0xdd : 0xdc,
                originX + 354, originY + 414, 250, 636, 0);
        } else {
            (void)HighScoreDrawLanguage(host, 44, 0x88,
                originX + 505, originY + 446, 635, 0);
        }
    } else {
        (void)HighScoreDrawLanguage(host, 44, 0xd6,
            originX + 490, originY + 446, 635, 0);
    }
    host->graphics.redrawRequested = 0;
}

void WindowsStartupHostDrawCampaignMenu(
    WindowsStartupHost *host, const char *playerName,
    int32_t selectedPeriod,
    int32_t latestPeriod, int32_t campaignMode,
    int32_t focusedButton)
{
    static const int16_t periodButtons[9][4] = {
        { 20, 291, 164, 316 }, { 20, 321, 164, 346 },
        { 172, 261, 316, 286 }, { 172, 291, 316, 316 },
        { 172, 321, 316, 346 }, { 20, 391, 164, 416 },
        { 20, 421, 164, 446 }, { 172, 391, 316, 416 },
        { 172, 421, 316, 446 }
    };
    const int32_t originX = (host->graphics.renderWidth - 640) / 2;
    const int32_t originY = (host->graphics.renderHeight - 480) / 2;
    int32_t selectedEnabled = 0;

    /* Complete background behavior of native 0x0041C2D0. */
    (void)host->graphicsOperations.fillSurface(host,
        host->graphics.backBufferSurface, DDBLT_COLORFILL | DDBLT_WAIT, 0);
    DrawMenuImage(host, (int32_t)MenuGroupImage(host, 33),
        originX - 192, originY - 144);

    if (selectedPeriod >= 0 && selectedPeriod < 9) {
        int32_t previewGroup;
        int32_t previewOffset;
        if (selectedPeriod < 5) {
            previewGroup = 28;
            previewOffset = selectedPeriod;
        } else {
            static const int8_t offsets[4] = { 4, 2, 5, 7 };
            previewGroup = 748;
            previewOffset = offsets[selectedPeriod - 5];
        }
        DrawMenuImage(host,
            (int32_t)MenuGroupImage(host, (uint32_t)previewGroup) +
                previewOffset,
            originX + 78, originY + (campaignMode == 0 ? 60 : 56));
    }

    /* 0x0041BE10 passes 293:5/6 through 0x00448370 before drawing. */
    DrawPlayerTitle(host, playerName, campaignMode == 0 ? 5 : 6,
        originX + 20, originY + 17, 600);
    if (selectedPeriod >= 0 && selectedPeriod < 9) {
        const int32_t descriptionVariant = campaignMode != 0 ? 2 :
            selectedPeriod < latestPeriod ? 1 :
            selectedPeriod == latestPeriod ? 2 : 3;
        DrawMenuLanguage(host, 294, selectedPeriod * 4,
            originX + 339, originY + 60, 283, 641, 0);
        TextSelect(&host->textSelection, 294,
            selectedPeriod * 4 + descriptionVariant);
        HighScoreDrawWrappedText(host, host->textSelection.current,
            originX + 347, originY + 116, 269, 636, 0);
    }

    for (int32_t index = 0; index < 9; ++index) {
        const int32_t x = originX + periodButtons[index][0];
        const int32_t y = originY + periodButtons[index][1];
        const int32_t width = periodButtons[index][2] -
            periodButtons[index][0];
        const int32_t height = periodButtons[index][3] -
            periodButtons[index][1];
        const int32_t disabled = campaignMode == 0 && index != latestPeriod;
        const int32_t hovered = !disabled && focusedButton == index + 1;
        if (index == selectedPeriod && !disabled) selectedEnabled = 1;
        (void)height;
        DrawLargeLabelStatic(host, x, y, width / 16, hovered);
        DrawMenuLanguage(host, 27, index, x, y + 6, width,
            disabled ? 638 : 635, 0);
    }
    TextSelect(&host->textSelection, 294, 0x29);
    HighScoreDrawWrappedText(host, host->textSelection.current,
        originX + 30, originY + 266, 144, 635, 0);
    TextSelect(&host->textSelection, 294, 0x2a);
    HighScoreDrawWrappedText(host, host->textSelection.current,
        originX + 30, originY + 366, 144, 635, 0);

    if (campaignMode == CampaignMenuExploreHistory) {
        MainMenuDrawBorder(host, 0, originX + 32, originY + 208,
            160, 25, focusedButton == 10);
        /* 0x004CD240 centres the label over the full rect width, shifted
           by (4, 7): the width is the border's, not width - 8. */
        DrawMenuLanguage(host, 294, 0x26, originX + 36,
            originY + 215, 160, 635, 0);
        /* Campaigns is the selected native tab (0041BE10). */
        MainMenuDrawBorder(host, 0, originX + 195, originY + 208,
            93, 25, 1);
        DrawMenuLanguage(host, 294, 0x27, originX + 199,
            originY + 215, 93, 635, 0);
    }

    if (selectedEnabled) {
        DrawMenuImage(host, (int32_t)MenuGroupImage(host, 461) +
            (focusedButton == 12), originX + 600, originY + 440);
        if (campaignMode == 0) {
            (void)HighScoreDrawLanguage(host, 294, 0x24,
                originX + 420, originY + 445, 635, 0);
        } else {
            DrawMenuImage(host, (int32_t)MenuGroupImage(host, 365) + 4 +
                (focusedButton == 13), originX + 335, originY + 440);
            (void)HighScoreDrawLanguage(host, 294, 0x25,
                originX + 550, originY + 445, 635, 0);
            (void)HighScoreDrawLanguage(host, 44, 0xd9,
                originX + 380, originY + 445, 635, 0);
        }
    }
    host->graphics.redrawRequested = 0;
}

/* ---- Window 13, native 0x00532340 --------------------------------------
   The canonical owner draws; each leaf it calls is bound to the host here.
   Its fonts are the live tag cells 0x00F56F8C/B4/9C/94 (tags 635, 640, 637
   and 636), so a leaf maps the font image back to its tag. */
typedef struct SavedGameListDraw {
    WindowsStartupHost *host;
    PanelFrameOperations panel, inner;
    const FileList *files;
    int32_t firstVisible, scrollMode;
} SavedGameListDraw;

static int32_t FontTagOfImage(const WindowsStartupHost *host,
    int32_t image)
{
    for (int32_t tag = 634; tag <= 641; ++tag) {
        if (image != 0 && (int32_t)MenuGroupImage(host, (uint32_t)tag) == image)
            return tag;
    }
    return 0;
}

static void SavedListPanel(void *data, int32_t x, int32_t y, int32_t width,
    int32_t height)
{
    const SavedGameListDraw *const d = data;
    PanelFrameDraw(&d->panel, x, y, width, height);
}

static void SavedListInnerPanel(void *data, int32_t x, int32_t y,
    int32_t width, int32_t height, int32_t originX, int32_t originY)
{
    const SavedGameListDraw *const d = data;
    (void)originX; (void)originY;
    InnerPanelFrameDraw(&d->inner, x, y, width, height);
}

static void SavedListCentered(void *data, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t width, int32_t font, uint16_t color,
    int32_t originX, int32_t originY)
{
    const SavedGameListDraw *const d = data;
    (void)originX; (void)originY;
    DrawMenuLanguage(d->host, group, entry, x, y, width,
        FontTagOfImage(d->host, font), color);
}

static void SavedListLanguage(void *data, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t font, uint16_t color, int32_t originX,
    int32_t originY)
{
    const SavedGameListDraw *const d = data;
    (void)originX; (void)originY;
    (void)HighScoreDrawLanguage(d->host, group, entry, x, y,
        FontTagOfImage(d->host, font), color);
}

static void SavedListText(void *data, const char *text, int32_t x,
    int32_t y, int32_t font, uint16_t color)
{
    const SavedGameListDraw *const d = data;
    HighScoreDrawText(d->host, text, x, y,
        FontTagOfImage(d->host, font), color);
}

static void SavedListButtons(void *data, int32_t x, int32_t y,
    void *buttons, int32_t count)
{
    const SavedGameListDraw *const d = data;
    if (buttons == NULL) return;
    WindowsStartupHostDrawImageButtons(d->host, x, y,
        (ImageButtonRecord *)buttons, count);
}

static void SavedListCursorReset(void *data)
{
    const SavedGameListDraw *const d = data;
    TextCursorReset(&d->host->textInput);
}

/* The 0x0040FA40 pixel write of the primitives the caret uses. */
static void BackBufferPixel(void *data, int32_t x, int32_t y, int32_t color)
{
    RECT rectangle = { x, y, x + 1, y + 1 };
    FillBackBufferRect(data, &rectangle, color);
}

/* The caret blink cells 0x00F53FE4/0x00F53FE8 are process globals. Native
   0x00537140 compares the elapsed time signed (JL), so with a tick sample
   past 2^31 ms and the zero start cell it stays hidden, as here. */
static uint32_t caretLastTick;
static int32_t caretVisible;

static void SavedListCursorDraw(void *data, int32_t x, int32_t y,
    uint16_t color)
{
    const SavedGameListDraw *const d = data;
    WindowsStartupHost *const host = d->host;
    GraphicsPrimitives graphics;
    uint32_t now;
    if (host->gameInput == NULL) return;
    now = host->gameInput->mouse.currentTime;
    memset(&graphics, 0, sizeof(graphics));
    graphics.displayWidth = host->graphics.renderWidth;
    graphics.screenHeight = host->graphics.renderHeight;
    graphics.clipScreenWidth = host->graphics.renderWidth;
    graphics.clipScreenHeight = host->graphics.renderHeight;
    graphics.clipX1 = host->graphics.renderWidth;
    graphics.clipY1 = host->graphics.renderHeight;
    graphics.writePixel = BackBufferPixel;
    graphics.userData = host;
    const TextCursorContext cursor = {
        &graphics, &now, &caretLastTick, &caretVisible,
        host->textInput.insertMode,
        host->textInput.drawing.anchorX, host->textInput.drawing.anchorY,
        host->textInput.drawing.anchorAdvance
    };
    TextCursorDraw(&cursor, x, y, color);
}

/* 0x00532830: the scroll thumb of the 12-row list (15 in the alternate
   mode 0x006059EC). */
static void SavedListFinish(void *data)
{
    const SavedGameListDraw *const d = data;
    WindowsStartupHost *const host = d->host;
    int32_t thumbX;
    int32_t thumbY;
    if (FileDialogScrollThumb(d->scrollMode, d->files->count,
            d->firstVisible, &thumbX, &thumbY) != 0) {
        DrawMenuImage(host,
            (int32_t)MenuGroupImage(host,
                ImageGroupPanelButton) + 39,
            (host->graphics.renderWidth - 640) / 2 + thumbX,
            (host->graphics.renderHeight - 480) / 2 + thumbY);
    }
}

static void DrawFileDialogList(
    WindowsStartupHost *host, const FileList *files,
    int32_t firstVisible, int32_t hoveredRow, int32_t dialogMode,
    uint8_t *noticeCountdown, const char *nameField,
    ImageButtonRecord *buttons, int32_t scrollMode, int32_t mapNames)
{
    const int32_t originX = (host->graphics.renderWidth - 640) / 2;
    const int32_t originY = (host->graphics.renderHeight - 480) / 2;
    const int32_t screenHeight = host->graphics.renderHeight;
    const int32_t editorTool = 0;
    const uint8_t fileMode = (uint8_t)dialogMode;
    uint8_t uiRedraw = 0;
    uint8_t notice = 0;
    SavedGameListDraw draw = {
        host,
        { host, DrawMenuImage,
          (int32_t)MenuGroupImage(host, ImageGroupOuterPanel), 0 },
        { host, DrawMenuImage, 0,
          (int32_t)MenuGroupImage(host, ImageGroupInnerPanel) },
        files, firstVisible, scrollMode
    };
    const int32_t *const offsets = files->offsets;
    const char *const strings = files->strings;
    const FileMenuDrawContext context = {
        .originX = &originX, .originY = &originY,
        .screenHeight = &screenHeight, .editorTool = &editorTool,
        .redraw = &uiRedraw,
        .noticeTicks = noticeCountdown != NULL ? noticeCountdown : &notice,
        .fileMode = &fileMode, .fileCount = &files->count,
        .scroll = &firstVisible, .fileOffsets = &offsets,
        .fileNames = &strings, .highlight = &hoveredRow,
        .normalFont = (const int32_t *)(const void *)
            &host->spriteTags[635].imageIndex,
        .titleFont = (const int32_t *)(const void *)
            &host->spriteTags[640].imageIndex,
        .selectedFont = (const int32_t *)(const void *)
            &host->spriteTags[637].imageIndex,
        .listFont = (const int32_t *)(const void *)
            &host->spriteTags[636].imageIndex,
        .userData = &draw,
        .panel = SavedListPanel, .innerPanel = SavedListInnerPanel,
        .centered = SavedListCentered, .language = SavedListLanguage,
        .text = SavedListText, .buttons = SavedListButtons,
        .cursorReset = SavedListCursorReset,
        .cursorDraw = SavedListCursorDraw, .finish = SavedListFinish,
        .buttonsA = buttons, .buttonsB = buttons,
        .inputA = nameField != NULL ? nameField : "",
        .inputB = nameField != NULL ? nameField : ""
    };
    /* Native 0x00532340 clears nothing and draws no group 31 background: it
       raises the ui redraw 0x00E38DC9 and starts straight at the outer panel,
       so whatever the previous frame left behind stays visible. The map
       dialog 0x005325F0 does the same with its own buttons and field. */
    if (mapNames != 0) UiFileListWithoutExtensionDrawLive(&context);
    else UiFileListDrawLive(&context);
    host->graphics.redrawRequested = 0;
}

void WindowsStartupHostDrawSavedGameList(
    WindowsStartupHost *host, const FileList *files,
    int32_t firstVisible, int32_t hoveredRow, int32_t dialogMode,
    uint8_t *noticeCountdown, const char *nameField,
    ImageButtonRecord *buttons, int32_t scrollMode)
{
    DrawFileDialogList(host, files, firstVisible, hoveredRow, dialogMode,
        noticeCountdown, nameField, buttons, scrollMode, 0);
}

void WindowsStartupHostDrawMapFileList(
    WindowsStartupHost *host, const FileList *files,
    int32_t firstVisible, int32_t hoveredRow, int32_t dialogMode,
    uint8_t *noticeCountdown, const char *nameField,
    ImageButtonRecord *buttons, int32_t scrollMode)
{
    DrawFileDialogList(host, files, firstVisible, hoveredRow, dialogMode,
        noticeCountdown, nameField, buttons, scrollMode, 1);
}

static int32_t MessageBoxMeasureText(void *userData, const char *text,
    int32_t font)
{
    WindowsStartupHost *const host = userData;
    BitmapFont bitmapFont = { 0 };
    const int32_t isSmallFont = font == 634;
    const int32_t isLargeFont = font == 640 || font == 641;
    if (font < 634 || font > 641 || text == NULL) return 0;
    bitmapFont.images = host->spriteImages;
    bitmapFont.imageCount = host->loadedLibraries->nextImage;
    bitmapFont.firstImage = MenuGroupImage(host, (uint32_t)font);
    bitmapFont.measureSpace = isSmallFont ? 4 : isLargeFont ? 10 : 6;
    bitmapFont.drawSpace = isSmallFont ? 4 : isLargeFont ? 8 : 6;
    bitmapFont.measureGap = isSmallFont || isLargeFont ? 1 : 0;
    bitmapFont.drawGap = isSmallFont ? 1 : 0;
    bitmapFont.baseline = isSmallFont ? 9 : font == 640 ? 23 : font == 641 ? 24 : 11;
    bitmapFont.userData = host;
    bitmapFont.currentGlyph = &host->bitmapCurrentGlyph;
    bitmapFont.drawGlyph = DrawFontGlyph;
    return bitmapFont.firstImage == 0 ? 0 :
        BitmapTextWidth(&bitmapFont, (const uint8_t *)text);
}

static void MessageBoxDrawPanel(void *userData, int32_t x, int32_t y,
    int32_t widthBlocks, int32_t heightBlocks)
{
    const PanelFrameOperations frame = {
        userData, DrawMenuImage,
        GeneralLocalImage(userData,
            GeneralOuterPanelLocalImage), 0
    };
    PanelFrameDraw(&frame, x, y, widthBlocks, heightBlocks);
}

static void MessageBoxDrawInnerPanel(void *userData, int32_t x,
    int32_t y, int32_t widthBlocks, int32_t heightBlocks)
{
    const PanelFrameOperations frame = {
        userData, DrawMenuImage, 0,
        GeneralLocalImage(userData,
            GeneralInnerPanelLocalImage)
    };
    InnerPanelFrameDraw(&frame, x, y, widthBlocks, heightBlocks);
}

static void MessageBoxDrawCenteredText(void *userData, const char *text,
    int32_t x, int32_t y, int32_t width, int32_t font)
{
    WindowsStartupHost *const host = userData;
    BitmapFont bitmapFont = { 0 };
    const int32_t isSmallFont = font == 634;
    const int32_t isLargeFont = font == 640 || font == 641;
    if (font < 634 || font > 641 || text == NULL) return;
    bitmapFont.images = host->spriteImages;
    bitmapFont.imageCount = host->loadedLibraries->nextImage;
    bitmapFont.firstImage = MenuGroupImage(host, (uint32_t)font);
    bitmapFont.measureSpace = isSmallFont ? 4 : isLargeFont ? 10 : 6;
    bitmapFont.drawSpace = isSmallFont ? 4 : isLargeFont ? 8 : 6;
    bitmapFont.measureGap = isSmallFont || isLargeFont ? 1 : 0;
    bitmapFont.drawGap = isSmallFont ? 1 : 0;
    bitmapFont.baseline = isSmallFont ? 9 : font == 640 ? 23 : font == 641 ? 24 : 11;
    bitmapFont.userData = host;
    bitmapFont.currentGlyph = &host->bitmapCurrentGlyph;
    bitmapFont.drawGlyph = DrawFontGlyph;
    if (bitmapFont.firstImage != 0) {
        BitmapTextDrawCentered(&bitmapFont,
            (const uint8_t *)text, x, y, width, 0);
    }
}

static void MessageBoxDrawButtonLabel(void *userData, int32_t group,
    int32_t entry, int32_t x, int32_t y, int32_t width, int32_t font)
{
    DrawMenuLanguage(userData, group, entry, x, y, width, font, 0);
}

static void MessageBoxDrawButton(void *userData, int32_t x, int32_t y,
    int32_t width, int32_t height, uint32_t color)
{
    MenuButtonFrameOperations frame = { userData, DrawMenuImage };
    MenuButtonFrameDraw(&frame,
        /* Native 0x00536C30 reads global 0x00F5698C: the first image of native
           image group 443.  The SG3 source number 715 is one-based before
           the 200 system images are skipped, so it is not a runtime id. */
        (int32_t)MenuGroupImage(userData, 443),
        x, y, width, height, color != 0);
}

/* The caret 0x00537140 of the active text field, as the saved list draws it. */
void WindowsStartupHostDrawTextCaret(WindowsStartupHost *host,
    int32_t x, int32_t y, uint16_t color)
{
    SavedGameListDraw draw = { host };
    SavedListCursorDraw(&draw, x, y, color);
}

int32_t WindowsStartupHostDrawMessageBox(
    WindowsStartupHost *host, MessageBoxState *state,
    const char *title, const char *body, uint32_t type)
{
    const MessageBoxOperations operations = {
        host,
        MessageBoxMeasureText,
        MessageBoxDrawPanel,
        MessageBoxDrawInnerPanel,
        MessageBoxDrawCenteredText,
        MessageBoxDrawButtonLabel,
        MessageBoxDrawButton
    };
    return MessageBoxDraw(state, &operations, title, body, type);
}

void WindowsStartupHostDrawBootForeground(
    WindowsStartupHost *host, int32_t focusedButton)
{
    const int32_t originX = (host->graphics.renderWidth - 640) / 2;
    const int32_t originY = (host->graphics.renderHeight - 480) / 2;
    if (host->currentWindowId == WindowLogoScreen) {
        /* LogoWindowDraw: language 13/7, centered width 320 at UI y+462. */
        DrawMenuLanguage(host, 13, 7,
            (host->graphics.renderWidth - 320) / 2,
            originY + 462, 320, 634, 0xffff);
    } else if (host->currentWindowId == WindowFrontMenu) {
        /* Native loading writes 100 to F53F28, the label slot consumed here. */
        int32_t animations[7] = { 0 };
        animations[6] = host->assetState.loadingProgressPercent;
        LabelRenderer labels = { 0 };
        MenuRenderer renderer = { 0 };
        MainMenuState menu = { 0 };
        labels.originX = originX;
        labels.originY = originY;
        labels.openingFrames = labelOpeningFrames;
        labels.panelButtonImages = (int32_t)MenuGroupImage(host, 284);
        labels.drawX = &menuLabelDrawCells.drawX;
        labels.drawY = &menuLabelDrawCells.drawY;
        labels.currentImage = &menuLabelDrawCells.currentImage;
        labels.animations = animations;
        labels.drawImage = DrawMenuImage;
        labels.userData = host;
        renderer.labels = &labels;
        renderer.context = host;
        renderer.drawCentered = DrawMenuLanguage;
        menu.focusedButton = focusedButton;
        menu.font = 635;
        FrontMenuDraw(&renderer, &menu,
            frontMenuRects, frontMenuLabels);
    }
}

void WindowsStartupHostDrawMainMenu(
    WindowsStartupHost *host, const MainMenuWindowState *state,
    const char *playerName, int32_t focusedButton)
{
    const int32_t originX = (host->graphics.renderWidth - 640) / 2;
    const int32_t originY = (host->graphics.renderHeight - 480) / 2;
    const uint32_t background = MenuGroupImage(host, 31);
    const PanelFrameOperations panel = {
        host, DrawMenuImage,
        (int32_t)MenuGroupImage(host, ImageGroupOuterPanel), 0
    };
    LabelRenderer labels = { 0 };
    MenuRenderer renderer = { 0 };
    MainMenuState menu = { 0 };
    const MainMenuSound sound = {
        host, MainMenuSoundUpdate, MainMenuSoundIsPlaying,
        MainMenuSoundPlay
    };

    (void)host->graphicsOperations.fillSurface(host,
        host->graphics.backBufferSurface, DDBLT_COLORFILL | DDBLT_WAIT, 0);
    DrawMenuImage(host, (int32_t)background, originX, originY);
    PanelFrameDraw(&panel, originX + 128, originY + 40, 24, 21);
    /* 0x004CB4D0: 293:5 through 0x00448370, then 0x004CC720. */
    DrawPlayerTitle(host, playerName, 5, originX + 140, originY + 60,
        368);

    labels.originX = originX;
    labels.originY = originY;
    labels.panelButtonImages = (int32_t)MenuGroupImage(host, 284);
    labels.drawImage = DrawMenuImage;
    labels.userData = host;
    renderer.labels = &labels;
    renderer.context = host;
    renderer.drawCentered = DrawMenuLanguage;
    renderer.drawBorder = MainMenuDrawBorder;
    menu.focusedButton = focusedButton;
    menu.font = 635;
    menu.digitalSoundOk = host->sound.ready;
    menu.musicEnabled = host->settings.soundMusicEnabled;
    menu.canStart = state->campaignPeriodOpen;
    menu.hasSaves = state->saveDirectoryHasFiles;
    menu.canContinue = state->selectedSaveAvailable;
    MainMenuDrawForeground(&renderer, &menu,
        &sound, gameMenuRects);
    host->graphics.redrawRequested = 0;
}

static void DrawLoadingStatusText(void *userData, const char *text)
{
    WindowsStartupHost *const host = userData;
    LPDIRECTDRAWSURFACE surface =
        (LPDIRECTDRAWSURFACE)host->graphics.backBufferSurface;
    HDC deviceContext = NULL;
    SIZE extent;
    RECT background;
    RECT border;
    HBRUSH blackBrush;
    HBRUSH whiteBrush;
    const int32_t textLength = lstrlenA(text);
    int32_t textX;
    int32_t textY;

    if (host->startupVideoStarted != 0 || textLength == 0 || surface->lpVtbl->GetDC(surface,
            &deviceContext) != DD_OK) {
        return;
    }
    if (GetTextExtentPoint32A(deviceContext, text, textLength, &extent) != 0) {
        textX = (host->graphics.renderWidth - extent.cx) / 2;
        textY = ((host->graphics.renderHeight - extent.cy) / 2) * 3 / 2;
        background.left = textX - 26;
        background.top = textY - 11;
        background.right = textX + extent.cx + 26;
        background.bottom = textY + extent.cy + 11;
        border.left = background.left + 1;
        border.top = background.top + 1;
        border.right = background.right - 1;
        border.bottom = background.bottom - 1;
        blackBrush = CreateSolidBrush(RGB(0, 0, 0));
        whiteBrush = CreateSolidBrush(RGB(255, 255, 255));
        if (blackBrush != NULL && whiteBrush != NULL) {
            (void)FillRect(deviceContext, &background, blackBrush);
            (void)FillRect(deviceContext, &border, whiteBrush);
            (void)SetBkMode(deviceContext, TRANSPARENT);
            (void)SetTextColor(deviceContext, RGB(0, 0, 0));
            (void)TextOutA(deviceContext, textX, textY, text, textLength);
        }
        if (blackBrush != NULL) {
            (void)DeleteObject(blackBrush);
        }
        if (whiteBrush != NULL) {
            (void)DeleteObject(whiteBrush);
        }
    }
    (void)surface->lpVtbl->ReleaseDC(surface, deviceContext);
}

static void PresentLoadingSurface(WindowsStartupHost *host)
{
    RECT destination;
    RECT source;
    if (WindowsStartupHostRefreshVideoBounds(host) == 0) {
        return;
    }
    destination.left = host->videoScreenBounds.left;
    destination.top = host->videoScreenBounds.top;
    destination.right = host->videoScreenBounds.right;
    destination.bottom = host->videoScreenBounds.bottom;
    source.left = 0;
    source.top = 0;
    source.right = host->graphics.renderWidth;
    source.bottom = host->graphics.renderHeight;
    (void)((LPDIRECTDRAWSURFACE)host->graphics.primarySurface)->lpVtbl->Blt(
        host->graphics.primarySurface, &destination,
        host->graphics.backBufferSurface, &source, DDBLT_WAIT, NULL);
}

void WindowsStartupHostPresentLoading(
    WindowsStartupHost *host)
{
    if (host->startupVideoStarted == 0) {
        WindowsStartupHostPresentFrame(host);
    }
}

void WindowsStartupHostPresentFrame(
    WindowsStartupHost *host)
{
    if (host->graphics.primarySurface != NULL &&
        host->graphics.backBufferSurface != NULL) {
        PresentLoadingSurface(host);
    }
}

int32_t WindowsStartupHostBeginGameFrame(
    WindowsStartupHost *host, uint8_t **pixels, int32_t *pitchBytes)
{
    DDSURFACEDESC description;
    LPDIRECTDRAWSURFACE surface;

    if (host == NULL || pixels == NULL || pitchBytes == NULL ||
        host->gameFrameLocked != 0 || host->graphics.backBufferSurface == NULL)
        return 0;
    surface = (LPDIRECTDRAWSURFACE)host->graphics.backBufferSurface;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    if (surface->lpVtbl->Lock(surface, NULL, &description,
            DDLOCK_WAIT, NULL) != DD_OK) return 0;
    const uint32_t bits=description.ddpfPixelFormat.dwRGBBitCount;
    host->gameFrameDestinationBits=bits;
    if(bits!=16 && (bits!=32 ||
        description.ddpfPixelFormat.dwRBitMask!=0x00ff0000u ||
        description.ddpfPixelFormat.dwGBitMask!=0x0000ff00u ||
        description.ddpfPixelFormat.dwBBitMask!=0x000000ffu)) {
        (void)surface->lpVtbl->Unlock(surface,NULL);return 0;
    }
    host->gameFrameDestinationPixels=description.lpSurface;
    host->gameFrameDestinationPitchBytes=description.lPitch;
    if(bits==32) {
        /* The native rasterizers consume 16-bit pixels. Use the same 555/565
         * to desktop XRGB conversion as the menu sprite adapter. */
        const size_t bytes=(size_t)host->graphics.renderWidth*
            (size_t)host->graphics.renderHeight*2u;
        if(host->gameFrameStagingCapacity<bytes) {
            uint8_t *const staging=calloc(1,bytes);
            if(staging==NULL) {(void)surface->lpVtbl->Unlock(surface,NULL);return 0;}
            free(host->gameFrameStagingPixels);
            host->gameFrameStagingPixels=staging;
            host->gameFrameStagingCapacity=bytes;
        }
        host->gameFramePixels=host->gameFrameStagingPixels;
        host->gameFramePitchBytes=host->graphics.renderWidth*2;
        if(host->gameFrameStagingStale) {
            /* Carry the surface image into the 16-bit frame; the inverse of
               the end-of-frame expansion, so it round-trips exactly. */
            const int32_t rgb565=host->spritePixels.pixelMode==SpritePixelModeRgb565;
            for(int32_t y=0;y<host->graphics.renderHeight;++y) {
                const uint8_t *const source=(const uint8_t *)description.lpSurface+
                    (size_t)y*(size_t)description.lPitch;
                uint8_t *const target=host->gameFramePixels+y*host->gameFramePitchBytes;
                for(int32_t x=0;x<host->graphics.renderWidth;++x) {
                    uint32_t input;memcpy(&input,source+(size_t)x*4u,4);
                    const uint32_t red=(input>>19)&31u,blue=(input>>3)&31u;
                    const uint16_t pixel=rgb565?
                        (uint16_t)((red<<11)|(((input>>10)&63u)<<5)|blue):
                        (uint16_t)((red<<10)|(((input>>11)&31u)<<5)|blue);
                    memcpy(target+(size_t)x*2u,&pixel,2);
                }
            }
        }
    } else {
        host->gameFramePixels=description.lpSurface;
        host->gameFramePitchBytes=description.lPitch;
    }
    host->gameFrameLocked = 1;
    host->gameFrameStagingStale = 0;
    *pixels = host->gameFramePixels;
    *pitchBytes = host->gameFramePitchBytes;
    return 1;
}

void WindowsStartupHostEndGameFrame(
    WindowsStartupHost *host)
{
    if (host == NULL || host->gameFrameLocked == 0) return;
    if(host->gameFrameDestinationBits==32) {
        const int32_t rgb565=host->spritePixels.pixelMode==SpritePixelModeRgb565;
        for(int32_t y=0;y<host->graphics.renderHeight;++y) {
            const uint8_t *const source=host->gameFramePixels+y*host->gameFramePitchBytes;
            uint8_t *const destination=host->gameFrameDestinationPixels+y*host->gameFrameDestinationPitchBytes;
            for(int32_t x=0;x<host->graphics.renderWidth;++x) {
                uint16_t pixel;memcpy(&pixel,source+(size_t)x*2u,2);
                const uint32_t red=(pixel>>(rgb565?11:10))&31u;
                const uint32_t green=(pixel>>5)&(rgb565?63u:31u);
                const uint32_t blue=pixel&31u;
                const uint32_t red8=(red<<3)|(red>>2);
                const uint32_t green8=rgb565?(green<<2)|(green>>4):(green<<3)|(green>>2);
                const uint32_t blue8=(blue<<3)|(blue>>2);
                const uint32_t output=(red8<<16)|(green8<<8)|blue8;
                memcpy(destination+(size_t)x*4u,&output,4);
            }
        }
    }
    (void)((LPDIRECTDRAWSURFACE)host->graphics.backBufferSurface)->lpVtbl->Unlock(
        host->graphics.backBufferSurface, NULL);
    host->gameFrameLocked = 0;
    host->gameFramePixels = NULL;
    host->gameFramePitchBytes = 0;
    host->gameImageDraw = NULL;
}

int32_t WindowsStartupHostCaptureFrame(
    WindowsStartupHost *host, const char *path)
{
    LPDIRECTDRAWSURFACE surface =
        (LPDIRECTDRAWSURFACE)host->graphics.backBufferSurface;
    DDSURFACEDESC description;
    BITMAPFILEHEADER fileHeader;
    BITMAPINFOHEADER infoHeader;
    DWORD masks[3];
    FILE *file;
    uint8_t padding[3] = { 0, 0, 0 };
    uint32_t rowBytes, storedRowBytes, imageBytes;
    uint32_t bytesPerPixel;
    HRESULT result;

    if (surface == NULL || path == NULL) return 0;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    result = surface->lpVtbl->Lock(surface, NULL, &description,
        DDLOCK_WAIT, NULL);
    if (result != DD_OK) return 0;

    bytesPerPixel = (uint32_t)description.lPitch / description.dwWidth;
    if (bytesPerPixel != 2u && bytesPerPixel != 4u) {
        (void)surface->lpVtbl->Unlock(surface, NULL);
        return 0;
    }
    rowBytes = description.dwWidth * bytesPerPixel;
    storedRowBytes = (rowBytes + 3u) & ~3u;
    imageBytes = storedRowBytes * description.dwHeight;
    memset(&fileHeader, 0, sizeof(fileHeader));
    memset(&infoHeader, 0, sizeof(infoHeader));
    fileHeader.bfType = 0x4d42;
    fileHeader.bfOffBits = sizeof(fileHeader) + sizeof(infoHeader) +
        sizeof(masks);
    fileHeader.bfSize = fileHeader.bfOffBits + imageBytes;
    infoHeader.biSize = sizeof(infoHeader);
    infoHeader.biWidth = (LONG)description.dwWidth;
    infoHeader.biHeight = (LONG)description.dwHeight;
    infoHeader.biPlanes = 1;
    infoHeader.biBitCount = (WORD)(bytesPerPixel * 8u);
    infoHeader.biCompression = BI_BITFIELDS;
    infoHeader.biSizeImage = imageBytes;
    if (bytesPerPixel == 4u) {
        masks[0] = 0x00ff0000u;
        masks[1] = 0x0000ff00u;
        masks[2] = 0x000000ffu;
    } else {
        masks[0] = host->graphics.surfaceContext.pixelFormat == 1 ?
            0xf800u : 0x7c00u;
        masks[1] = host->graphics.surfaceContext.pixelFormat == 1 ?
            0x07e0u : 0x03e0u;
        masks[2] = 0x001fu;
    }

    file = _fsopen(path, "wb", _SH_DENYNO);
    if (file == NULL) {
        (void)surface->lpVtbl->Unlock(surface, NULL);
        return 0;
    }
    (void)fwrite(&fileHeader, sizeof(fileHeader), 1, file);
    (void)fwrite(&infoHeader, sizeof(infoHeader), 1, file);
    (void)fwrite(masks, sizeof(masks), 1, file);
    for (uint32_t row = description.dwHeight; row > 0; --row) {
        const uint8_t *source = (const uint8_t *)description.lpSurface +
            (size_t)(row - 1) * (size_t)description.lPitch;
        (void)fwrite(source, rowBytes, 1, file);
        (void)fwrite(padding, storedRowBytes - rowBytes, 1, file);
    }
    (void)fclose(file);
    (void)surface->lpVtbl->Unlock(surface, NULL);
    return 1;
}

void WindowsStartupHostFinishLoading(
    WindowsStartupHost *host)
{
    /* 413ED0 enters540B50 after models/reasons and5394F0 sound setup.
     * Bind its real4CDD60 child here before startup video. Full540B50 remains
     * pending; remove this separate child call when that parent is bound.
     * Never refill/advance from render or use the separate CRT604950 seed. */
    host->gameRandomGenerator=(RandomGeneratorContext){
        .values=&host->windowStartup.randomGenerator,
        .pool=host->gameRandomPool,.poolIndex=&host->gameRandomPoolIndex};
    RandomGeneratorFillPool(&host->gameRandomGenerator);
    host->gameRandomReady=1;
    host->startupVideoStarted = 1;
    /* The EXE calls 00426F60 before Bink: UpdateWindow then black-fill both
       surfaces. Disable loading paints before that potentially reentrant call. */
    ClearVideoSurfaces(host);
}

const RandomGeneratorContext *WindowsStartupHostGameRandom(
    WindowsStartupHost *host)
{
    return host->gameRandomReady?&host->gameRandomGenerator:NULL;
}

static void ProcessLoadingUpdates(void *userData, int32_t forceUpdate)
{
    WindowsStartupHost *const host = userData;
    MSG message;
    (void)forceUpdate;
    if (host->startupVideoStarted != 0) {
        return;
    }
    while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE) != 0) {
        if (message.message == WM_QUIT) {
            PostQuitMessage((int)message.wParam);
            host->shutdownRequested = 1;
            break;
        }
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    PresentLoadingSurface(host);
}

void WindowsStartupHostDrawBootBackground(
    WindowsStartupHost *host, uint8_t windowId)
{
    /* Native group.firstImage base is 00F55BB4, stride 8. Window zero
       draws 00F55C24: group 14 (31 belongs to the in-game menu). */
    enum {
        LogoImageGroup = 7,
        FrontMenuImageGroup = 14
    };
    const uint32_t group = windowId == WindowLogoScreen ? LogoImageGroup :
        windowId == WindowPlayerSelection ? ImageGroupPlayerBackground :
        FrontMenuImageGroup;
    (void)host->graphicsOperations.fillSurface(host,
        host->graphics.backBufferSurface, DDBLT_COLORFILL | DDBLT_WAIT, 0);
    DrawLoadingSprite(host, host->spriteTags[group].imageIndex,
        (host->graphics.screenWidth - 640) / 2,
        (host->graphics.screenHeight - 480) / 2);
    host->graphics.redrawRequested = 0;
}

static void WriteStartupStatus(void *userData, const char *text)
{
    WindowsStartupHost *const host = userData;
    StatusLogFormat(text, NULL, 0, &host->logFormatState,
        &host->logFormatOperations);
}

ApplicationConfigurationResult WindowsStartupHostLoad(
    WindowsStartupHost *host)
{
    memset(host, 0, sizeof(*host));
    BitmapTextDrawStateBind(&host->textInput.drawing,
        &host->textDrawGlobals);
    TextInputBindDrawing(&host->textInput,
        &host->textInputGlobals);
    host->textInput.drawing.currentGlyph = &host->bitmapCurrentGlyph;
    host->textInput.drawing.encodedText = host->bitmapTextBuffers + 256;
    host->textInput.resolveFont = ResolveNativeFont;
    host->textInput.fontUserData = host;
    WindowsStartupFileOperationsBind(
        &host->fileOperations, &host->fileSizeOperations,
        &host->textOperations,
        &host->iniOperations, &host->mediaOperations);
    WindowsStatusLogAppendOperationsInitialize(
        &host->logAppendOperations);
    WindowsStatusLogFormatOperationsInitialize(
        &host->logFormatOperations, &host->logAppendOperations);
    host->logFormatState.appendState = &host->logAppendState;
    {
        static uint8_t recordBuffer[StatusLogRecordCapacity];
        static char integerText[StatusLogIntegerTextCapacity];
        static char timestampText[StatusLogTimestampTextLength];
        host->logFormatState.recordBuffer = recordBuffer;
        host->logFormatState.integerText = integerText;
        host->logFormatState.timestampText = timestampText;
    }
    host->fileStatus.state = &host->logFormatState;
    host->fileStatus.operations = &host->logFormatOperations;

    host->files.operations = &host->fileOperations;
    host->fileSize.operations = &host->fileSizeOperations;
    host->fileSize.userData = host;
    host->settingsContext.iniOperations = &host->iniOperations;
    host->settingsContext.files = &host->files;
    host->settingsContext.iniUserData = &host->fileStatus;
    host->settingsContext.settings = &host->settings;
    host->menuIndexes=(SettingsMenuIndexes){&host->menuIndexCells[0],
        &host->menuIndexCells[1],&host->menuIndexCells[2],
        &host->menuIndexCells[3],&host->menuIndexCells[4],
        &host->menuIndexCells[5]};
    host->settingsContext.menuIndexes = &host->menuIndexes;
    host->settingsContext.campaign.index = &host->campaignIndex;
    host->settingsContext.campaign.startingFavorByDifficulty =
        startingFavorByDifficulty;
    host->settingsContext.campaign.cityStateWords =
        host->cityStateWords;
    host->settingsContext.campaign.cityStateSlot = 0;
    host->settingsContext.campaign.campaignStatus =
        &host->campaignStatus;
    host->settingsContext.startupFinalizationFlag =
        &host->startupFinalizationFlag;

    host->textContext.operations = &host->textOperations;
    host->textCatalog.primaryHeader = host->textStorage.primaryHeader;
    host->textCatalog.primaryIndex = host->textStorage.primaryIndex;
    host->textCatalog.primaryText = &host->textStorage.primaryText;
    host->textCatalog.mediaIndex = host->textStorage.mediaIndex;
    host->textCatalog.mediaText = &host->textStorage.mediaText;
    host->textContext.catalog = &host->textCatalog;
    host->textSelection.catalog = &host->textCatalog;
    host->defaultNames.playerName = host->defaultName1;
    host->defaultNames.firstFileName = host->defaultName2;
    host->defaultNames.secondFileName = host->defaultName3;
    host->defaultNames.mapName = host->defaultName4;

    host->configuration.settings = &host->settingsContext;
    host->configuration.texts = &host->textContext;
    host->configuration.mediaDriveState = &host->mediaDrive;
    host->configuration.mediaProbeOperations = &host->mediaOperations;
    host->configuration.detectedDriveLetter =
        &host->detectedDriveLetter;
    host->configuration.textSelection = &host->textSelection;
    host->configuration.defaultNames = &host->defaultNames;
    host->configuration.primaryTextFilename = "Pharaoh_Text.eng";
    host->configuration.mediaTextFilename = "Pharaoh_MM.eng";
    {
        const ApplicationConfigurationResult result =
            ApplicationLoadConfiguration(&host->configuration);
        /* One owner for the native file-path scratch: the media root 0x004CE100,
           the directory reset and the CRT error cell the dialogs and the
           mission runtime share. The drive letter is known only now. */
        (void)GetCurrentDirectoryA((DWORD)sizeof host->startupDirectory,
            host->startupDirectory);
        memcpy(host->mediaRootPath, "C:\\", 4);
        /* The saved-game write opens through the CRT descriptor table; it
           reports through the same errno cells as the dialogs. */
        host->crtError = (CrtErrorState){
            &host->crtDosError, &host->crtErrnoValue };
        (void)WindowsCrtRuntimeBind(&host->crt, &host->crtError);
        host->mediaRoot = (FileMediaRootContext){
            &host->filePath, (char)host->detectedDriveLetter,
            &host->crtError };
        host->directoryReset = (FileDirectoryResetContext){
            host->startupDirectory, &host->crtError,
            host->startupDirectoryDetail, &host->logFormatState,
            &host->logFormatOperations };
        return result;
    }
}

int32_t WindowsStartupHostOpenWindow(
    WindowsStartupHost *host, void *instance,
    ApplicationWindowProcedure windowProcedure)
{
    ApplicationWindowStartupRequest request;

    memset(&host->graphicsOperations, 0, sizeof(host->graphicsOperations));
    WindowsGraphicsBindPlatformOperations(
        &host->graphicsOperations);
    host->graphicsOperations.userData = host;
    host->graphicsOperations.getCurrentWindowId =
        GetCurrentWindowId;
    host->graphicsOperations.reportStatus = ReportGraphicsStatus;
    host->graphicsOperations.dispatchMessage = DispatchGraphicsMessage;
    WindowsApplicationDirectoryOperationsInitialize(
        &host->directoryOperations);
    WindowsApplicationWindowOperationsInitialize(
        &host->windowOperations);
    WindowsApplicationWindowStartupOperationsInitialize(
        &host->windowStartupOperations, &host->directoryOperations,
        &host->graphicsOperations, &host->windowOperations);

    host->graphics.colorModeSelection = 0;
    host->graphics.keepWindowedMode = 1;
    request.instance = instance;
    request.settingsDisplayMode = host->settings.displayMode;
    request.windowTitleSelection = &host->textSelection;
    request.windowProcedure = windowProcedure;
    ApplicationWindowStartupBind(&host->windowStartupCells,
        &host->windowStartup);
    return ApplicationWindowInitialize(&host->windowStartupCells,
        &host->graphics, &request, &host->windowStartupOperations);
}

int32_t WindowsStartupHostLoadAssets(
    WindowsStartupHost *host)
{
    host->gameData.files = &host->files;
    host->gameData.settings = &host->settings;
    host->gameData.textSelection = &host->textSelection;
    host->gameData.state = &host->gameDataState;
    memcpy(host->gameDataState.fallbackPath, "C:\\", 4);
    host->assetState.mapInfoFileBuffer = host->mapInfo;

    /* The sprite manager 0x00F55BB0 holds the tag and image tables. */
    host->loadedLibraries = calloc(1, sizeof(*host->loadedLibraries));
    if (host->loadedLibraries == NULL) {
        return 0;
    }
    host->spriteImages = host->loadedLibraries->images;
    host->spriteTags = host->loadedLibraries->tags;

    host->spriteMemoryOperations.allocate = AllocateSpriteMemory;
    host->spriteMemoryOperations.release = ReleaseSpriteMemory;
    host->spritePixels.gameData = &host->gameData;
    host->spritePixels.memoryOperations = &host->spriteMemoryOperations;
    host->spritePixels.pixelMode = host->graphics.surfaceContext.pixelFormat == 1 ?
        SpritePixelModeRgb565 : 0;
    /* Native 0x00414420: the shared external-image buffer E92E1C holds one
       screen (E38DAC * E38DB0 * 2 bytes), at least 1200000 bytes. It lives
       for the process, as natively; 0x00414BD0 reallocates it on a mode
       change, which this host does not perform. */
    {
        uint32_t size = (uint32_t)host->graphics.screenHeight *
            (uint32_t)host->graphics.screenWidth * 2u;
        if ((int32_t)size < 0x124f81) size = 1200000u;
        host->spritePixels.sharedPixelBuffer = malloc(size);
        if (host->spritePixels.sharedPixelBuffer == NULL) return 0;
    }
    host->spriteReader.gameData = &host->gameData;
    host->spriteReader.pixels = &host->spritePixels;
    host->spriteReader.pixelCursor = &host->spritePixelCursor;
    host->spriteLibraries.libraries = host->loadedLibraries;
    host->spriteLibraries.reader = &host->spriteReader;
    host->spriteLibraries.images = host->spriteImages;
    host->spriteLibraries.tags = host->spriteTags;
    host->spriteLibraries.showTagSyncWarning = ReportSpriteTagMismatch;
    host->spriteLibraries.warningUserData = host;
    SpriteLibrariesReset(host->loadedLibraries,
        &host->spritePixels);

    host->startupAssetOperations.userData = host;
    host->startupAssetOperations.createDirectory =
        CreateStartupDirectory;
    host->startupAssetOperations.allocate = AllocateStartupPixels;
    host->startupAssetOperations.clearLoadingSurface =
        ClearLoadingSurface;
    host->startupAssetOperations.drawSprite = DrawLoadingSprite;
    host->startupAssetOperations.drawStatusText =
        DrawLoadingStatusText;
    host->startupAssetOperations.processLoadingUpdates =
        ProcessLoadingUpdates;
    host->startupAssetOperations.writeStartupStatus =
        WriteStartupStatus;
    host->startupAssetContext.gameData = &host->gameData;
    host->startupAssetContext.spriteLibraries = &host->spriteLibraries;
    host->startupAssetContext.textSelection = &host->textSelection;
    host->startupAssetContext.state = &host->assetState;
    host->startupAssetContext.operations = &host->startupAssetOperations;
    host->startupAssetContext.screenWidth =
        (uint32_t)host->graphics.renderWidth;
    host->startupAssetContext.screenHeight =
        (uint32_t)host->graphics.renderHeight;
    /* Native 00520B20/00520AF0 use the centered 640x480 UI origin. */
    host->startupAssetContext.loadingImageX =
        (host->graphics.renderWidth - 640) / 2;
    host->startupAssetContext.loadingImageY =
        (host->graphics.renderHeight - 480) / 2;
    /* Native image ID 509 is Load1: its one-based SG3 record number 509 is
       zero-based table entry 508, loaded at firstImage 1 + entry 508. */
    host->startupAssetContext.loadingStageImageBase =
        StartupLoadingFirstRuntimeImage;
    host->startupAssetContext.loadingBackgroundImage =
        StartupExpansionLogoRuntimeImage;
    return StartupAssetSetup(&host->startupAssetContext) == 0 &&
        host->shutdownRequested == 0;
}

int32_t WindowsStartupHostLoadPreIntroData(
    WindowsStartupHost *host)
{
    host->modelTextOperations.userData = host;
    host->modelTextOperations.log = ReportStartupReasonStatus;
    host->modelTextOperations.loadFile = LoadStartupReasonText;
    host->modelTextOperations.fileSize = StartupReasonTextSize;
    host->modelTextOperations.messageBox = ShowStartupReasonPrompt;
    host->modelText.spareScreen = &host->assetState.screenPixelBuffer;
    host->modelText.window = &host->windowStartup.window.window;
    /* The model numbers have at most eight digits, so the digit powers
       never reach the tail 0x005E05AC. */
    host->modelText.decimalTail = NULL;
    host->modelText.promptFormat =
        "%s\r\n\r\nWould you still like to continue?";
    host->modelText.operations = &host->modelTextOperations;
    host->buildingModelContext.text = &host->modelText;
    host->buildingModelContext.difficulty = &host->settings.difficulty;
    host->buildingModelContext.filenames = buildingModelFilenames;
    host->buildingModelContext.buildingModels = host->buildingModels;
    host->buildingModelContext.houseModels = host->houseModels;
    host->buildingModelContext.buildingsKey = "ALL BUILDINGS";
    host->buildingModelContext.housesKey = "ALL HOUSES";
    host->buildingModelContext.noScreenText = "ERR:no spare screen for model";
    host->buildingModelContext.noFileText = "ERR:No Pharaoh_model.txt file";
    host->buildingModelContext.rowCountFormat =
        "ERR: Building model has incorrect no of lines (%d), expected %d";
    host->buildingModelContext.promptCaption =
        "Building model files out of sync";
    host->buildingModelContext.loadedText = " OK: model loaded";
    if (BuildingModelLoad(&host->buildingModelContext) == 0) {
        return 0;
    }

    host->figureModelContext.text = &host->modelText;
    host->figureModelContext.difficulty = &host->settings.difficulty;
    host->figureModelContext.filenames = figureModelFilenames;
    host->figureModelContext.figureModels = &host->figureModels;
    host->figureModelContext.enemyModels = &host->enemyModels;
    host->figureModelContext.figuresKey = "ALL FIGURES";
    host->figureModelContext.enemiesKey = "ALL ENEMIES";
    host->figureModelContext.noScreenText = "ERR:no spare screen for model";
    host->figureModelContext.noFileText = "ERR:No Figure_model.txt file";
    host->figureModelContext.rowCountFormat =
        "ERR: Figure model has incorrect no of lines (%d), expected %d";
    host->figureModelContext.promptCaption = "Figure model files out of sync";
    host->figureModelContext.loadedText = " OK: figure model data loaded";
    if (FigureModelLoad(&host->figureModelContext) == 0) {
        return 0;
    }

    host->taxModelContext.text = &host->modelText;
    host->taxModelContext.difficulty = &host->settings.difficulty;
    host->taxModelContext.filenames = taxModelFilenames;
    host->taxModelContext.model = &host->taxModel;
    host->taxModelContext.noScreenText = "ERR:no spare screen for model";
    host->taxModelContext.noFileText = "ERR:No Figure_model.txt file";
    host->taxModelContext.rowCountFormat =
        "ERR: Tax sentiment model has incorrect no of lines (%d), expected %d";
    host->taxModelContext.promptCaption =
        "tax sentiment model files out of sync";
    host->taxModelContext.loadedText = " OK: tax sentiment data loaded";
    if (TaxSentimentModelLoad(&host->taxModelContext) == 0) {
        return 0;
    }

    host->campaignFileOperations.userData = host;
    host->campaignFileOperations.open = OpenCampaignFile;
    host->campaignFileOperations.readLine = ReadCampaignLine;
    host->campaignFileOperations.close = CloseCampaignFile;
    host->campaignFileOperations.reportMessage = ReportCampaignMessage;
    campaignCharacterTable = __pctype_func();
    host->campaignFileOperations.tokens = &campaignTokens;
    host->campaignFileOperations.emptyText = ""; /* 0x007027D4 */
    if (CampaignLoad(&host->campaign, "campaign.txt",
            &host->campaignFileOperations) == 0) {
        return 0;
    }
    host->campaignIndex = host->campaign.index;

    host->tradeModelContext.text = &host->modelText;
    host->tradeModelContext.recommendations = host->tradeRecommendations;
    host->tradeModelContext.noScreenText = "ERR:no spare screen for model";
    host->tradeModelContext.filename = "trade_recommends.txt";
    host->tradeModelContext.noFileText = "ERR:No trade_recommends.txt file";
    host->tradeModelContext.rowCountFormat =
        "ERR: trade_recommends has incorrect no of lines (%d), expected %d";
    host->tradeModelContext.promptCaption =
        "trade_recommends files out of sync";
    host->tradeModelContext.loadedText = " OK: trade_recommends data loaded";
    if (TradeRecommendationsLoad(&host->tradeModelContext) == 0) {
        return 0;
    }

    host->eventReasonOperations.userData = host;
    host->eventReasonOperations.log = ReportStartupReasonStatus;
    host->eventReasonOperations.loadFile = LoadStartupReasonText;
    host->eventReasonOperations.fileSize = StartupReasonTextSize;
    host->eventReasonOperations.messageBox = ShowStartupReasonPrompt;
    host->eventReasonContext.spareScreen =
        &host->assetState.screenPixelBuffer;
    host->eventReasonContext.window = &host->windowStartup.window.window;
    host->eventReasonContext.table = &host->eventReasonTable;
    /* The reason numbers have at most three digits, so the digit powers
       never reach the tail 0x005E05AC. */
    host->eventReasonContext.decimalTail = NULL;
    host->eventReasonContext.noScreenText =
        "ERR:no spare screen for reason table";
    host->eventReasonContext.filename = "auto reason phrases.txt";
    host->eventReasonContext.noFileText = "ERR:No auto reason phrases file";
    host->eventReasonContext.rowCountFormat =
        "ERR: reason file has too many lines, expected %d";
    host->eventReasonContext.promptFormat =
        "%s\r\n\r\nWould you still like to continue?";
    host->eventReasonContext.promptCaption = "reason phrase data invalid";
    host->eventReasonContext.loadedText = " OK: reason table loaded";
    host->eventReasonContext.operations = &host->eventReasonOperations;
    if (EventReasonPhrasesLoad(
            &host->eventReasonContext) == 0) {
        return 0;
    }

    ProcessLoadingUpdates(host, 1);
    return host->shutdownRequested == 0;
}

static int32_t PlayMovie(WindowsStartupHost *host,
    const char *filename, int32_t x, int32_t y, int32_t startupIntro)
{
    VideoPlayer *const player = host->windowStartup.videoPlayer;

    if (host->shutdownRequested != 0 || player == NULL ||
        WindowsStartupHostRefreshVideoBounds(host) == 0 ||
        WindowsBinkOpenLibrary(&host->bink) == 0) {
        return 0;
    }
    LPDIRECTDRAWSURFACE const movieSurface =
        GraphicsOffscreenSurfaceCreate(&host->graphics,
            &host->graphicsOperations,
            (uint32_t)host->graphics.renderWidth,
            (uint32_t)host->graphics.renderHeight, 1);
    if (movieSurface == NULL) {
        WindowsBinkCloseLibrary(&host->bink);
        return 0;
    }
    LPDIRECTDRAWSURFACE const presentationSurface =
        GraphicsOffscreenSurfaceCreate(&host->graphics,
            &host->graphicsOperations,
            (uint32_t)host->graphics.renderWidth,
            (uint32_t)host->graphics.renderHeight, 1);
    if (presentationSurface == NULL) {
        (void)movieSurface->lpVtbl->Release(movieSurface);
        WindowsBinkCloseLibrary(&host->bink);
        return 0;
    }
    if (host->graphicsOperations.fillSurface(
            host->graphicsOperations.userData, movieSurface,
            DDBLT_COLORFILL | DDBLT_WAIT, 0) != DD_OK) {
        (void)presentationSurface->lpVtbl->Release(presentationSurface);
        (void)movieSurface->lpVtbl->Release(movieSurface);
        WindowsBinkCloseLibrary(&host->bink);
        return 0;
    }
    memset(&host->videoLoop, 0, sizeof(host->videoLoop));
    memset(&host->videoOpen, 0, sizeof(host->videoOpen));
    WindowsBinkBindVideoOperations(&host->bink,
        &host->binkPlayer, &host->videoLoop, &host->videoOpen,
        &host->videoBlit);
    WindowsVideoIoBind(&host->videoLoop, &host->videoOpen);
    host->videoLoop.userData = host;
    host->videoLoop.clearSurfaces = ClearVideoSurfaces;
    host->videoLoop.reportBinkError = ReportBinkError;
    WindowsDisplayModeBindVideo(&host->videoLoop);
    host->videoOpen.userData = host;
    host->videoSoundDevice = host->sound.ready != 0 ? &host->sound.state : NULL;
    host->videoOpen.soundDevice = &host->videoSoundDevice;
    host->videoOpen.soundManager = &host->sound.state;
    host->videoOpen.soundOperations = &host->sound.streamOperations;

    if (startupIntro != 0) {
        host->currentWindowId = WindowLogoVideo;
        host->startupVideoStarted = 1;
    }
    host->videoRuntime.displayMode = &host->currentWindowId;
    host->videoRuntime.redrawRequested = &host->graphics.redrawRequested;
    host->videoRuntime.displayTransitionActive =
        &host->videoTransitionActive;
    host->videoRuntime.videoSystemActive = 1;
    host->videoRuntime.switchDisplayMode = 0;
    host->videoRuntime.previousDisplayMode =
        (uint32_t)host->graphics.displayModeSelection;
    host->videoRuntime.screenWidth = (uint32_t)host->graphics.screenWidth;
    host->videoRuntime.screenHeight = (uint32_t)host->graphics.screenHeight;
    host->videoRuntime.movieDriveLetter = host->detectedDriveLetter;
    host->bink.presentationSurface = presentationSurface;
    host->bink.presentationWidth = (uint32_t)host->graphics.renderWidth;
    host->bink.presentationHeight = (uint32_t)host->graphics.renderHeight;
    host->videoBlit.primarySurface = host->graphics.primarySurface;
    /* Native 00413470 decodes into primary, leaving the cleared scene back
       buffer untouched. Use a private decode surface for the windowed blit:
       a shared scene surface would replay the last frame after Bink returns. */
    host->videoBlit.movieSurface = movieSurface;
    host->videoBlit.movieSurfaceWidth =
        (uint32_t)host->graphics.renderWidth;
    host->videoBlit.movieSurfaceHeight =
        (uint32_t)host->graphics.renderHeight;
    host->videoBlit.screenBounds = &host->videoScreenBounds;
    host->videoBlit.screenBoundsUserData = host;
    host->videoBlit.refreshScreenBounds = RefreshVideoScreenBounds;
    host->videoBlit.statusState = &host->logFormatState;
    host->videoBlit.statusOperations = &host->logFormatOperations;

    {
        char frames[16];const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_VIDEO_FRAMES",frames,sizeof(frames));
        if(n>0&&n<sizeof(frames))host->bink.diagnosticFrameLimit=(uint32_t)strtoul(frames,NULL,10);
    }
    const int32_t played = VideoPlayerPlay(player,
        &host->videoRuntime, filename, x, y, &host->videoOpen);
    (void)presentationSurface->lpVtbl->Release(presentationSurface);
    host->bink.presentationSurface = NULL;
    (void)movieSurface->lpVtbl->Release(movieSurface);
    host->videoBlit.movieSurface = NULL;
    WindowsBinkCloseLibrary(&host->bink);
    return played;
}

int32_t WindowsStartupHostPlayMovie(
    WindowsStartupHost *host, const char *filename,
    int32_t x, int32_t y)
{
    return PlayMovie(host, filename, x, y, 0);
}

int32_t WindowsStartupHostPlayIntro(
    WindowsStartupHost *host)
{
    const char *const filename = host->graphics.screenHeight < 0xe9 ?
        "Binks\\low\\intro.bik" : "Binks\\high\\intro_big.bik";
    const int32_t x = (host->graphics.screenWidth - 0x1e0) / 2;
    const int32_t y = (host->graphics.screenHeight - 0x11e) / 2;
    return PlayMovie(host, filename, x, y, 1);
}

static WindowsStartupHost *BriefingHost(void *data)
{return ((WindowsBriefingRenderer *)data)->host;}

static int32_t BriefingMessageId(void *data)
{
    const WindowsBriefingRenderer *const r=data;
    return CampaignBriefingMessageId(&r->host->campaignIndex,
        &r->host->settings,*r->campaignMode);
}
static const BriefingMessage *HostBriefingMessage(void *data,int32_t id)
{
    WindowsBriefingRenderer *const r=data;
    const TextMediaMessageContext text=TextMediaMessage(&r->host->textCatalog,id);
    r->message=(BriefingMessage){text.title,text.subtitle,text.body};
    return &r->message;
}
static uint8_t BriefingHasChoices(void *data)
{
    const WindowsStartupHost *const host=BriefingHost(data);
    /* 0x0041B8F0 reads the choice link 0x00E38EAA, not the current link. */
    return CampaignHasChoices(&host->campaignIndex,
        (int8_t)host->settings.previousCampaignLink);
}
static void BriefingBackground(void *data,int32_t group,int32_t offset,int32_t x,int32_t y)
{DrawSpritePixels(BriefingHost(data),MenuGroupImage(BriefingHost(data),(uint32_t)group)+(uint32_t)offset,x,y,0);}
static void BriefingPanel(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{HighScoreDrawPanel(BriefingHost(data),x,y,w,h);}
static void BriefingInnerPanel(void *data,int32_t x,int32_t y,int32_t w,int32_t h)
{HighScoreDrawInnerPanel(BriefingHost(data),x,y,w,h);}
static void BriefingLabel(void *data,int32_t style,int32_t x,int32_t y,
    int32_t width,int32_t immediate,int32_t variant)
{
    WindowsBriefingRenderer *const r=data;
    int32_t animations[7]={0};
    animations[6]=immediate?100:r->state->labelProgress;
    LabelRenderer labels={.openingFrames=labelOpeningFrames,
        .panelButtonImages=(int32_t)MenuGroupImage(r->host,284),
        .drawX=&menuLabelDrawCells.drawX,.drawY=&menuLabelDrawCells.drawY,
        .currentImage=&menuLabelDrawCells.currentImage,
        .animations=animations,.drawImage=DrawMenuImage,.userData=r->host};
    LabelDrawAnimated(&labels,style,x,y,width,immediate,variant);
}
static BitmapFont BriefingFont(WindowsStartupHost *host,int32_t group)
{
    return (BitmapFont){.images=host->spriteImages,
        .firstImage=MenuGroupImage(host,(uint32_t)group),
        .imageCount=host->loadedLibraries->nextImage,
        .measureSpace=group==634?4:group>=640?10:6,
        .drawSpace=group==634?4:group>=640?8:6,
        .measureGap=group==634||group>=640?1:0,
        .drawGap=group==634?1:0,
        .baseline=group==634?9:group==640?23:group==641?24:11,
        .userData=host,.currentGlyph=&host->bitmapCurrentGlyph,
        .drawGlyph=DrawFontGlyph};
}
static int32_t BriefingLanguage(void *data,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t font,int32_t color)
{
    WindowsStartupHost *const host=BriefingHost(data);
    TextSelect(&host->textSelection,group,entry);
    const BitmapFont f=BriefingFont(host,font);
    BitmapTextDrawAt(&f,(const uint8_t *)host->textSelection.current,x,y,(uint16_t)color);
    /* Native004CCBB0 uses004CC770's drawing cursor, including the
       terminator's space; the measurement-only width is a different result. */
    return x+BitmapTextDrawAdvance(&f,
        (const uint8_t *)host->textSelection.current)+f.drawSpace;
}
static int32_t BriefingNumber(void *data,int32_t value,int32_t prefix,
    int32_t x,int32_t y,int32_t font,int32_t color)
{return HighScoreDrawNumberEnd(BriefingHost(data),value,prefix,x,y,font,color);}
static void BriefingText(void *data,const char *text,int32_t x,int32_t y,int32_t font,int32_t color)
{HighScoreDrawText(BriefingHost(data),text,x,y,font,color);}
static const char *BriefingTutorialHint(void *data)
{
    const WindowsBriefingRenderer *const r=data;
    return r->hint!=NULL && BriefingSelectTutorialHint(r->hint)?r->hint->selection->current:NULL;
}
static int32_t BriefingDrawRichText(void *data,const char *text,int32_t x,int32_t y,
    int32_t width,int32_t calculate,int32_t flags,int32_t scroll,int32_t lines,
    const BriefingState *layout)
{
    WindowsBriefingRenderer *const r=data;
    WindowsStartupHost *const host=r->host;
    RichTextState *const rich=&r->text;
    rich->borrowedLineBuffer=(uint8_t *)(void *)(host->bitmapTextBuffers+356);
    rich->images=host->spriteImages;
    rich->imageCount=host->loadedLibraries->nextImage;
    rich->normalFont=MenuGroupImage(host,(uint32_t)layout->normalFont);
    rich->linkFont=MenuGroupImage(host,(uint32_t)layout->linkFont);
    /* The native special-font comparison is F56F84 (group634), despite
       this legacy context field's largeFont name. Inline baseF55C04=group10. */
    rich->largeFont=MenuGroupImage(host,634);
    rich->inlineImageFirst=MenuGroupImage(host,10);
    rich->textWidthBlocks=layout->textWidthBlocks;
    rich->scrollPosition=scroll;rich->viewportLines=lines;
    rich->decimalTail=r->decimalTail;
    rich->color=0;
    rich->colorVariant=host->spritePixels.pixelMode==SpritePixelModeRgb565?2:1;
    const RichTextOperations draw={host,DrawRichTextImage,DrawFontGlyph};
    const uint8_t previousClip=host->spriteClipEnabled;
    const int32_t previous[4]={host->spriteClipLeft,host->spriteClipTop,
        host->spriteClipRight,host->spriteClipBottom};
    if(calculate==0) {
        host->spriteClipLeft=layout->clipXMin;host->spriteClipTop=layout->clipYMin;
        host->spriteClipRight=layout->clipXMax;host->spriteClipBottom=layout->clipYMax;
        host->spriteClipEnabled=1;
    }
    RichTextDraw(rich,&draw,(const uint8_t *)text,x,y,width,calculate,flags);
    host->spriteClipEnabled=previousClip;
    host->spriteClipLeft=previous[0];host->spriteClipTop=previous[1];
    host->spriteClipRight=previous[2];host->spriteClipBottom=previous[3];
    return rich->lineCount;
}
int32_t WindowsStartupHostDrawRichText(WindowsStartupHost *host,
    RichTextState *rich,const uint8_t *text,int32_t x,int32_t y,int32_t width,
    int32_t calculate,int32_t flags,int32_t normalFont,int32_t linkFont,
    int32_t scroll,int32_t viewportLines,const int32_t clip[4])
{
    /* Native 0x004C8070 over the shared metrics: the same leaves the briefing
       uses, with the caller's own fonts, scroll window and clip rectangle. */
    if(host==NULL||rich==NULL||text==NULL) return 0;
    rich->borrowedLineBuffer=(uint8_t *)(void *)(host->bitmapTextBuffers+356);
    rich->images=host->spriteImages;
    rich->imageCount=host->loadedLibraries->nextImage;
    rich->normalFont=(uint32_t)normalFont;
    rich->linkFont=(uint32_t)linkFont;
    rich->largeFont=MenuGroupImage(host,634); /* native F56F84 */
    rich->inlineImageFirst=MenuGroupImage(host,10); /* native F55C04 */
    rich->scrollPosition=scroll;rich->viewportLines=viewportLines;
    rich->color=0;
    rich->colorVariant=host->spritePixels.pixelMode==SpritePixelModeRgb565?2:1;
    const RichTextOperations draw={host,DrawRichTextImage,DrawFontGlyph};
    const uint8_t previousClip=host->spriteClipEnabled;
    const int32_t previous[4]={host->spriteClipLeft,host->spriteClipTop,
        host->spriteClipRight,host->spriteClipBottom};
    if(calculate==0&&clip!=NULL) {
        host->spriteClipLeft=clip[0];host->spriteClipTop=clip[1];
        host->spriteClipRight=clip[2];host->spriteClipBottom=clip[3];
        host->spriteClipEnabled=1;
    }
    RichTextDraw(rich,&draw,text,x,y,width,calculate,flags);
    host->spriteClipEnabled=previousClip;
    host->spriteClipLeft=previous[0];host->spriteClipTop=previous[1];
    host->spriteClipRight=previous[2];host->spriteClipBottom=previous[3];
    return rich->lineCount;
}
void WindowsStartupHostRichTextOperations(WindowsStartupHost *host,
    RichTextState *rich,RichTextOperations *operations)
{
    rich->borrowedLineBuffer=(uint8_t *)(void *)(host->bitmapTextBuffers+356);
    rich->images=host->spriteImages;
    rich->imageCount=host->loadedLibraries->nextImage;
    rich->largeFont=MenuGroupImage(host,634); /* native F56F84 */
    rich->inlineImageFirst=MenuGroupImage(host,10); /* native F55C04 */
    rich->colorVariant=host->spritePixels.pixelMode==SpritePixelModeRgb565?2:1;
    *operations=(RichTextOperations){host,DrawRichTextImage,DrawFontGlyph};
}

void WindowsStartupHostBindBriefingRenderer(
    WindowsBriefingRenderer *r,WindowsStartupHost *host,
    BriefingState *state,const uint32_t *campaignMode,
    const BriefingHintContext *hint,const uint8_t *decimalTail,
    BriefingOperations *ops)
{
    memset(r,0,sizeof(*r));r->host=host;r->state=state;
    r->campaignMode=campaignMode;r->hint=hint;r->decimalTail=decimalTail;
    ops->userData=r;ops->getMessageId=BriefingMessageId;
    ops->messageAt=HostBriefingMessage;ops->campaignHasChoices=BriefingHasChoices;
    ops->drawBackground=BriefingBackground;ops->drawPanel=BriefingPanel;
    ops->drawInnerPanel=BriefingInnerPanel;ops->drawLabelFrame=BriefingLabel;
    ops->drawLanguage=BriefingLanguage;ops->drawNumber=BriefingNumber;
    ops->drawText=BriefingText;ops->drawRichText=BriefingDrawRichText;
    ops->tutorialHint=BriefingTutorialHint;
}

static void DrawButtonSprite(void *data,int32_t image,int32_t x,int32_t y)
{DrawSpritePixels(data,(uint32_t)image,x,y,0);}

void WindowsStartupHostDrawImageButtons(
    WindowsStartupHost *host,int32_t x,int32_t y,
    ImageButtonRecord *buttons,int32_t count)
{
    int32_t drawX,drawY,image;
    uint8_t uiRedraw=1;
    ImageButtonDrawState state={
        (const int32_t *)(const void *)&host->spriteTags[0].imageIndex,
        &drawX,&drawY,&image,&uiRedraw,&host->graphics.redrawRequested,
        host->nativeForceRefresh,DrawButtonSprite,host};
    ImageButtonsDraw(x,y,buttons,count,&state);
}

void WindowsStartupHostDrawImage(WindowsStartupHost *host,
    int32_t image,int32_t x,int32_t y)
{
    DrawSpritePixels(host,(uint32_t)image,x,y,0);
}

/* 0x00F558F4: the path 0x00539B20 opens and hands to the stream. */
static char missionSpeechPath[300];

int32_t WindowsStartupHostPlayMissionSpeech(
    WindowsStartupHost *host,const char *file)
{
    /* The CD fallback "%c:\%s" over the drive 0x00E38E62 stays as the
       native second try; no startup step requires the CD. */
    const MissionSpeechLive speech={.enabled=&host->sound.ready,
        .speechEnabled=&host->settings.soundSpeechEnabled,
        .drive=&host->settings.cdDriveLetter,
        .volume=&host->settings.soundSpeechVolume,.path=missionSpeechPath,
        .prefix="audio\\voice\\mission\\", /* 0x005F90B8 */
        .mode="rb",                            /* 0x005763BC */
        .fallbackFormat="%c:\\%s",          /* 0x005763B4 */
        .open=&host->crt.streamOpen,.close=WindowsCrtRuntimeFclose,
        .sound=&host->sound.state,.ops=&host->sound.streamOperations};
    return MissionSpeechPlay(&speech,file);
}
