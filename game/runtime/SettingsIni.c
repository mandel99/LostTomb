#include "runtime/SettingsIni.h"

#include <ctype.h>
#include <stdbool.h>
#include <string.h>

enum {
    SettingsIniModeElementBytes = 20000,
    SettingsIniModeElementCount = 1
};

int32_t IniCompareBytes(const char *left, const char *right,
                                  int32_t byteCount)
{
    for (int32_t i = 0; i < byteCount; ++i) {
        if (left[i] != right[i]) {
            return i + 1;
        }
    }
    return 0;
}

int32_t IniFindKey(const char *buffer, const char *key,
                             int32_t searchBytes)
{
    const size_t keyBytes = strlen(key);
    for (int32_t i = 0; i < searchBytes; ++i) {
        if (buffer[i] == key[0] &&
            IniCompareBytes(buffer + i, key, (int32_t)keyBytes) == 0) {
            return i;
        }
    }
    return 0;
}

int32_t IniFindByte(const char *buffer, char value,
                              int32_t searchBytes)
{
    for (int32_t i = 0; i < searchBytes; ++i) {
        if (buffer[i] == value) {
            return i + 1;
        }
    }
    return 0;
}

int32_t IniParseInteger(const char *text)
{
    const unsigned char *cursor = (const unsigned char *)text;
    while (isspace(*cursor)) {
        ++cursor;
    }

    const bool negative = *cursor == '-';
    if (*cursor == '-' || *cursor == '+') {
        ++cursor;
    }

    uint32_t magnitude = 0;
    while (isdigit(*cursor)) {
        magnitude = magnitude * 10u + (uint32_t)(*cursor - (unsigned char)'0');
        ++cursor;
    }

    const uint32_t bits = negative ? 0u - magnitude : magnitude;
    int32_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

int32_t IniToInteger(const char *text)
{
    return IniParseInteger(text);
}

int32_t SettingsReadIni(const SettingsIniContext *context)
{
    const SettingsIniOperations *operations = context->operations;
    char *buffer = operations->allocate(context->userData,
        SettingsIniBufferBytes);
    if (buffer == NULL) {
        return 0;
    }
    memset(buffer, 0, SettingsIniBufferBytes);

    const FileReadOperations *fileOperations =
        context->files->operations;
    ReadOnlyFile *file = fileOperations->open(
        context->files->userData, "Pharaoh.ini");
    if (file == NULL) {
        operations->showErrorStatus(context->userData,
            "Err:Could not read sierra.ini");
        operations->release(context->userData, buffer);
        return 0;
    }

    (void)fileOperations->read(context->files->userData, buffer,
        SettingsIniModeElementBytes,
        SettingsIniModeElementCount, file);
    fileOperations->close(context->files->userData, file);

    int32_t keyOffset = IniFindKey(buffer, "RAM",
        SettingsIniBufferBytes);
    int32_t equalsOffset = IniFindByte(
        buffer + keyOffset, '=',
        SettingsIniBufferBytes);
    if (keyOffset + equalsOffset > 0) {
        context->settings->ram = IniToInteger(
            buffer + keyOffset + equalsOffset);
    }

    keyOffset = IniFindKey(buffer, "CheckCD",
        SettingsIniBufferBytes);
    if (keyOffset > 0) {
        equalsOffset = IniFindByte(
            buffer + keyOffset, '=',
            SettingsIniBufferBytes);
        if (keyOffset + equalsOffset > 0) {
            context->settings->checkCd = (uint8_t)IniToInteger(
                buffer + keyOffset + equalsOffset);
        }
    }

    keyOffset = IniFindKey(buffer, "CPU",
        SettingsIniBufferBytes);
    if (keyOffset > 0) {
        equalsOffset = IniFindByte(
            buffer + keyOffset, '=',
            SettingsIniBufferBytes);
        if (keyOffset + equalsOffset > 0) {
            context->settings->cpu = IniToInteger(
                buffer + keyOffset + equalsOffset);
        }
    }

    operations->release(context->userData, buffer);
    return 1;
}
