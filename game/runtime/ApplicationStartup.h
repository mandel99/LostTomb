#pragma once

#include <stdint.h>

#include "runtime/ApplicationMediaProbe.h"
#include "runtime/SettingsDefaultNames.h"
#include "runtime/SettingsLoad.h"
#include "runtime/TextLoading.h"

enum {
    ApplicationDirectoryBytes = 100,
    ApplicationDirectoryQueryBytes = 0x104,
    ApplicationDirectoryRangeError = 0x22
};

typedef enum ApplicationConfigurationResult {
    AppConfigurationReady = 0,
    AppConfigurationSettingsFailed = 1,
    AppConfigurationTextFailed = 2
} ApplicationConfigurationResult;

typedef struct ApplicationConfiguration {
    const SettingsLoadContext *settings;
    const TextLoadContext *texts;
    const StartupMediaDriveState *mediaDriveState;
    const StartupMediaProbeOperations *mediaProbeOperations;
    uint8_t *detectedDriveLetter;
    TextSelection *textSelection;
    const SettingsDefaultNameDestinations *defaultNames;
    const char *primaryTextFilename;
    const char *mediaTextFilename;
} ApplicationConfiguration;

/* The arguments of native _getcwd(buffer, 100): the caller's 100-byte buffer
   (0x00E36B94 at startup, 0x00E36E84 elsewhere) and the CRT errno cell. */
typedef struct ApplicationDirectoryState {
    char *path; /* 0x00E36B94, ApplicationDirectoryBytes bytes */
    uint32_t *runtimeErrno; /* 0x01266430 */
} ApplicationDirectoryState;

typedef struct ApplicationDirectoryOperations {
    void *userData;
    uint32_t (*getCurrentDirectory)(void *userData,
                                      uint32_t bufferCapacity,
                                      char *buffer);
} ApplicationDirectoryOperations;

/* Ordered settings/text startup phase observed in native 0x00413ED0. The
 * optional media probe's result is ignored; it only selects a drive letter. */
ApplicationConfigurationResult ApplicationLoadConfiguration(
    const ApplicationConfiguration *configuration);

/* Original entry 0x005623FC. Copies GetCurrentDirectoryA's result into the
   native 100-byte directory buffer when it fits; an oversized path sets the
   runtime range error and leaves the previous buffer bytes intact. */
void ApplicationCaptureCurrentDirectory(
    ApplicationDirectoryState *state,
    const ApplicationDirectoryOperations *operations);
