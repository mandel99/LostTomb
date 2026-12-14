#pragma once

#include <stdint.h>

#include "runtime/StatusLogAppend.h"

enum {
    StatusLogTextCopyLimit = 100,
    StatusLogIntegerTextCapacity = 256,
    StatusLogTimestampTextLength = 26,
    StatusLogRecordCapacity = 318,
    StatusLogTimestampPrefixLength = 12,
    StatusLogSeparatorLength = 60,
    StatusLogLineEndLength = 2
};

typedef struct StatusLogFormatState {
    StatusLogAppendState *appendState;
    /* Process-global scratch buffers. They retain text between calls,
       including the stale integer text used for negative details. */
    uint8_t *recordBuffer; /* 0x00E36C90 */
    char *integerText; /* 0x00E34238 */
    char *timestampText; /* 0x00E36F10 */
} StatusLogFormatState;

typedef struct StatusLogFormatOperations {
    void *userData;
    /* Supplies the 26 bytes produced by the native CRT time conversion chain. */
    void (*refreshTimestampText)(void *userData, /* 0x004CE8E0 */
        char timestampText[StatusLogTimestampTextLength]);
    const StatusLogAppendOperations *appendOperations;
} StatusLogFormatOperations;

/* Native entry 0x004CC5C0. The native callers supply an output offset within
   the 256-byte shared scratch text and a zero/nonzero positive-sign flag. */
int32_t StatusLogIntegerToText(
    char text[StatusLogIntegerTextCapacity], int32_t value,
    int32_t outputOffset, int32_t positiveSign);

/* Native entry 0x004CE6E0. Message and detail strings are read for at most
   100 bytes each; detail may be null. `detailValue` retains native signed
   behavior, including its positive-only integer conversion condition. */
void StatusLogFormat(const char *message, const char *detail,
    int32_t detailValue, StatusLogFormatState *state,
    const StatusLogFormatOperations *operations);
