#pragma once

#include <stdint.h>

typedef struct ScenarioPlayerRuntime ScenarioPlayerRuntime;

enum { EmpireRoutePoints = 50 };

typedef struct EmpireRoutePoint {
    int16_t x;
    int16_t y;
    uint8_t segment;
    uint8_t pad;
} EmpireRoutePoint;

typedef struct EmpireRoute {
    uint8_t step;
    uint8_t reserved1[3];
    EmpireRoutePoint *path;
    EmpireRoutePoint points[EmpireRoutePoints];
    int32_t pathLength;
    int32_t pathCapacity;
    int16_t firstObject;
    int16_t lastObject;
    uint8_t kind;
    uint8_t pointCount;
    uint8_t inUse;
    uint8_t reserved2;
} EmpireRoute;

/* The graphics surface context 0x006DE518. One object serves three native
   roles: the screen fade (0x004D05F0 writes steps, level, jitter and mode),
   the pixel effect 0x004D0650 that consumes them, and the front/back surface
   binding of 0x004D0480 (surfaces, their probed pixels, size and format). */
enum ScreenFadePixelFormat {
    ScreenFadeFormatUnsupported = -1,
    ScreenFadeFormatRgb555 = 0,
    ScreenFadeFormatRgb565 = 1
};
enum ScreenFadeMode {
    ScreenFadeModeBrightness = 0, /* grey at level (+ jitter) */
    ScreenFadeModeNoise = 1       /* halve and streak */
};
enum ScreenFadePixelSlot {
    ScreenFadeFrontPixels = 0,
    ScreenFadeBackPixels = 1,
    ScreenFadePixelSlots = 2
};

typedef struct ScreenFade {
    int32_t steps;        /* remaining effect steps */
    int32_t level;        /* brightness of the brightness mode */
    int32_t width;
    int32_t height;
    int32_t pixelFormat; /* ScreenFadePixelFormat */
    int32_t mode;         /* ScreenFadeMode */
    uint8_t jitter;       /* nonzero: random level offset per step */
    uint8_t pad[3];
    void *frontSurface;
    void *backSurface;
    uint16_t *pixels[ScreenFadePixelSlots];
    uint8_t reserved2[4];
} ScreenFade;

typedef struct NativeRecord90 {
    uint8_t bytes[0x90];
} NativeRecord90;

typedef struct NativeRecord30 {
    uint8_t bytes[0x30];
} NativeRecord30;

typedef struct ShipPlayerResetRecord {
    uint8_t enabled;
    uint8_t reserved01[23];
    uint32_t value;
} ShipPlayerResetRecord;

/* Original addresses 0x00445460 and 0x00413E80. */
void EmpireRouteConstruct(EmpireRoute *route);
void ScreenFadeInitialize(ScreenFade *fade);
void NativeMonumentStageNoop(void *unusedFirst, void *unusedSecond);
void NativeStatePairReset(
    uint32_t *first, uint32_t *second);
uint32_t NativeReturnOne(void);
void NativeTickFlagReset(uint32_t *flag);
uint8_t NativeReturnZeroByte(void);
uint32_t NativeReturnZero(void);
void NativeFloodplainFarmNoop(void);
void NativeFlagZero(uint32_t *flag);
void NativeFlagFromByte(
    uint32_t *flag, uint8_t enabled);
void NativeFillOnes(uint32_t values[1140]);
void NativeLegionClearByte(
    NativeRecord90 records[49], int32_t byteOffset);
void NativeLegionResetWord(
    NativeRecord90 records[49], int32_t wordOffset);
void NativeMessageWordsReset(
    NativeRecord30 records[1000], int32_t wordOffset);
void NativeBuildingFieldClear(
    uint8_t *records, int32_t count, int32_t stride, int32_t byteOffset);
void NativePlayerSquareShowsClear(uint8_t *players);
void NativePositiveCountersDecrement(
    int32_t counters[20]);
void NativeShipRecordsReset(
    ShipPlayerResetRecord records[10]);
void NativeSavedPairsReset(int32_t pairs[4][2]);
void NativeRouteDestinationsReset(
    int32_t values[12996]);
void NativeAmbientScoresClear(
    uint32_t scores[12], uint32_t *active);
uint32_t NativeResourceIsFood(uint32_t type);
void NativeActiveCounterDecrement(
    int32_t active, int32_t *counter);
void NativeSoundRecordsDecay(int32_t records[69][32]);
int32_t NativeLegionHasRecruiting(
    const uint8_t *records, int32_t count);
int32_t NativeLegionActiveCount(
    const uint8_t *records, int32_t count);
int32_t NativeLegionNthActive(
    const uint8_t *records, int32_t count, int32_t ordinal);
void NativeAnimationTimersClear(
    uint32_t first[51], uint8_t second[51]);
void NativePlayerGranaryTotalsMove(
    ScenarioPlayerRuntime *players, int32_t count);
void NativePlayerWorkshopTablesWiden(ScenarioPlayerRuntime *players);
void NativePlayerKnownResourcesClear(ScenarioPlayerRuntime *player);
void CityHousesResetDemands(ScenarioPlayerRuntime *player);
/* Rows of 30 menu entries at 0x005CF75C (0x00405170). */
int32_t SubmenuItemCount(const int32_t rows[][30], int32_t row);
int32_t NativeThreeNonzeroCount(
    const int32_t values[3]);
uint32_t NativePlayerMilestoneCode(
    int16_t first, int16_t second, int16_t third);
int32_t GodsRaAdjustValue(int32_t value,
    int16_t first, int16_t second, int16_t third);
void NativeLargeTablesClear(
    uint32_t first[125000], uint32_t second[500]);
void NativeTenDwordsClear(uint32_t values[10]);
int32_t NativeUndoContains(
    int32_t id, int32_t undoReady, int32_t mode,
    int32_t count, const int16_t values[525]);
int32_t NativeEmpireFreeSlot(uint8_t *records);
void NativeEmpireHitIndexUpdate(
    const uint8_t *inUse, int32_t stride, int32_t *index);
int32_t NativeMenuWidthSelect(
    int32_t key, const int32_t values[6]);
int32_t NativeDefeatState(
    uint8_t firstFlag, uint8_t secondFlag,
    int32_t housingGoalEnabled, int32_t housingGoalValue);
