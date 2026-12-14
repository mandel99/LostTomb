#pragma once

#include "ui/BuildingInfoDrawLive.h"

/* Borrowed actual EA1870 player records, stride49D8. These are concrete
 * overlapping views of saved scene fields, not a parallel player state. */
typedef struct InfoServicesPlayerRecord {
    uint8_t reserved0000[0x8];
    int32_t taxPercentage;                 /* EA1878, DWORD */
    uint8_t reserved000c[0x2790-0xc];
    int32_t palaceBuildingId;             /* EA4000, DWORD */
    uint8_t reserved2794[0x2c84-0x2794];
    int32_t stolenThisYear;               /* EA44F4, DWORD */
    uint8_t reserved2c88[0x2c98-0x2c88];
    int32_t salary;                        /* EA4508, DWORD */
    int32_t salaryRank;                   /* EA450C, DWORD */
    uint8_t reserved2ca0[0x438c-0x2ca0];
    int32_t monthsSinceFestival;          /* EA5BFC, DWORD */
    uint8_t reserved4390[0x4486-0x4390];
    uint16_t palacePlaced;                 /* EA5CF6, WORD zero test */
    uint8_t reserved4488[4];
    int16_t palaceRobberies;               /* EA5CFC, MOVSX WORD */
    uint8_t reserved448e[0x44f8-0x448e];
    int32_t festivalPlannedSize;          /* EA5D68, DWORD */
    int32_t festivalPlannedMonths;        /* EA5D6C, DWORD */
    uint8_t reserved4500[0x4528-0x4500];
    int32_t festivalEffectFirst;          /* EA5D98, DWORD zero test */
    int32_t festivalEffectSecond;         /* EA5D9C, DWORD zero test */
    uint8_t reserved4530[0x49d8-0x4530];
} InfoServicesPlayerRecord;

typedef struct InfoServicesLiveContext {
    const StorageInfoDrawContext *drawing;
    const InfoServicesPlayerRecord *players;
    const uint32_t *currentPlayer; /* actual 0x00EAAC28 */
    const int32_t *month;           /* 0x0078D7C0 */
    const InfoSquareDrawContext *squareButtons;
    const SquareButtonRecord *taxArrows; /* 0x005C8D38, two 24-byte rows */
    const char *spaceSuffix;       /* 0x0057C048, bytes 20 00 */
    const char *percentSuffix;     /* 0x005E03FC, percent sign and NUL */
} InfoServicesLiveContext;

/* Complete real rendering providers. The nested draw context borrows the
 * actual224-byte info state,264-byte buildings, shared text selection/cursor,
 * font views, initialized layout and actual image/clip/framebuffer state.
 * The Native callers consume no EAX result from these drawing procedures. */
void InfoServicesDrawBandstand(const InfoServicesLiveContext *);
void InfoServicesDrawBooth(const InfoServicesLiveContext *);
void InfoServicesDrawSenetHouse(const InfoServicesLiveContext *);
void InfoServicesDrawZoo(const InfoServicesLiveContext *);
void InfoServicesDrawPavilion(const InfoServicesLiveContext *);
void InfoServicesDrawConservatory(const InfoServicesLiveContext *);
void InfoServicesDrawDanceSchool(const InfoServicesLiveContext *);
void InfoServicesDrawJugglerSchool(const InfoServicesLiveContext *);
void InfoServicesDrawScribalSchool(const InfoServicesLiveContext *);
void InfoServicesDrawLibrary(const InfoServicesLiveContext *);
void InfoServicesDrawApothecary(const InfoServicesLiveContext *);
void InfoServicesDrawMortuary(const InfoServicesLiveContext *);
void InfoServicesDrawPhysician(const InfoServicesLiveContext *);
void InfoServicesDrawDentist(const InfoServicesLiveContext *);
void InfoServicesDrawPoliceStation(const InfoServicesLiveContext *);
void InfoServicesDrawFirehouse(const InfoServicesLiveContext *);
void InfoServicesDrawArchitectPost(const InfoServicesLiveContext *);
void InfoServicesDrawMansionForeground(const InfoServicesLiveContext *);
void InfoServicesDrawMansion(const InfoServicesLiveContext *);
void InfoServicesDrawPalace(const InfoServicesLiveContext *);
void InfoServicesDrawCourthouse(const InfoServicesLiveContext *);
void InfoServicesDrawTaxCollector(const InfoServicesLiveContext *);
void InfoServicesDrawMissionPost(const InfoServicesLiveContext *);
void InfoServicesDrawNativeHut(const InfoServicesLiveContext *);
void InfoServicesDrawNativeMeeting(const InfoServicesLiveContext *);
void InfoServicesDrawNativeCrops(const InfoServicesLiveContext *);
void InfoServicesDrawOracle(const InfoServicesLiveContext *);
void InfoServicesDrawTemple(const InfoServicesLiveContext *,int32_t god);
void InfoServicesDrawFestivalSquare(const InfoServicesLiveContext *);

/* Shared whole performer-school algorithm; no new Native owner. */
void InfoServicesDrawPerformerSchool(const InfoServicesLiveContext *,int32_t group);
