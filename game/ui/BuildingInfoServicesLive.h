#pragma once

#include "ui/BuildingInfoDrawLive.h"
#include "scenario/PlayerRecord.h"


typedef struct InfoServicesLiveContext {
    const StorageInfoDrawContext *drawing;
    const CityRecord *players;
    const uint32_t *currentPlayer; /* actual 0x00EAAC28 */
    const int32_t *month;           /* 0x0078D7C0 */
    const int32_t *religionImages;  /* 0x00F55C5C */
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
