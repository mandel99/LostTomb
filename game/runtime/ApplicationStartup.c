#include "runtime/ApplicationStartup.h"

#include <string.h>

ApplicationConfigurationResult ApplicationLoadConfiguration(
    const ApplicationConfiguration *c)
{
    if (SettingsLoad(c->settings) == 0) {
        return AppConfigurationSettingsFailed;
    }
    if (LoadTextCatalogs(c->texts, c->primaryTextFilename,
            c->mediaTextFilename) == 0) {
        return AppConfigurationTextFailed;
    }

    uint8_t detectedDriveLetter = (uint8_t)'D';
    (void)ApplicationProbeMediaDrive(c->mediaDriveState,
        c->mediaProbeOperations, &detectedDriveLetter);
    *c->detectedDriveLetter = detectedDriveLetter;

    SettingsLoadDefaultNames(c->textSelection, c->defaultNames);
    return AppConfigurationReady;
}

void ApplicationCaptureCurrentDirectory(
    ApplicationDirectoryState *state,
    const ApplicationDirectoryOperations *operations)
{
    char currentDirectory[ApplicationDirectoryQueryBytes];
    const uint32_t pathLength = operations->getCurrentDirectory(
        operations->userData,
        ApplicationDirectoryQueryBytes,
        currentDirectory);

    if (pathLength == 0 ||
        pathLength + 1 >= ApplicationDirectoryQueryBytes + 1) {
        return;
    }

    const uint32_t pathBytes = pathLength + 1;
    if (pathBytes > ApplicationDirectoryBytes) {
        *state->runtimeErrno = ApplicationDirectoryRangeError;
        return;
    }

    /* The native copies with strcpy, up to the terminator. */
    for (uint32_t index = 0;; ++index) {
        state->path[index] = currentDirectory[index];
        if (currentDirectory[index] == '\0') break;
    }
}
