/* Controlled DirectDraw endpoint around the actual production renderer. */
#include "../game/platform/windows_startup_host.c"
struct FontCase { int32_t group; uint32_t first; const uint8_t *text; int32_t width; };
struct GlyphCase { uint32_t image, offset; };
#include "font_native_cases.h"
static uint8_t testPixels[16384];
static uint32_t testPixelBits;
static HRESULT WINAPI TestLock(LPDIRECTDRAWSURFACE surface, LPRECT rect,
    LPDDSURFACEDESC description, DWORD flags, HANDLE event)
{
    (void)surface; (void)rect; (void)flags; (void)event;
    description->lpSurface = testPixels;
    description->lPitch = 64 * (LONG)(testPixelBits / 8);
    description->ddpfPixelFormat.dwRGBBitCount = testPixelBits;
    description->ddpfPixelFormat.dwRBitMask = 0xff0000;
    description->ddpfPixelFormat.dwGBitMask = 0xff00;
    description->ddpfPixelFormat.dwBBitMask = 0xff;
    return DD_OK;
}
static HRESULT WINAPI TestUnlock(LPDIRECTDRAWSURFACE surface, LPVOID pixels)
{ (void)surface; (void)pixels; return DD_OK; }
static void *ReadFixture(const char *name, size_t bytes)
{
    FILE *file = NULL;
    if (fopen_s(&file, name, "rb") != 0 || file == NULL) return NULL;
    void *data = malloc(bytes);
    if (data != NULL && fread(data, 1, bytes, file) != bytes) { free(data); data = NULL; }
    fclose(file);
    return data;
}
int main(void)
{
    static WindowsStartupHost host;
    static SpriteLibraryResetState libraries;
    IDirectDrawSurfaceVtbl vtable = { 0 };
    IDirectDrawSurface surface = { &vtable };
    vtable.Lock = TestLock; vtable.Unlock = TestUnlock;
    /* The host image table is the manager's image array, as natively. */
    SpriteImageRecordContext *fontImages = ReadFixture("font_images.bin", FONT_IMAGE_COUNT * 64u);
    if (fontImages == NULL) return 1;
    memcpy(libraries.images, fontImages, FONT_IMAGE_COUNT * 64u); free(fontImages);
    host.spriteImages = libraries.images; host.spriteTags = libraries.tags;
    for (size_t i = 0; i < sizeof(fontCases)/sizeof(fontCases[0]); ++i) {
        const struct FontCase *c = &fontCases[i];
        BitmapFont font = { 0 };
        font.images = host.spriteImages; font.firstImage = c->first;
        font.imageCount = FONT_IMAGE_COUNT;
        font.measureSpace = c->group == 634 ? 4 : c->group >= 640 ? 10 : 6;
        font.measureGap = c->group == 634 || c->group >= 640 ? 1 : 0;
        if (BitmapTextWidth(&font, c->text) != c->width) return 2;
    }
    FILE *file = NULL;
    if (fopen_s(&file, "font_pixels.bin", "rb") != 0 || file == NULL) return 3;
    fseek(file, 0, SEEK_END); const long bytes = ftell(file); fclose(file);
    libraries.items[0].pixels = ReadFixture("font_pixels.bin", (size_t)bytes);
    libraries.items[0].pixelBytes = (uint32_t)bytes;
    host.loadedLibraries = &libraries;
    host.spriteMemoryOperations.allocate = allocateSpriteMemory;
    host.spriteMemoryOperations.release = releaseSpriteMemory;
    host.graphics.backBufferSurface = &surface;
    host.graphics.renderWidth = 64; host.graphics.renderHeight = 64;
    uint8_t *expected = ReadFixture("font_expected.bin", sizeof(glyphCases)/sizeof(glyphCases[0])*8192u);
    if (libraries.items[0].pixels == NULL || expected == NULL) return 4;
    for (testPixelBits = 16; testPixelBits <= 32; testPixelBits += 16) {
        for (size_t i = 0; i < sizeof(glyphCases)/sizeof(glyphCases[0]); ++i) {
            const uint16_t background = 0x4210;
            uint32_t background32 = 0;
            for (int32_t component = 0; component < 3; ++component) {
                const uint32_t value = (background >> (component * 5)) & 31u;
                background32 |= ((value << 3) | (value >> 2)) << (component * 8);
            }
            for (size_t p = 0; p < 4096; ++p) {
                if (testPixelBits == 16) memcpy(testPixels + p*2, &background, 2);
                else memcpy(testPixels + p*4, &background32, 4);
            }
            drawSpritePixels(&host, glyphCases[i].image, 0, 0, 0xffff);
            const uint8_t *native = expected + glyphCases[i].offset;
            for (size_t p = 0; p < 4096; ++p) {
                uint16_t nativePixel;
                memcpy(&nativePixel, native + p*2, 2);
                if (testPixelBits == 16) {
                    if (memcmp(testPixels + p*2, &nativePixel, 2) != 0) return 5;
                } else {
                    uint32_t converted = 0;
                    for (int32_t component = 0; component < 3; ++component) {
                        const uint32_t value = (nativePixel >> (component * 5)) & 31u;
                        converted |= ((value << 3) | (value >> 2)) << (component * 8);
                    }
                    if (memcmp(testPixels + p*4, &converted, 4) != 0) {
                        printf("32-bit glyph mismatch: image %u pixel %zu\n", glyphCases[i].image, p);
                        return 6;
                    }
                }
            }
        }
    }
    puts("PASS: 40 native/C widths, 24 native glyph cases in 16/32-bit targets, 8 font variants");
    free(expected); free(libraries.items[0].pixels);
    return 0;
}
