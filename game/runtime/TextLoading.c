#include "runtime/TextLoading.h"

#include <string.h>

static void ReplaceAllocation(const TextFileOperations *operations,
                               void *userData, void **allocation,
                               uint32_t byteCount)
{
    if (*allocation != NULL) {
        operations->release(userData, *allocation);
        *allocation = NULL;
    }
    *allocation = operations->allocate(userData, byteCount);
}

int LoadTextCatalogs(const TextLoadContext *context,
                               const char *primaryFilename,
                               const char *mediaFilename)
{
    const TextFileOperations *operations = context->operations;
    TextCatalog *catalog = context->catalog;
    int32_t file = operations->open(context->userData,
        primaryFilename, TextFileOpenFlags);
    if (file == -1) {
        return 0;
    }

    const uint32_t primarySize = operations->size(context->userData, file);
    const uint32_t primaryPayloadSize =
        primarySize - TextPrimaryFixedBytes;
    ReplaceAllocation(operations, context->userData, catalog->primaryText,
        primaryPayloadSize);
    (void)operations->readText(context->userData, file,
        catalog->primaryHeader, TextPrimaryHeaderBytes);
    (void)operations->readText(context->userData, file,
        catalog->primaryIndex, TextPrimaryIndexBytes);
    (void)operations->readText(context->userData, file,
        *catalog->primaryText, primaryPayloadSize);
    operations->close(context->userData, file);

    file = operations->open(context->userData, mediaFilename,
        TextFileOpenFlags);
    if (file == -1) {
        return 0;
    }

    const uint32_t mediaSize = operations->size(context->userData, file);
    const uint32_t mediaPayloadSize =
        mediaSize - TextMediaIndexBytes;
    ReplaceAllocation(operations, context->userData, catalog->mediaText,
        mediaPayloadSize);
    (void)operations->readText(context->userData, file,
        catalog->mediaIndex, TextMediaIndexBytes);
    (void)operations->readText(context->userData, file,
        *catalog->mediaText, mediaPayloadSize);
    operations->close(context->userData, file);
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004CBDB0. */
const char *TextPointerTableGet(
    const TextPointerTable *table, int32_t index)
{
    if (index >= 0 && index < table->count) return table->entries[index];
    return 0;
}

/* Native MM index startsE209A0; title/subtitle/body areE209FC/E20A00/E20A04.
 * The index stores relative file offsets, never serialized process pointers. */
TextMediaMessageContext TextMediaMessage(
    const TextCatalog *catalog,int32_t messageId)
{
    int32_t offsets[3];
    memcpy(offsets,catalog->mediaIndex+0x5c+(uint32_t)messageId*80,
        sizeof(offsets));
    const char *const text=(const char *)*catalog->mediaText;
    return (TextMediaMessageContext){text+offsets[0],text+offsets[1],text+offsets[2]};
}
