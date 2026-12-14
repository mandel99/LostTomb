#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "core/CompressionIo.h"
#include "core/PkImplode.h"
#include "core/PkExplode.h"

/* The encoder's mutable callback ABI forwards to the shared, complete C
 * owners of0055BDB0/0055BE50. No original-code entrypoints are retained. */
static uint32_t ImplodeRead(uint8_t *buffer, uint32_t *size, void *userData)
{
    return CodecRead(buffer, size, userData);
}

static void ImplodeWrite(uint8_t *buffer, uint32_t *size, void *userData)
{
    CodecWrite(buffer, size, userData);
}

/* Whole0055BF10, reused from src/Unit02641.c and the old mixed/src unit.
 * Keep the movable, zeroed allocation and both allocation failure paths. */
uint32_t PkCompress(uint32_t *checksum, uint32_t *encodedSize,
    const void *input, void *output, uint32_t size,
    const uint32_t *mode, const uint32_t *dictionary,
    const uint32_t crcTable[256], CodecError reportError,
    void *errorUserData)
{
    static const char COMPRESS_ERROR[] =
        "ERR:COMP Error occurred while compressing.";
    HGLOBAL memory = GlobalAlloc(0x42, 0x8dd8);
    PkImplodeState *work;
    CodecContext context = {0};
    uint32_t result = 1;
    if (memory == NULL) return 0;
    work = GlobalLock(memory);
    if (work == NULL) {
        GlobalFree(memory);
        return 0;
    }
    context.encodeInput.data = (uint8_t *)(uintptr_t)input;
    context.encodeInput.capacity = size;
    context.encoded.data = output;
    context.encoded.capacity = size;
    context.mode = 1;
    context.crc = UINT32_MAX;
    context.crcTable = crcTable;
    context.reportError = reportError;
    context.errorUserData = errorUserData;
    if (PkImplode(ImplodeRead, ImplodeWrite, work, &context,
            mode, dictionary) == 0 && context.error == 0) {
        *checksum = ~context.crc;
        *encodedSize = context.encodedSize;
    } else {
        reportError(errorUserData, COMPRESS_ERROR);
        result = 0;
    }
    GlobalUnlock(memory);
    GlobalFree(memory);
    return result;
}

/* Complete allocation/callback parent translation of Pharaoh.exe 0x0055C000.
 * Like the encoder, the native takes a zeroed 0x8DD8-byte global block. */
uint32_t PkDecompress(uint32_t *checksum, const void *input,
    uint32_t inputSize, void *output, uint32_t outputCapacity,
    const PkExplodeTables *tables, const uint32_t crcTable[256],
    PkExplodeError reportError, void *errorUserData)
{
    static const char UNCOMPRESS_ERROR[] =
        "ERR:COMP Error uncompressing.";
    HGLOBAL memory = GlobalAlloc(0x42, 0x8dd8);
    PkExplodeContext *work;
    CodecContext context = {0};
    uint32_t result = 1;
    uint8_t status;
    if (memory == NULL) return 0;
    work = GlobalLock(memory);
    if (work == NULL) {
        GlobalFree(memory);
        return 0;
    }

    context.encoded.data = (uint8_t *)(uintptr_t)input;
    context.encoded.capacity = inputSize;
    context.decoded.data = output;
    context.decoded.capacity = outputCapacity;
    context.mode = 2;
    context.crc = 0xffffffffu;
    context.crcTable = crcTable;
    context.reportError = reportError;
    context.errorUserData = errorUserData;
    status = PkExplode(CodecRead, CodecWrite,
        work, &context, tables);
    if (status == 0 && context.error == 0) {
        *checksum = ~context.crc;
    } else {
        reportError(errorUserData, UNCOMPRESS_ERROR);
        result = 0;
    }
    GlobalUnlock(memory);
    GlobalFree(memory);
    return result;
}
