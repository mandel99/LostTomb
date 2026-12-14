#pragma once
#include "runtime/DigitalSoundDevice.h"
#include "core/CrtRandom.h"
#include "building/TypeQueries.h"
/* Sample rows: a terrain row holds eleven sample ids and their count at [11];
   a building row holds four and the count at [4]. */
typedef int32_t AmbientTerrainSampleRow[12];
typedef int32_t AmbientBuildingSampleRow[5];
typedef struct AmbientTileLive {
    const int32_t *enabled; /* 0x00F55B88 */
    const int32_t *fullscreen; /* 0x00F53F78 */
    const int32_t *fullscreenWidth; /* 0x00F53F60 */
    const int32_t *windowWidth; /* 0x00F53F64 */
    const int32_t *height; /* 0x00E38D98 */
    const int32_t *volume; /* 0x00E38ED0 */
    const uint8_t *ambientEnabled; /* 0x00E38EC0 */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    const uint32_t *terrain; /* 0x00AF598C */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const AmbientTerrainSampleRow *terrainSamples; /* 0x00F54550 */
    const AmbientBuildingSampleRow *buildingSamples; /* 0x00F54670 */
    /* Temple subtype 13, 11 and the others. */
    const AmbientBuildingSampleRow *templeSamples[3]; /* 0x00F54990, 0x00F549E0, 0x00F549F4 */
    CrtRandom *random; /* 0x00604950 */
    DigitalSoundRequest *request; /* 0x00E92DA8 */
    DigitalSoundDeviceState *device; /* 0x00E92BF8 */
    const DigitalSoundDeviceOperations *operations;
    void *user;
    int32_t (*pixelToGrid)(void *,int32_t,int32_t,int32_t); /* 0x00430960 */
    /* x87 FILD width; FDIVR float 128.0 (EXE 570150); FILD x; FMUL; FTOL.
       Host preserves original x87 precision/control state and exception behaviour. */
    int32_t (*panX87)(void *,int32_t,int32_t);
} AmbientTileLive;
void AmbientTilePlayLive(const AmbientTileLive *); /* 0x0053ACF0 */
