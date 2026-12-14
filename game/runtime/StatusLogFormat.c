#include "runtime/StatusLogFormat.h"

#include <string.h>

enum {
    StatusLogTimestampFirstLineLength = 10,
    StatusLogTimestampSecondLineOffset = 10,
    StatusLogTimestampDetailOffset = 14,
    StatusLogTimestampLastFieldOffset = 18,
    StatusLogTimestampLastFieldLength = 2,
    StatusLogTimestampSpaceOffset = 10,
    StatusLogSpaces = 0x2020,
    StatusLogDashCharacter = '-',
    StatusLogDashCharacterCount = 60,
    StatusLogCarriageReturn = 0x0d,
    StatusLogLineFeed = 0x0a,
    StatusLogDashLineLength = 62,
    StatusLogIntegerTextWordCount = 64,
    StatusLogIntegerTextWordSize = 4,
    StatusLogIntegerRadix = 10,
    StatusLogPositiveNineDigitLimit = 999999999
};

_Static_assert(StatusLogIntegerTextWordCount *
        StatusLogIntegerTextWordSize ==
        StatusLogIntegerTextCapacity,
    "Native integer scratch is cleared as 64 four-byte words");
_Static_assert(StatusLogTimestampTextLength == 26,
    "Native timestamp text extent is 26 bytes");
_Static_assert(StatusLogRecordCapacity >=
        StatusLogTimestampPrefixLength +
            StatusLogTextCopyLimit * 2 +
            StatusLogTextCopyLimit + 2 * 2 +
            StatusLogLineEndLength,
    "Record buffer covers the native per-string copy limits");

static int32_t StatusLogIntegerDigitCount(int32_t value)
{
    if (value < 10) {
        return 1;
    }
    if (value < 100) {
        return 2;
    }
    if (value < 1000) {
        return 3;
    }
    if (value < 10000) {
        return 4;
    }
    if (value < 100000) {
        return 5;
    }
    if (value < 1000000) {
        return 6;
    }
    if (value < 10000000) {
        return 7;
    }
    if (value < 100000000) {
        return 8;
    }
    return value > StatusLogPositiveNineDigitLimit ? 0 : 9;
}

int32_t StatusLogIntegerToText(
    char text[StatusLogIntegerTextCapacity], int32_t value,
    int32_t outputOffset, int32_t positiveSign)
{
    memset(text, 0, StatusLogIntegerTextCapacity);

    if (value < 0) {
        /* The native two's-complement negation leaves INT32_MIN unchanged. */
        value = (int32_t)(0u - (uint32_t)value);
        text[outputOffset++] = '-';
    } else if (positiveSign != 0) {
        text[outputOffset++] = '+';
    }

    const int32_t digits = StatusLogIntegerDigitCount(value);
    for (int32_t digit = digits - 1; digit >= 0; --digit) {
        text[outputOffset + digit] = (char)(value % StatusLogIntegerRadix + '0');
        value /= StatusLogIntegerRadix;
    }
    return outputOffset + digits;
}

static int32_t StatusLogCopyText(uint8_t *destination,
    const char *source)
{
    int32_t copied = 0;

    while (copied < StatusLogTextCopyLimit && source[copied] != '\0') {
        destination[copied] = (uint8_t)source[copied];
        ++copied;
    }

    return copied;
}

static void StatusLogWriteSpaces(uint8_t *destination)
{
    destination[0] = (uint8_t)(StatusLogSpaces & 0xff);
    destination[1] = (uint8_t)((StatusLogSpaces >> 8) & 0xff);
}

static void StatusLogWriteLineEnd(uint8_t *destination)
{
    destination[0] = StatusLogCarriageReturn;
    destination[1] = StatusLogLineFeed;
}

static void LocalStatusLogAppend(StatusLogFormatState *state,
    const StatusLogFormatOperations *operations, uint32_t byteCount)
{
    StatusLogAppend(state->appendState, state->recordBuffer,
        byteCount, operations->appendOperations);
}

static void StatusLogFormatDetailedRecord(const char *message,
    const char *detail, int32_t detailValue,
    StatusLogFormatState *state,
    const StatusLogFormatOperations *operations)
{
    uint8_t *const record = state->recordBuffer;
    memcpy(record,
        &state->timestampText[StatusLogTimestampSecondLineOffset], 4);
    memcpy(record + 4,
        &state->timestampText[StatusLogTimestampDetailOffset], 4);
    memcpy(record + 8,
        &state->timestampText[StatusLogTimestampLastFieldOffset],
        StatusLogTimestampLastFieldLength);
    StatusLogWriteSpaces(record + StatusLogTimestampSpaceOffset);

    int32_t length = StatusLogTimestampPrefixLength;
    length += StatusLogCopyText(record + length, message);

    if (detail != NULL) {
        length += StatusLogCopyText(record + length, detail);
        StatusLogWriteSpaces(record + length);
        length += 2;
    }

    if (detailValue != 0) {
        length += StatusLogCopyText(record + length, state->integerText);
        StatusLogWriteSpaces(record + length);
        length += 2;
    }

    StatusLogWriteLineEnd(record + length);
    length += StatusLogLineEndLength;
    LocalStatusLogAppend(state, operations, (uint32_t)length);
}

static void StatusLogFormatInitialRecord(const char *message,
    StatusLogFormatState *state,
    const StatusLogFormatOperations *operations)
{
    uint8_t *const record = state->recordBuffer;
    int32_t length = StatusLogCopyText(record, message);

    memcpy(record + length, state->timestampText,
        StatusLogTimestampFirstLineLength);
    length += StatusLogTimestampFirstLineLength;
    StatusLogWriteLineEnd(record + length);
    LocalStatusLogAppend(state, operations,
        (uint32_t)(length + StatusLogLineEndLength));

    for (int32_t index = 0; index < StatusLogDashCharacterCount; ++index) {
        record[index] = StatusLogDashCharacter;
    }
    StatusLogWriteLineEnd(record + StatusLogSeparatorLength);
    LocalStatusLogAppend(state, operations, StatusLogDashLineLength);
}

void StatusLogFormat(const char *message, const char *detail,
    int32_t detailValue, StatusLogFormatState *state,
    const StatusLogFormatOperations *operations)
{
    operations->refreshTimestampText(operations->userData,
        state->timestampText);

    if (detailValue > 0) {
        (void)StatusLogIntegerToText(state->integerText,
            detailValue - 1, 0, 0);
    }

    if (state->appendState->statusFileInitialized != 0) {
        StatusLogFormatDetailedRecord(message, detail, detailValue,
            state, operations);
        return;
    }

    StatusLogFormatInitialRecord(message, state, operations);
}
