#pragma once

#include "ui/BuildingInfoLive.h"
#include "map/SurfaceTiles.h"
#include "monuments/BuildRequirements.h"
#include "walker/Sound.h"
#include "runtime/DigitalSoundStream.h"
#include "ui/WalkerPortrait.h"

typedef struct InfoPyramidSelectionContext {
    MapSurfaceContext *surface;
    const uint32_t *partCounts;         /* 0x0056F7D8 */
    const uint32_t *mastabaPartCounts; /* 0x0056F7EC */
} InfoPyramidSelectionContext;

/* Whole4F5D90. Uses the real mode6 surface child and shared EAAE84/88
 * found/target fields; it does not approximate complex membership. */
int32_t InfoPyramidFromComplex(
    const InfoPyramidSelectionContext *,int32_t building);

typedef struct InfoAdvisorButtonsContext {
    BuildingInfoLiveContext *ui;
    const BuildingModelRecord *models;
    MonumentBuildRequirements *requirements;
    ScenarioEvent *events;
    const int32_t *eventCount;
    const uint32_t *resourceAdvisors; /* actual0x00784DE8 DWORDs */
} InfoAdvisorButtonsContext;

/* Whole515130. Fifteen actual DWORDs, real resource/progress/request children,
 * and the native definition BYTE at5D19D6 (record+0E), not a resource WORD. */
void InfoAdvisorButtons(const InfoAdvisorButtonsContext *,
    uint32_t output[15]);

/* Reuse the existing48-byte view. Its legacy walkerType member is the
 * script-ID DWORD for actual5E4C20; this input is not the climate table. */
typedef ClimatePreyRecord InfoPortraitScript;
typedef struct InfoWalkerPortraitCodeContext {
    const WalkerQueryRecord *walkers;
    const BuildingTypeRecord *buildings;
    const int32_t *portraitCodes; /* 0x006012EC, DWORD table */
    const InfoPortraitScript *scripts; /* 0x005E4C20, 48-byte rows */
    const uint32_t *selectedScenario; /* 0x00784CB0, low BYTE */
} InfoWalkerPortraitCodeContext;

/* Whole53D280. Full signed EAX portrait code, including the real building
 * group query. The walker resource BYTE is the native alternate-kind overlay. */
int32_t InfoWalkerPortraitCode(
    const InfoWalkerPortraitCodeContext *,int32_t walker);

typedef struct InfoVoiceStreamContext {
    const volatile int32_t *enabled; /* 0x00F55B88 */
    const volatile int32_t *volume; /* 0x00E38ECC */
    const volatile uint8_t *voiceEnabled; /* 0x00E38E65 */
    const char *prefix; /* 0x005F90A4 */
    char *filenameScratch; /* 0x00F55A20, shared */
    DigitalSoundDeviceState *device; /* 0x00E92BF8 */
    const DigitalSoundStreamCloseOperations *operations;
} InfoVoiceStreamContext;
typedef struct InfoWalkerVoiceContext {
    const InfoVoiceStreamContext *stream;
    const char (*voiceNames)[24]; /* 0x005FB16C */
    const char (*specialVoiceNames)[24]; /* 0x0060110C */
} InfoWalkerVoiceContext;
typedef struct InfoWalkerSelectionVoiceContext {
    BuildingInfoLiveContext *ui;
    const InfoWalkerPortraitCodeContext *portrait;
    const WalkerSoundContext *sound;
    const InfoWalkerVoiceContext *voice;
} InfoWalkerSelectionVoiceContext;

/* Whole539A70/53BFE0/53D0B0. Native names are NUL-terminated in24-byte
 * records and fit the32-byte local scratch. Actual digital device/stream
 * operations are required. The two void owners have discarded EAX results
 * throughout the recovered direct caller chain; no incoming garbage API. */
int32_t InfoVoiceStreamPlay(const InfoVoiceStreamContext *,
    const char *name);
void InfoWalkerVoiceVariant(const InfoWalkerVoiceContext *,
    int32_t kind,int32_t variant);
void InfoWalkerSelectionVoice(
    const InfoWalkerSelectionVoiceContext *);
