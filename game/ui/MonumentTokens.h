#pragma once

#include "ui/MessageTokens.h"

#include <stdint.h>

enum MonumentBuildingType {
    MonumentTokenPyramid = 183,
    MonumentTokenSmallObelisk = 207,
    MonumentTokenLargeObelisk = 208,
    MonumentTokenSphinx = 210,
    MonumentTokenSunTemple = 213,
    MonumentTokenMausoleum = 222,
    MonumentTokenAlexandriaLibrary = 225,
    MonumentTokenCaesareum = 227,
    MonumentTokenLighthouse = 228,
    MonumentTokenSmallRoyalTomb = 229,
    MonumentTokenAbuSimbel = 230,
    MonumentTokenMediumRoyalTomb = 234,
    MonumentTokenLargeRoyalTomb = 235,
    MonumentTokenGrandRoyalTomb = 236
};

enum MonumentResource {
    MonumentTokenResourceBricks = 12,
    MonumentTokenResourceGranite = 26,
    MonumentTokenResourceCopper = 29
};

enum MonumentPhraseBufferIndex {
    MonumentBufferTotalSecondary,
    MonumentBufferTotalMain,
    MonumentBufferLoadsRemainderSecondary,
    MonumentBufferLoadsRemainderMain,
    MonumentBufferLoadsCurrentSecondary,
    MonumentBufferLoadsCurrentMain,
    MonumentBufferNeededRemainderSecondary,
    MonumentBufferNeededRemainderMain,
    MonumentBufferNeededCurrentSecondary,
    MonumentBufferNeededCurrentMain,
    MonumentBufferCount
};

/* Cells of the native pyramid progress report (the info init reports). */
typedef struct PyramidProgressState {
    int32_t height;            /* 0x00EADC4C */
    int32_t frontierMain;     /* 0x00EADC60 */
    int32_t frontierCasing;   /* 0x00EADC64 */
    int32_t mainRemaining;    /* 0x00EADC68 */
    int32_t casingRemaining;  /* 0x00EADC6C */
    int32_t mainTotal;        /* 0x00EADC70 */
    int32_t casingTotal;      /* 0x00EADC74 */
    int32_t percent;           /* 0x00EADC7C */
} PyramidProgressState;

typedef struct ScriptedMonumentProgress {
    int32_t material;
    int32_t percent;
    int32_t materialTotal;
} ScriptedMonumentProgress;

typedef struct MonumentStockProgress {
    int32_t material;
    int32_t percent;
    int32_t materialTotal;
} MonumentStockProgress;

typedef struct MonumentResources {
    int32_t first;   /* 0x00EADB34 */
    int32_t second;  /* 0x00EADB30 */
} MonumentResources;

typedef const char *(*MonumentNameFunction)(
    void *userData, int32_t buildingId);
typedef const char *(*MonumentResourceNameFunction)(
    void *userData, int32_t resource);

typedef struct MonumentTokenContext {
    int32_t buildingId;               /* 0x00EADD6C */
    int16_t buildingType;             /* type of buildingId */
    int16_t sphinxStage;              /* current city word +433A */
    int32_t obeliskProgress;          /* building byte +55 (0x00799A2D) */
    MonumentResources resources;
    PyramidProgressState pyramid;
    ScriptedMonumentProgress caesareum;
    ScriptedMonumentProgress lighthouse;
    ScriptedMonumentProgress mausoleum;
    MonumentStockProgress library;
    int32_t abuSimbelPercent;        /* 0x00EADBD4 */
    int32_t sunTempleMaterial;       /* 0x00EADC3C */
    int32_t sunTemplePercent;        /* 0x00EADC40 */
    int32_t sunTempleMaterialTotal; /* 0x00EADC44 */
    int32_t tombPercent;              /* 0x00EADB4C */
    TextLookupFunction lookupText;              /* 0x004CC110 */
    MonumentNameFunction monumentName;          /* 0x00510DC0 */
    MonumentResourceNameFunction resourceName;  /* 0x00510F90 */
    void *userData;
    TextBuffer percentBuffer;
    TextBuffer coursesBuffer;
    TextBuffer phraseBuffers[MonumentBufferCount];
} MonumentTokenContext;

/* Original addresses 0x00447C20 through 0x00448270. */
const char *MonumentTokenName(
    const MonumentTokenContext *context);
const char *MonumentTokenPercentComplete(
    MonumentTokenContext *context);
const char *MonumentTokenCoursesComplete(
    MonumentTokenContext *context);
const char *MonumentTokenNeededCurrentMain(
    MonumentTokenContext *context);
const char *MonumentTokenNeededCurrentSecondary(
    MonumentTokenContext *context);
const char *MonumentTokenNeededRemainderMain(
    MonumentTokenContext *context);
const char *MonumentTokenNeededRemainderSecondary(
    MonumentTokenContext *context);
const char *MonumentTokenLoadsWord(
    const MonumentTokenContext *context, int32_t count);
const char *MonumentTokenLoadsCurrentMain(
    MonumentTokenContext *context);
const char *MonumentTokenLoadsCurrentSecondary(
    MonumentTokenContext *context);
const char *MonumentTokenLoadsRemainderMain(
    MonumentTokenContext *context);
const char *MonumentTokenLoadsRemainderSecondary(
    MonumentTokenContext *context);
const char *MonumentTokenTotalMain(
    MonumentTokenContext *context);
const char *MonumentTokenTotalSecondary(
    MonumentTokenContext *context);
