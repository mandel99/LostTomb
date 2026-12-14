#include "core/PkExplode.h"
#include "core/CompressionIo.h"
#include "core/CompressionTables.h"

#include <string.h>

enum {
    PkExplodeDecodeError = 0x306,
    PkExplodeWindowBytes = 0x1000 /* the dictionary kept before the output */
};

static uint32_t ShiftRightX86(uint32_t value, uint32_t count)
{
    return value >> (count & 31u);
}

static uint32_t ShiftLeftX86(uint32_t value, uint32_t count)
{
    return value << (count & 31u);
}

/* Complete indirect-callback C translation of Pharaoh.exe 0x0055D080. */
int32_t PkExplodeConsumeBits(
    PkExplodeContext *context, uint32_t bitCount)
{
    uint32_t remaining = context->bitsRemaining;
    if (bitCount <= remaining) {
        context->bitsRemaining = remaining - bitCount;
        context->bitBuffer = ShiftRightX86(context->bitBuffer, bitCount);
        return 0;
    }

    context->bitBuffer = ShiftRightX86(context->bitBuffer, remaining);
    if (context->inputIndex == context->inputSize) {
        context->inputIndex = 0x800;
        context->inputSize = context->read(context->inputBuffer,
            &context->inputIndex, context->readUserData);
        if (context->inputSize == 0) return 1;
        context->inputIndex = 0;
    }

    context->bitBuffer |=
        (uint32_t)context->inputBuffer[context->inputIndex++] << 8;
    context->bitBuffer = ShiftRightX86(context->bitBuffer,
        bitCount - remaining);
    context->bitsRemaining = remaining - bitCount + 8;
    return 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x0055CE50. */
uint32_t PkExplodeDecodeNextToken(
    PkExplodeContext *context)
{
    uint32_t token;
    if ((context->bitBuffer & 1u) == 0) {
        if (PkExplodeConsumeBits(context, 1) != 0)
            return PkExplodeDecodeError;
        token = context->bitBuffer & 0xffu;
        if (context->literalMode == 0) {
            if (PkExplodeConsumeBits(context, 8) != 0)
                return PkExplodeDecodeError;
        } else {
            if (token == 0) {
                if (PkExplodeConsumeBits(context, 8) != 0)
                    return PkExplodeDecodeError;
                token = context->literalCodeDirect[
                    context->bitBuffer & 0xffu];
            } else {
                token = context->lengthCode[token];
                if (token == 0xffu) {
                    if ((context->bitBuffer & 0x3fu) == 0) {
                        if (PkExplodeConsumeBits(context, 6) != 0)
                            return PkExplodeDecodeError;
                        token = context->lengthCode6[
                            context->bitBuffer & 0x7fu];
                    } else {
                        if (PkExplodeConsumeBits(context, 4) != 0)
                            return PkExplodeDecodeError;
                        token = context->lengthCode4[
                            context->bitBuffer & 0xffu];
                    }
                }
            }
            if (PkExplodeConsumeBits(context,
                    context->lengthBitCount[token]) != 0)
                return PkExplodeDecodeError;
        }
    } else {
        uint32_t extraBits, extraValue;
        if (PkExplodeConsumeBits(context, 1) != 0)
            return PkExplodeDecodeError;
        token = context->literalCode[context->bitBuffer & 0xffu];
        if (PkExplodeConsumeBits(context,
                context->literalBitCount[token]) != 0)
            return PkExplodeDecodeError;
        extraBits = context->literalExtraBitCount[token];
        if (extraBits != 0) {
            extraValue = (ShiftLeftX86(1u, extraBits) - 1u) &
                context->bitBuffer;
            if (PkExplodeConsumeBits(context, extraBits) != 0 &&
                token + extraValue != 0x10eu)
                return PkExplodeDecodeError;
            token = context->literalBase[token] + extraValue;
        }
        token += 0x100u;
    }
    return token;
}

/* Complete one-callee C translation of Pharaoh.exe 0x0055D000. */
uint32_t PkExplodeGetCopyOffset(
    PkExplodeContext *context, uint32_t length)
{
    uint32_t offset = context->distanceCode[context->bitBuffer & 0xffu];
    if (PkExplodeConsumeBits(context,
            context->distanceExtraBitCount[offset]) != 0)
        return 0;
    if (length == 2) {
        offset = (offset << 2) | (context->bitBuffer & 3u);
        if (PkExplodeConsumeBits(context, 2) != 0) return 0;
    } else {
        offset = ShiftLeftX86(offset, context->distanceBitCount) |
            (context->distanceMask & context->bitBuffer);
        if (PkExplodeConsumeBits(context,
                context->distanceBitCount) != 0)
            return 0;
    }
    return offset + 1;
}

/* Complete three-callee C translation of Pharaoh.exe 0x0055CD50. */
uint32_t PkExplodeData(PkExplodeContext *context)
{
    uint32_t token;
    context->outputPosition = PkExplodeWindowBytes;
    for (;;) {
        token = PkExplodeDecodeNextToken(context);
        if (token <= 0x304u) {
            if (token < 0x100u) {
                context->outputBuffer[context->outputPosition++] =
                    (uint8_t)token;
            } else {
                uint32_t length = token - 0xfeu;
                uint32_t offset = PkExplodeGetCopyOffset(
                    context, length);
                uint8_t *destination;
                uint8_t *source;
                if (offset == 0) {
                    token = PkExplodeDecodeError;
                    break;
                }
                destination = context->outputBuffer +
                    context->outputPosition;
                source = destination - offset;
                context->outputPosition += length;
                do {
                    *destination++ = *source++;
                } while (--length != 0);
            }
            if (context->outputPosition >= 2u * PkExplodeWindowBytes) {
                uint32_t size = PkExplodeWindowBytes;
                context->write(context->outputBuffer + PkExplodeWindowBytes,
                    &size, context->readUserData);
                memmove(context->outputBuffer,
                    context->outputBuffer + PkExplodeWindowBytes,
                    context->outputPosition - PkExplodeWindowBytes);
                context->outputPosition -= PkExplodeWindowBytes;
            }
            continue;
        }
        break;
    }

    {
        uint32_t size = context->outputPosition - PkExplodeWindowBytes;
        context->write(context->outputBuffer + PkExplodeWindowBytes,
            &size, context->readUserData);
    }
    return token;
}

/* The native fills each table with a do-while: its first store precedes
 * the bound test, so an out-of-range code still stores once at its offset
 * from the context base. */
static void FillDecodeTable(PkExplodeContext *context, size_t table,
    uint32_t index, uint32_t limit, uint8_t stepBits, uint8_t symbol)
{
    uint8_t *const base = (uint8_t *)context + table;
    do {
        base[index] = symbol;
        index += 1u << (stepBits & 31u);
    } while (index < limit);
}

void PkExplodeBuildLengthTables(PkExplodeContext *context,
    const uint16_t codeTable[256])
{
    for (int32_t symbol = 255; symbol >= 0; --symbol) {
        uint8_t length = context->lengthBitCount[symbol];
        const uint16_t code = codeTable[symbol];
        if (length < 9u) {
            FillDecodeTable(context,
                offsetof(PkExplodeContext, lengthCode), code, 0x100u,
                length, (uint8_t)symbol);
        } else if ((code & 0xffu) == 0) {
            length = (uint8_t)(length - 8u);
            context->lengthBitCount[symbol] = length;
            FillDecodeTable(context,
                offsetof(PkExplodeContext, literalCodeDirect),
                (uint32_t)code >> 8, 0x100u, length, (uint8_t)symbol);
        } else {
            context->lengthCode[code & 0xffu] = 0xffu;
            if ((code & 0x3fu) == 0) {
                length = (uint8_t)(length - 6u);
                context->lengthBitCount[symbol] = length;
                FillDecodeTable(context,
                    offsetof(PkExplodeContext, lengthCode6),
                    (uint32_t)code >> 6, 0x80u, length, (uint8_t)symbol);
            } else {
                length = (uint8_t)(length - 4u);
                context->lengthBitCount[symbol] = length;
                FillDecodeTable(context,
                    offsetof(PkExplodeContext, lengthCode4),
                    (uint32_t)code >> 4, 0x100u, length, (uint8_t)symbol);
            }
        }
    }
}

/* Complete four-callee C translation of Pharaoh.exe 0x0055CBD0. */
uint8_t PkExplode(PkExplodeRead read,
    PkExplodeWrite write, PkExplodeContext *context,
    void *userData, const PkExplodeTables *tables)
{
    context->read = read;
    context->write = write;
    context->readUserData = userData;
    context->inputIndex = 0x800;
    context->inputSize = read(context->inputBuffer,
        &context->inputIndex, userData);
    if (context->inputSize < 5) return 3;

    context->literalMode = context->inputBuffer[0];
    context->distanceBitCount = context->inputBuffer[1];
    context->bitBuffer = context->inputBuffer[2];
    context->bitsRemaining = 0;
    context->inputIndex = 3;
    if (context->distanceBitCount <= 3 ||
        context->distanceBitCount >= 7)
        return 1;
    context->distanceMask = 0xffffu >>
        (16u - context->distanceBitCount);

    if (context->literalMode != 0) {
        if (context->literalMode != 1) return 2;
        memcpy(context->lengthBitCount, tables->lengthBitCount, 0x100);
        PkExplodeBuildLengthTables(context, tables->lengthCode);
    }
    memcpy(context->literalBitCount, tables->literalBitCount, 0x10);
    DecompressionBuildDecodeTable(0x10,
        context->literalBitCount, tables->literalCodeStart,
        context->literalCode);
    memcpy(context->literalExtraBitCount,
        tables->literalExtraBitCount, 0x10);
    memcpy(context->literalBase, tables->literalBase, 0x20);
    memcpy(context->distanceExtraBitCount,
        tables->distanceExtraBitCount, 0x40);
    DecompressionBuildDecodeTable(0x40,
        context->distanceExtraBitCount, tables->distanceCodeStart,
        context->distanceCode);

    return PkExplodeData(context) == PkExplodeDecodeError ? 4 : 0;
}
