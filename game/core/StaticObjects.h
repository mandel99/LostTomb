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
void NativeNoop00401d30(void *unusedFirst, void *unusedSecond);
void NativeStatePairReset0041df60(
    uint32_t *first, uint32_t *second);
uint32_t NativeReturnOne00433c80(void);
void NativeFlagReset00452150(uint32_t *flag);
uint8_t NativeReturnZeroByte00477f60(void);
uint32_t NativeReturnZero0047d350(void);
void NativeNoop00489500(void);
void NativeFlagZero004e7e10(uint32_t *flag);
void NativeFlagFromByte004e7e20(
    uint32_t *flag, uint8_t enabled);
void NativeFillOnes00404330(uint32_t values[1140]);
void NativeRecord90ClearByte004d3f40(
    NativeRecord90 records[49], int32_t byteOffset);
void NativeRecord90SetWordMinusOne004d1840(
    NativeRecord90 records[49], int32_t wordOffset);
void NativeRecord30SetThreeWordsMinusOne004d1860(
    NativeRecord30 records[1000], int32_t wordOffset);
void NativeBuildingFieldClear004d4080(
    uint8_t *records, int32_t count, int32_t stride, int32_t byteOffset);
void NativeTwoWordsClear004d40a0(uint8_t *players);
void NativePositiveCountersDecrement004e1850(
    int32_t counters[20]);
void NativeShipRecordsReset0046a260(
    ShipPlayerResetRecord records[10]);
void NativePairsSetMinusOne004de140(int32_t pairs[4][2]);
void NativeDwordsSetMinusOne00517a20(
    int32_t values[12996]);
void NativeAmbientScoresClear0053b670(
    uint32_t scores[12], uint32_t *active);
uint32_t NativeTypeIsSupported005013a0(uint32_t type);
void NativeActiveCounterDecrement004ea740(
    int32_t active, int32_t *counter);
void NativeServiceRecordsDecay0041d6f0(int32_t records[69][32]);
int32_t NativeRecord90HasReady004b7590(
    const uint8_t *records, int32_t count);
int32_t NativeRecord90ActiveCount004b78f0(
    const uint8_t *records, int32_t count);
int32_t NativeRecord90NthActive004b78b0(
    const uint8_t *records, int32_t count, int32_t ordinal);
void NativeTablesClear0040f250(
    uint32_t first[51], uint8_t second[51]);
void NativePlayerCopySevenDwords004d1880(
    ScenarioPlayerRuntime *players, int32_t count);
void NativePlayerExpandWordTables004d1a70(ScenarioPlayerRuntime *players);
void NativeCurrentPlayerBlockClear004d4040(ScenarioPlayerRuntime *player);
void CityHousesResetDemands(ScenarioPlayerRuntime *player);
/* Rows of 30 menu entries at 0x005CF75C (0x00405170). */
int32_t SubmenuItemCount(const int32_t rows[][30], int32_t row);
int32_t NativeThreeNonzeroCount004f5020(
    const int32_t values[3]);
uint32_t NativePlayerMilestoneCode004c5190(
    int16_t first, int16_t second, int16_t third);
int32_t GodsRaAdjustValue(int32_t value,
    int16_t first, int16_t second, int16_t third);
void NativeLargeTablesClear004b32a0(
    uint32_t first[125000], uint32_t second[500]);
void NativeTenDwordsClear0046a080(uint32_t values[10]);
int32_t NativeUndoContains004851b0(
    int32_t id, int32_t undoReady, int32_t mode,
    int32_t count, const int16_t values[525]);
int32_t NativeEmpireFreeSlot00407340(uint8_t *records);
void NativeEmpireHitIndexUpdate00442500(
    const uint8_t *inUse, int32_t stride, int32_t *index);
int32_t NativeMetricSelect004d5ef0(
    int32_t key, const int32_t values[6]);
int32_t NativeScenarioState004ea880(
    uint8_t firstFlag, uint8_t secondFlag,
    int32_t housingGoalEnabled, int32_t housingGoalValue);
