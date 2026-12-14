#pragma once

#include "ui/BuildingInfoServicesLive.h"
#include "ui/BuildingInfoIndustryLive.h"
#include "military/ShipwrightDemand.h"
#include "map/RoadAccess.h"
#include "monuments/ProgressReports.h"
#include "monuments/BaseProgress.h"
#include "monuments/Definitions.h"
#include "monuments/Stages.h"
#include "building/KingdomAccess.h"
#include "building/SphinxQueries.h"
#include "ui/TokenExpansion.h"

typedef struct InfoMonumentPlayerRecord {
    uint8_t reserved0000[0x2a88];
    int32_t stockpiled[36];             /* EA42F8, DWORD zero tests */
    uint8_t reserved2b18[0x433a-0x2b18];
    int16_t sphinxStage;               /* EA5BAA, signed WORD */
    uint8_t reserved433c[0x473c-0x433c];
    int32_t monumentBuildings[3];      /* EA5FAC, DWORD IDs */
    uint8_t reserved4748[0x48f0-0x4748];
    int32_t available[36];              /* EA6160, signed DWORD */
    uint8_t reserved4980[0x49d8-0x4980];
} InfoMonumentPlayerRecord;
typedef struct InfoMonumentTextResources {
    int32_t second,first; /* actual EADB30/EADB34 */
} InfoMonumentTextResources;
typedef struct InfoScriptedMonumentReport {
    int32_t stage,stonemasons,stonemasonsWaiting,laborers,carpenters;
    int32_t material,percent,materialTotal;
} InfoScriptedMonumentReport;
typedef struct InfoLibraryProgress {
    int32_t stage,reserved[6],stonemasons,stonemasonsWaiting,laborers,carpenters;
} InfoLibraryProgress;
typedef struct InfoLibraryStock { int32_t material,percent,materialTotal; } InfoLibraryStock;
typedef struct InfoLibraryReport {
    InfoLibraryProgress progress;
    InfoLibraryStock stock;
} InfoLibraryReport;
typedef struct InfoAbuSimbelReport { int32_t stage,reserved[2],percent; } InfoAbuSimbelReport;
typedef struct InfoMausoleumReport {
    int32_t status,partsAtStage0,missingSubtiles,partsBelowStage2,stonemasons;
    int32_t stonemasonsWaiting,laborers,material,percent,materialTotal,carpenters,blocksLeft;
} InfoMausoleumReport;

typedef struct InfoMonumentsLiveContext {
    const StorageInfoDrawContext *drawing;
    const InfoServicesLiveContext *services;
    const InfoIndustryLiveContext *industry;
    RoadAccessContext *roadAccess;
    const int32_t *mapSweepCountdown; /* 0x0078D7B0 */
    const InfoMonumentPlayerRecord *players; /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *currentPlayer; /* 0x00EAAC28, shared with services/industry */
    PyramidSummaryContext *pyramid;
    ComplexProgressContext *complex;
    BaseMonumentProgress *libraryProgress;
    BuildingAccessContext *kingdomAccess;
    const MonumentDefinition *definitions; /* 0x005D19C8, 16 bytes */
    const int16_t *goalDefinitionIds; /* 0x00784DE0 */
    const int32_t *buildingCountTotal,*buildingCountActive; /* 0x00705AF0/0x0070573C */
    const int32_t *floodState; /* 0x00D386D4, values 1/2/3 mean running */
    /* Native land-citizen routing table advanced by the grid origin cell count
     * (spec binds it); one signed byte per cell, indexed x+228*y. */
    const int8_t *landCitizen;
    const int16_t *tileBuildingIds;
    const SphinxAssignment *sphinxAssignments; /* actual16B stage/type/pointer/reserved rows */
    const SphinxWorkSpot *sphinxPercentSpots; /* same actual16B rows, first8B view */
    const MonumentWorkAssignment *sunTempleSpots,*librarySpots,*abuSimbelSpots;
    const MonumentWorkAssignment *caesareumSpots,*lighthouseSpots;
    const MonumentWorkAssignment *smallObeliskSpots; /* 0x00586B08, 10 rows */
    const MonumentWorkAssignment *largeObeliskSpots; /* 0x0058FE48, 18 rows */
    /* Immutable projection of each real16B obelisk row's type/assignment,
     * retaining pointers into the same actual mutable assignment records. */
    const ObeliskWorkSpot *smallObeliskCounts,*largeObeliskCounts;
    InfoMonumentTextResources *textResources; /* 0x00EADB30 */
    const PyramidProgressReport *pyramidReport; /* 0x00EADC48, 112 bytes */
    const int32_t *sunTempleReport; /* 0x00EADC10, 14 DWORDs */
    const InfoLibraryReport *libraryReport; /* 0x00EADBD8, 56 bytes */
    const InfoScriptedMonumentReport *caesareumReport,*lighthouseReport; /* 0x00EADBA8/0x00EADB88 */
    const InfoAbuSimbelReport *abuSimbelReport; /* 0x00EADBC8, 16 bytes */
    const InfoMausoleumReport *mausoleumReport; /* 0x00EADB58, 48 bytes */
    const int32_t *tombReport; /* 0x00EADB38, 8 DWORD view */
    const int32_t *victoryStored,*victoryRequired; /* genuine545FB0/4EA930 resource arrays */
    const TokenExpansionEntry *tokenEntries;
    const TokenExpansionOperations *tokenOperations;
    int32_t *drawYAccum; /* 0x00E20774; aliases shared text drawing.cursorY */
} InfoMonumentsLiveContext;

void InfoMonumentsDrawBullfightSchool(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawFort(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawMudGatehouse(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawBrickGatehouse(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawClayGatehouse(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawRoadblock(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawMudTower(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawBrickTower(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawClayTower(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawMilitaryAcademy(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawRecruiter(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawFigFarm(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawPomegranateFarm(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawChickpeaFarm(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawWoodCutter(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawPapyrusMaker(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawLampMaker(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawPaintMaker(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawChariotMaker(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawBrickworks(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawJeweler(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawPotter(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawShipwright(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawDock(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawFishingWharf(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawTransportWharf(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawWarshipWharf(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawFerry(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawPyramid(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawSphinx(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawObelisk(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawSunTemple(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawGreatLibrary(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawAbuSimbel(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawCaesareum(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawLighthouse(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawRoyalTomb(const InfoMonumentsLiveContext *);
void InfoMonumentsDrawMausoleum(const InfoMonumentsLiveContext *);

/* Complete five necessary leaves. All observed Native consumers test AL;
 * unused upper EAX/address bits are not exposed as invented C arguments. */
uint8_t InfoMonumentsGuildServes(const InfoMonumentsLiveContext *,int32_t guild,int32_t definition);
uint8_t InfoMonumentsNeedsResource(const InfoMonumentsLiveContext *,int32_t building,int32_t resource);
uint8_t InfoMonumentsPyramidMaterialBlocked(const InfoMonumentsLiveContext *,int32_t definition,const PyramidProgressReport *,int32_t building);
uint8_t InfoMonumentsHasRampWork(const InfoMonumentsLiveContext *,int32_t building);
uint8_t InfoMonumentsObeliskHasFreeSpot(const InfoMonumentsLiveContext *,int32_t walkerType,int32_t building);
