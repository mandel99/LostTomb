#pragma once

#include <stdint.h>

typedef void (*ScenarioLoadStep)(void *userData);

typedef struct ScenarioLoadMapContext {
    void *userData;
    ScenarioLoadStep resetBeforeLoad; /* 0x0046FA40 */
    void (*directoryCapture)(void *userData, char *buffer); /* 0x004CE3A0 */
    void (*selectFilename)(void *userData, const char *source,
        char *destination, int32_t mode); /* 0x004CBEA0 */
    void (*directoryRestore)(void *userData, char *buffer); /* 0x004CE3C0 */
    const char *pathPrefix; /* 0x0057626C */
    const char *filenameSource; /* 0x00576274 */
    char *directoryBuffer; /* 0x00E37078 */
    char *selectedFilename; /* 0x00E38AEC */
    int32_t (*loadMapFile)(void *userData, const char *path, int32_t mode); /* 0x004D5820 */
    ScenarioLoadStep afterFileLoad; /* 0x00444A80 */
    const uint32_t *scenarioCoordinates; /* 0x00784904 */
    uint32_t *activeCoordinates; /* 0x00BCA2D0 */
    ScenarioLoadStep initializeMapPosition; /* 0x0046F7B0 */
    int16_t *pointX; /* 0x00784BC0 */
    int16_t *pointY; /* 0x00784BE0 */
    uint32_t pointCount;
    const int32_t *mapOriginX; /* 0x00BCA2E8 */
    const int32_t *mapOriginY; /* 0x00BCA2EC */
    uint8_t (*validMapPoint)(void *userData, int32_t x, int32_t y); /* 0x0046F930 */
    void (*drawText)(void *userData, int32_t group, const char *text,
        int32_t x, int32_t y, int32_t argument, uint32_t color); /* 0x004CC560 */
    const char *title; /* 0x00784914 */
    const char *description; /* 0x00784954 */
    const uint32_t *textColor; /* 0x00F56F84 */
    void (*calculateLookup)(void *userData, int32_t orientation,
        int32_t argument); /* 0x00430530 */
    const uint32_t *orientation; /* 0x00E94E04 */
    const uint32_t *editorMode; /* 0x00605A3C */
    ScenarioLoadStep editorPrepare; /* 0x004BB090 */
    const int16_t *editorBounds; /* 0x00784C8C */
    void (*editorCenter)(void *userData, int16_t x, int16_t y,
        int32_t argument); /* 0x004BBD40 */
    ScenarioLoadStep finalSteps[12];
} ScenarioLoadMapContext;

void ScenarioLoadMap(ScenarioLoadMapContext *context);
