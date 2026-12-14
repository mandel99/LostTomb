#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

/* Monument laborer walker (Pharaoh.exe 0x004A98B0): leaves its work camp across
   country, fetches stone from storage, forms a sled team and hauls the block to a
   pyramid, sun temple, mausoleum, library, caesareum or lighthouse site. */
typedef struct LaborerLive {
    void *userData;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*crossCountrySetup)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*crossCountryAdvance)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*findWork)(void *,int32_t); /* 0x004BEEB0, this=00D05720 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*arriveAtFarm)(void *,int32_t); /* 0x004BF920, this=00D05720 */
    void (*detachSlot)(void *,int32_t); /* 0x004B3250 */
    void (*roamTicks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*outputDebug)(void *,const char *); /* OutputDebugStringA, IAT 0x0056F0F8 */
    void (*updateTombParts)(void *,void *,int32_t); /* 0x00547B60, receiver first */
    int32_t (*storageWithdraw)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045B570 */
    void (*storageReturn)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045B2A0 */
    int32_t (*create)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4800 */
    uint8_t (*pyramidActive)(void *,int32_t); /* 0x004EEA10 */
    uint8_t (*sunTempleActive)(void *,int32_t); /* 0x00542110 */
    uint8_t (*libraryActive)(void *,int32_t); /* 0x0040EC20, this=006FD5D8 */
    uint8_t (*caesareumActive)(void *,int32_t); /* 0x00417590, this=006FD368 */
    uint8_t (*lighthouseActive)(void *,int32_t); /* 0x004E6B20, this=006DE548 */
    uint8_t (*mausoleumActive)(void *,int32_t); /* 0x004E0530 */
    void (*setLayoutTarget)(void *,int32_t,int32_t); /* 0x004F3000 */
    void (*routeToDestination)(void *,int32_t); /* 0x004B2D20 */
    void (*pairWithMason)(void *,int32_t); /* 0x004F2CF0 */
    void (*resetTravel)(void *,int32_t); /* 0x004F1CB0 */
    uint8_t (*partnerWorking)(void *,int32_t); /* 0x004A9730 */
    uint8_t (*routeHasGap)(void *,int32_t); /* 0x004F2BA0 */
    uint8_t (*levelTile)(void *,int32_t,int32_t *,int32_t *,int32_t); /* 0x004F3370 */
    uint8_t (*retarget)(void *,int32_t); /* 0x004F4320 */
    int32_t (*waitingMason)(void *,int32_t,int32_t); /* 0x004F29E0 */
    void (*walkOnRamp)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004F04D0 */
    void (*beginTravel)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004F02F0 */
    uint8_t (*advanceTravel)(void *,int32_t,int32_t); /* 0x004F1D10 */
    void (*deliverBlock)(void *,int32_t); /* 0x004F2960 */
    void (*sunTempleWork)(void *,int32_t,int32_t,int32_t); /* 0x00541DE0 */
    void (*sunTempleFind)(void *,int32_t,int32_t,int32_t); /* 0x00542A80 */
    void (*libraryWork)(void *,int32_t,int32_t,int32_t); /* 0x0040F0D0, this=006FD5D8 */
    void (*libraryFind)(void *,int32_t,int32_t,int32_t); /* 0x0040F070, this=006FD5D8 */
    uint8_t (*levelWait)(void *,int32_t); /* 0x004F4440 */
    uint8_t (*processingBlocked)(void *); /* 0x004BF9D0, this=00D05720 */
    void (*mausoleumWork)(void *,int32_t,int32_t,int32_t); /* 0x004E0050 */
    void (*mausoleumFind)(void *,int32_t,int32_t,int32_t); /* 0x004E0C00 */
    uint8_t (*queuedForFerry)(void *,int32_t); /* 0x004A35E0 */
    void *smallTomb; /* 0x006F9320 */
    void *mediumTomb; /* 0x006F5648 */
    void *largeTomb; /* 0x006DE9E0 */
    void *grandTomb; /* 0x006E9188 */
    uint8_t *smallTombBusy; /* 0x006F936C */
    uint8_t *mediumTombBusy; /* 0x006F5694 */
    uint8_t *largeTombBusy; /* 0x006DEA2C */
    uint8_t *grandTombBusy; /* 0x006E91D4 */
    int32_t *caesareumPending; /* 0x006FD370 */
    const int32_t *caesareumMode; /* 0x006FD36C */
    int32_t *lighthousePending; /* 0x006DE550 */
    const int32_t *lighthouseMode; /* 0x006DE54C */
    int32_t *libraryPending; /* 0x006FD5E0 */
    const int32_t *libraryMode; /* 0x006FD5DC */
    const int32_t *pyramidCountdown; /* 0x0078D7A4 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *deathImage; /* 0x00F56094 */
    const int32_t *walkImage; /* 0x00F5608C */
    const int32_t *haulImage; /* 0x00F560B4 */
    const int32_t *workImage; /* 0x00F5609C */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} LaborerLive;
void WalkerLaborerActionLive(const LaborerLive *c); /* 0x004A98B0 */
