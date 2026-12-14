#include "assets/SpriteLibraries.h"
#include "assets/SpritePixelConversion.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct ReadOnlyFile {
    FILE *stream;
};

typedef struct SpriteDataFiles {
    char root[512];
} SpriteDataFiles;

static ReadOnlyFile *OpenData(void *userData, const char *filename)
{
    SpriteDataFiles *files = userData;
    static ReadOnlyFile file;
    char path[1024];
    size_t rootLength = strlen(files->root);
    size_t nameLength;

    if (strncmp(filename, "data\\", 5) != 0) {
        return NULL;
    }
    nameLength = strlen(filename + 5);
    if (rootLength + nameLength + 2 > sizeof(path)) {
        return NULL;
    }
    memcpy(path, files->root, rootLength);
    path[rootLength] = '\\';
    memcpy(path + rootLength + 1, filename + 5, nameLength + 1);
    for (char *cursor = path + rootLength + 1; *cursor != '\0'; ++cursor) {
        if (*cursor == '/') {
            *cursor = '\\';
        }
    }
    file.stream = fopen(path, "rb");
    return file.stream != NULL ? &file : NULL;
}

static size_t FileSize(void *userData, ReadOnlyFile *file)
{
    long end;
    (void)userData;
    if (fseek(file->stream, 0, SEEK_END) != 0) {
        return 0;
    }
    end = ftell(file->stream);
    (void)fseek(file->stream, 0, SEEK_SET);
    return end < 0 ? 0 : (size_t)end;
}

static size_t ReadFile(void *userData, void *destination, size_t elementSize,
    size_t elementCount, ReadOnlyFile *file)
{
    (void)userData;
    return fread(destination, elementSize, elementCount, file->stream);
}

static int32_t SeekFile(void *userData, ReadOnlyFile *file,
    int32_t offset, int32_t origin)
{
    (void)userData;
    return fseek(file->stream, offset, origin);
}

static void CloseFile(void *userData, ReadOnlyFile *file)
{
    (void)userData;
    (void)fclose(file->stream);
    file->stream = NULL;
}

static void *AllocateMemory(void *userData, uint32_t byteCount)
{
    (void)userData;
    return malloc(byteCount);
}

static void ReleaseMemory(void *userData, void *allocation)
{
    (void)userData;
    free(allocation);
}

static uint32_t ReadU32(const uint8_t *bytes)
{
    uint32_t value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}

static void RecordTagWarning(void *userData, const char *libraryName,
    uint32_t actualTags, uint32_t expectedTags)
{
    uint32_t *warningCount = userData;
    (void)libraryName;
    (void)actualTags;
    (void)expectedTags;
    ++*warningCount;
}

