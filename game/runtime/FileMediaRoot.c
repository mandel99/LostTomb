#include "runtime/FileMediaRoot.h"

#include <string.h>

#include "runtime/CurrentDirectory.h"
#include "runtime/FilePathHelpers.h"

enum {
    NativeMediaRootBufferBytes = 40,
    NativeMediaRootTemplateBytes = 10
};

static const char nativeMediaRootTemplate[NativeMediaRootTemplateBytes] = {
    'c', ':', '\\', '\0', '5', '5', '5', '\0', 'S', 'M'
};

static const char *const supportedMediaExtensions[] = {
    "WAV", "SMK", "555"
};

int32_t FileChangeToMediaRoot(
    FileMediaRootContext *context, const char *path)
{
    FilePathCaptureExtension(path, context->pathState->extension);
    AsciiUppercaseInPlace(
        (uint8_t *)context->pathState->extension);

    int supported = 0;
    for (uint32_t index = 0;
         index < sizeof supportedMediaExtensions /
             sizeof supportedMediaExtensions[0]; ++index) {
        if (strcmp(context->pathState->extension,
                supportedMediaExtensions[index]) == 0) {
            supported = 1;
            break;
        }
    }
    if (supported == 0) {
        return 0;
    }

    memset(context->pathState->mediaFallbackDirectory, 0,
        NativeMediaRootBufferBytes);
    memcpy(context->pathState->mediaFallbackDirectory,
        nativeMediaRootTemplate,
        NativeMediaRootTemplateBytes);
    context->pathState->mediaFallbackDirectory[0] =
        context->mediaDriveLetter;

    return ApplicationSetCurrentDirectory(context->crtErrorState,
        context->pathState->mediaFallbackDirectory) == 0;
}