int main(int argc, char **argv)
{
    static const FileReadOperations fileOperations = {
        OpenData, FileSize, ReadFile, SeekFile, CloseFile
    };
    static const SpritePixelMemoryOperations memoryOperations = {
        AllocateMemory, ReleaseMemory
    };
    SpriteDataFiles files;
    FileReadContext fileContext;
    GameDataLoadState loadState = GameDataLoadStateInitializer;
    GameDataLoadContext dataContext;
    SpritePixelLoadContext pixelContext;
    SpriteLibraryReadContext readerContext;
    SpriteLibrary library = { 0 };
    SpriteLibraryResetState *libraries;
    SpriteLibraryLoadContext loadContext;
    FILE *metadataFile;
    uint8_t fixedHeader[0x9f28];
    SpriteImageRecordContext *images;
    SpriteTagRecord tags[300];
    uint32_t pixelCursor = 0;
    uint32_t expectedImageCount;
    uint32_t expectedTagCount = 0;
    uint32_t expectedPixelCursor = sizeof(uint32_t);
    uint32_t tagWarnings = 0;
    int32_t libraryIndex = 0;
    uint32_t systemImageSkip = 0;
    uint8_t result;
    char metadataPath[1024];

    if (argc < 3 || argc > 4) {
        fprintf(stderr, "usage: %s <Data directory> <library name> [slot]\n", argv[0]);
        return 2;
    }
    if (argc == 4) {
        libraryIndex = (int32_t)strtol(argv[3], NULL, 10);
    }
    if (strlen(argv[1]) >= sizeof(files.root)) {
        return 2;
    }
    memcpy(files.root, argv[1], strlen(argv[1]) + 1);
    (void)snprintf(metadataPath, sizeof(metadataPath), "%s\\%s.sg3",
        files.root, argv[2]);
    metadataFile = fopen(metadataPath, "rb");
    if (metadataFile == NULL ||
        fread(fixedHeader, 1, sizeof(fixedHeader), metadataFile) !=
            sizeof(fixedHeader)) {
        fprintf(stderr, "could not read SG3 header: %s\n", metadataPath);
        if (metadataFile != NULL) {
            (void)fclose(metadataFile);
        }
        return 1;
    }
    (void)fclose(metadataFile);

    expectedImageCount = ReadU32(fixedHeader + 16);
    if (libraryIndex != 0 &&
        strcmp((const char *)(fixedHeader + 0x2a8), "system.bmp") == 0) {
        systemImageSkip = 200;
    }
    expectedImageCount -= systemImageSkip;
    if (expectedImageCount == 0 || expectedImageCount > 25500) {
        fprintf(stderr, "unexpected SG3 image count: %u\n", expectedImageCount);
        return 1;
    }
    images = calloc((size_t)expectedImageCount + 1, sizeof(*images));
    if (images == NULL) {
        return 1;
    }
    for (uint32_t group = 0; group < 300; ++group) {
        int16_t imageNumber;
        memcpy(&imageNumber, fixedHeader + 0x50 + group * 2, sizeof(imageNumber));
        if ((int32_t)imageNumber - (int32_t)systemImageSkip > 0) {
            ++expectedTagCount;
        }
    }

    fileContext.operations = &fileOperations;
    fileContext.userData = &files;
    dataContext.files = &fileContext;
    dataContext.settings = NULL;
    dataContext.textSelection = NULL;
    dataContext.state = &loadState;
    pixelContext.gameData = &dataContext;
    pixelContext.memoryOperations = &memoryOperations;
    pixelContext.memoryUserData = NULL;
    pixelContext.sharedPixelBuffer = NULL;
    pixelContext.pixelMode = SpritePixelModeRgb565;
    readerContext.gameData = &dataContext;
    readerContext.pixels = &pixelContext;
    readerContext.pixelCursor = &pixelCursor;

    result = SpriteLibraryRead(&readerContext, &library, argv[2],
        libraryIndex, images, 1, tags, 1);
    if (result == 0 || library.imageCount != expectedImageCount ||
        library.tagCount != expectedTagCount || library.pixels == NULL) {
        fprintf(stderr, "SG3 load mismatch: result=%u images=%u/%u tags=%u/%u\n",
            result, library.imageCount, expectedImageCount,
            library.tagCount, expectedTagCount);
        free(images);
        free(library.pixels);
        return 1;
    }
    for (uint32_t index = 0; index < library.imageCount; ++index) {
        if (images[index].isExternal == 0) {
            expectedPixelCursor += images[index].pixelBytes;
        }
    }
    if (pixelCursor != expectedPixelCursor ||
        pixelCursor > library.pixelBytes + sizeof(uint32_t)) {
        fprintf(stderr, "pixel cursor mismatch: %u expected=%u bytes=%u\n",
            pixelCursor, expectedPixelCursor, library.pixelBytes);
        free(images);
        free(library.pixels);
        return 1;
    }

    libraries = calloc(1, sizeof(*libraries));
    if (libraries == NULL) {
        free(images);
        free(library.pixels);
        return 1;
    }
    loadContext.libraries = libraries;
    loadContext.reader = &readerContext;
    /* The manager's own tables, as in the native object 0x00F55BB0. */
    loadContext.images = libraries->images;
    loadContext.tags = libraries->tags;
    loadContext.showTagSyncWarning = RecordTagWarning;
    loadContext.warningUserData = &tagWarnings;
    SpriteLibrariesReset(libraries, &pixelContext);
    result = SpriteLibraryLoadFile(&loadContext, argv[2],
        libraryIndex);
    if (result == 0 ||
        libraries->items[libraryIndex].imageCount != expectedImageCount ||
        libraries->items[libraryIndex].tagCount != expectedTagCount ||
        libraries->loadedCount != 1 ||
        libraries->nextImage != expectedImageCount + 1 ||
        libraries->nextTag != expectedTagCount + 1 ||
        libraries->pixelBytes != libraries->items[libraryIndex].pixelBytes) {
        fprintf(stderr, "managed load mismatch for %s at slot %d\n",
            argv[2], libraryIndex);
        free(libraries->items[libraryIndex].pixels);
        free(libraries);
        free(images);
        free(library.pixels);
        return 1;
    }

    printf("Loaded %s.sg3: %u images, %u tags, %u pixel bytes, cursor %u; manager and %u tag warnings verified.\n",
        argv[2], library.imageCount, library.tagCount,
        library.pixelBytes, pixelCursor, tagWarnings);
    free(libraries->items[libraryIndex].pixels);
    free(libraries);
    free(images);
    free(library.pixels);
    return 0;
}
