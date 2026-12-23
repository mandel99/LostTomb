#pragma once

#include "building/TypeQueries.h"
#include "commerce/StorageQueries.h"
#include "military/LegionOrders.h"
#include "ui/ButtonLayout.h"
#include "ui/GenericButtonFocus.h"
#include "ui/ImageButtonInput.h"
#include "runtime/BuildingSoundFiles.h"

/* soundChannels points at the roam channel of BuildingSoundBank 0; one bank per type. */
#define BuildingSoundStride ((int32_t)(sizeof(BuildingSoundBank) / sizeof(int32_t)))
#include "ui/StorageOrderForeground.h"
#include "walker/RecordQueries.h"
#include "military/FormationRecord.h"

/* BuildingInfoLiveState.mode: the info panel's view. The native panel
   init 0x004F7E50 sets 1 for a terrain tile and 2 for a building, its walker
   selection sets 4 for a legion, 5 for a warship and 6 for a transport, and
   the background draw 0x004F8E60 dispatches on it (0 draws no info). */
typedef enum BuildingInfoMode {
    BuildingInfoModeNone = 0,
    BuildingInfoModeTerrain = 1,
    BuildingInfoModeBuilding = 2,
    BuildingInfoModeLegion = 4,
    BuildingInfoModeWarship = 5,
    BuildingInfoModeTransport = 6
} BuildingInfoMode;

/* BuildingInfoLiveState.terrainKind, the terrain view's subject.
   The terrain panel titles it with Pharaoh_Text.eng group 70 entry
   kind + 10 and describes it with entry kind + 36 (water uses 39); the
   tile classification of 0x004F7E50 returns these from the terrain bits. */
typedef enum TerrainInfoKind {
    TerrainInfoNothing = 0,
    TerrainInfoWoodland = 1,
    TerrainInfoRocks = 2,
    TerrainInfoWater = 3,
    TerrainInfoTrees = 4,
    TerrainInfoEarthquake = 5,       /* "Cracks in the land" */
    TerrainInfoRoad = 6,
    TerrainInfoIrrigationDitch = 7,
    TerrainInfoRubble = 8,
    TerrainInfoMudWall = 9,
    TerrainInfoEmptyLand = 10,
    TerrainInfoBridge = 11,
    TerrainInfoGardens = 12,
    TerrainInfoPlaza = 13,
    TerrainInfoToCapital = 14,
    TerrainInfoToKingdom = 15,
    TerrainInfoOreRock = 16,
    TerrainInfoNormalRock = 17,
    TerrainInfoSpecialRock = 18,
    TerrainInfoFloodPlain = 19,
    TerrainInfoSubmergedFloodPlain = 20,
    TerrainInfoMarshland = 21,
    TerrainInfoSandDunes = 22,
    TerrainInfoBrickWall = 23,
    TerrainInfoWall = 24,
    TerrainInfoMeadow = 25,
    TerrainInfoCliffs = 26
} TerrainInfoKind;

/* Actual EADCB8 state, including the shared advisor, walker and terrain views. */
typedef struct BuildingInfoLiveState {
    int32_t storageState,reserved,ordersShown;
    int32_t warshipId,transportId,formationId,hasAcademy;
    int32_t worstDesirabilityBuilding;
    union { int32_t worstDesirabilityScore,walkerIndex; }; /* EADCD8 */
    int32_t walkerPhrase,walkerPortrait;
    union { int32_t selectedWalkerIndex,walkerListOffset; }; /* EADCE4 */
    uint32_t advisorButtons[15];
    int32_t walkerIds[7],walkerCount,detailsShown,selection,terrainKind;
    int32_t mode,helpId;
    struct {
        int32_t roadAccess,workerPercentage,canal,groundwater,rubbleType;
    } details;
    int32_t buildingId,reserved2[2],tileY,tileX,gridOffset;
    int32_t heightBlocks,widthBlocks,y,x,firstDraw;
} BuildingInfoLiveState;

enum BuildingInfoLiveRow {
    InfoRowHouse, InfoRowGranary,
    InfoRowBazaar, InfoRowStorage,
    InfoRowBack, InfoRowStorageBack,
    InfoRowPolicies, InfoRowWalkers,
    InfoRowPhrase, InfoRowLegion,
    InfoRowLegionReturn, InfoRowTransport,
    InfoRowWarship, InfoRowFestival,
    InfoRowSalary, InfoRowCount
};
typedef struct BuildingInfoLiveButtonRow {
    GenericButton *buttons;
    const MenuRect *rectangles;
} BuildingInfoLiveButtonRow;

typedef struct BuildingInfoLiveImageRow {
    ImageButtonRecord *buttons;
    int16_t trailingTrigger;
} BuildingInfoLiveImageRow;

/* Bind these boundaries to the complete canonical drawing providers, never
 * replacement artwork or no-op handlers. Coordinates retain native UI origins.
 * The image-input callbacks retain the actual trailing record trigger. */
typedef struct BuildingInfoLiveOperations {
    void *userData;
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,
        int32_t,int32_t,int32_t); /* 0x004D63D0 */
    void (*text)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,
        int32_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,
        int32_t,int32_t,int32_t,int32_t); /* 0x004D6250 */
    void (*outerPanel)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00536820 */
    void (*innerPanel)(void *,int32_t,int32_t,int32_t,int32_t,
        int32_t,int32_t); /* 0x004D65B0 */
    void (*image)(void *,int32_t,int32_t,int32_t); /* 0x0053E590 */
    void (*arrowDraw)(void *,int32_t,int32_t,SquareButtonRecord *,int32_t); /* 0x004256A0 */
    void (*imageDraw)(void *,int32_t,int32_t,ImageButtonRecord *,int32_t); /* 0x00425730 */
    void (*cityBackground)(void *); /* 0x004DDDC0 */
    void (*playSample)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x0055F0E8 */
    void (*noInfo)(void *); /* 0x004FA4A0, full provider required */
    void (*terrain)(void *); /* 0x004FA530 */
    void (*legion)(void *,int32_t); /* 0x005101B0 */
    void (*transport)(void *,int32_t); /* 0x0050F320 */
    void (*warship)(void *,int32_t); /* 0x0050FCA0 */
    void (*legionForeground)(void *,int32_t); /* 0x00510B00 */
    void (*mansionForeground)(void *); /* 0x00503E10 */
    void (*palaceForeground)(void *); /* 0x00504630 */
    void (*temple)(void *,int32_t); /* 0x00505560 */
    void (*quarry)(void *,int32_t); /* 0x00508E00 */
    /* Relocated native per-type draw catalogue. Required for a dispatched type;
     * NULL entries are only valid for native default/no-draw cases. */
    void (*const *buildingBackground)(void *);
    void (*bazaar)(void *); /* 0x00500A40 */
    void (*granary)(void *); /* 0x005014A0 */
    void (*storageYard)(void *); /* 0x00501FD0 */
    void (*advisorInput)(void *); /* 0x00515C60 */
    void (*festivalInput)(void *); /* 0x00516020 */
    int32_t (*storageScrollbar)(void *); /* 0x0040D1B0 */
    void (*legionOrder)(void *); /* 0x00406720 */
} BuildingInfoLiveOperations;

typedef struct BuildingInfoLiveContext {
    BuildingInfoLiveState *window; /* 0x00EADCB8 */
    BuildingRecord *buildings; /* 0x007999D8, stride 264 */
    WalkerRecord *walkers; /* 0x00BCD5F8, stride 388 */
    FormationRecord *formations; /* 0x00BCB9C8, stride 144 */
    BuildingStorageRecord *storage; /* 0x007900B8, stride 196 */
    const int32_t *foodCount,*foods,*resourceCount,*resources; /* 0x00F53DD8/DC/E6C/E70 */
    const int32_t *displayMode; /* 0x00E38E68 */
    int32_t *focusPrimary,*focusSecondary,*focusBuilding; /* 0x007056C8/C4/B8 */
    uint8_t *currentWindow,*redrawRequested; /* 0x00E38DDA/CA */
    const uint8_t *rightReleased; /* 0x00E38DF8 */
    int32_t *buttonParameter,*textWidth; /* 0x00D3B198, 0x00E20778 */
    const int32_t *resourceImages,*panelButtonImages; /* 0x00F571FC, 0x00F56494 */
    const int32_t *fontBlack,*fontGreen,*fontWhite,*fontRed,*fontTitle; /* 0x00F56F8C/94/9C/A4/B4 */
    const uint8_t *tutorialFlags; /* 0x006FDC88 */
    BuildingInfoLiveImageRow *tutorialButtons;
    BuildingInfoLiveImageRow helpClose;
    ImageButtonRecord *limitButtons; /* 0x005C81F8, actual60 counted records */
    int16_t limitTrailingTrigger;
    SquareButtonRecord *scrollUp; /* 0x005C5B60 */
    SquareButtonRecord *scrollDown; /* 0x005C5B48 */
    SquareButtonInputState *squareInput;
    ImageButtonInputState *imageInput;
    ButtonHitState *imageFocus;
    GenericButtonInputState *genericInput;
    GenericButtonFocusState *genericFocus;
    ButtonLayoutState *buttonLayout;
    const ButtonLayoutOperations *buttonLayoutOperations;
    BuildingInfoLiveButtonRow rows[InfoRowCount];
    const uint8_t *phraseCounts;
    const int32_t *soundChannels; /* 0x00F5467C */
    const uint8_t *soundEnabled; /* 0x00E38E63 */
    const int32_t *soundVolume; /* 0x00E38EC4 */
    const BuildingInfoLiveOperations *operations;
} BuildingInfoLiveContext;

typedef void (*BuildingInfoLiveProgress)(void *,int32_t);
typedef struct BuildingInfoLiveInitOperations {
    void *userData;
    void (*resetWarning)(void *); /* 0x004E2AB0 */
    void (*rebuildResources)(void *); /* 0x005596D0 */
    int32_t (*pyramidFromComplex)(void *,int32_t); /* 0x004F5D90 */
    int32_t (*buildingMain)(void *,int32_t); /* 0x00475B50 */
    int32_t (*percentage)(void *,int32_t,int32_t); /* 0x004CDE60 */
    int32_t (*anyLegionWithSoldiers)(void *); /* 0x004B7590 */
    void (*houseWorstDesirability)(void *); /* 0x0050F0F0 */
    void (*houseEvolveText)(void *,int32_t); /* 0x00454190 */
    int32_t (*road)(void *,int32_t,int32_t,int32_t); /* 0x00480180 */
    int32_t (*granaryRoad)(void *,int32_t,int32_t); /* 0x004806A0 */
    int32_t (*nearbyRoad)(void *,int32_t,int32_t); /* 0x004802C0 */
    int32_t (*templeRoad)(void *,int32_t,int32_t,int32_t); /* 0x00480460 */
    void (*walkerMessage)(void *,int32_t); /* 0x0053C100 */
    void (*advisorButtons)(void *,uint32_t[15]); /* 0x00515130 */
    /* pyramid,sun,library,AbuSimbel,Caesareum,lighthouse,mausoleum,4 tombs */
    BuildingInfoLiveProgress progress[11]; /* 0x004F1310, 0x00542AD0, 0x0040D940, 0x00401540, 0x00417050, 0x004E6710, 0x004DF040, 0x00545740, 0x00558BE0, 0x00555E80, 0x0054F470 */
} BuildingInfoLiveInitOperations;

typedef struct BuildingInfoLiveInitContext {
    BuildingInfoLiveContext *ui;
    const BuildingModelRecord *models; /* 0x00705EA4, actual stride40 */
    const int32_t *editorActive; /* 0x00605A3C */
    const int32_t *pendingWarningCount; /* 0x00E950D8 */
    const int32_t *cursorTileX; /* 0x00BCA2C8 */
    const int32_t *cursorTileY; /* 0x00BCA2CC */
    const int32_t *gridStart; /* 0x00BCA2D8 */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    const int16_t *walkerIds; /* 0x00B350DC */
    const uint8_t *rubbleTypes; /* 0x00A9010C */
    const uint8_t *canals; /* 0x00AE8E7C */
    const uint8_t *bitfields; /* 0x00B285CC */
    const uint8_t *sprites; /* 0x00ADC36C, native BYTE grid */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *entryFlag; /* 0x00BC96C4 */
    const int32_t *exitFlag; /* 0x00BC96C0 */
    const int32_t *neighbours; /* 0x005F76C4 */
    const int32_t *sentryRequest; /* 0x00BCB9AC */
    const int32_t *displayHeight; /* 0x00E38DAC */
    const int32_t *mouseY; /* 0x00E38E30 */
    const int32_t *panelPositionMode; /* 0x00F53F78 */
    const BuildingInfoLiveInitOperations *operations;
} BuildingInfoLiveInitContext;

/* Children must be genuine canonical providers. The general dispatchers need
 * the selected panel and command branches bound; storage order routes use the
 * complete functions below. Unbound branches are not a supported host domain. */
int32_t BuildingInfoLiveInitialize(const BuildingInfoLiveInitContext *);
int32_t BuildingInfoLiveHeightClass(const BuildingInfoLiveInitContext *);
void BuildingInfoLiveDrawBackground(BuildingInfoLiveContext *);
void BuildingInfoLiveDrawForeground(BuildingInfoLiveContext *);
void BuildingInfoLiveHandleInput(BuildingInfoLiveContext *);
/* Native 0x00406300: the resource row is the button parameter. */
void BuildingInfoLiveToggleResource(BuildingInfoLiveContext *);
void BuildingInfoLiveDrawBazaarOrders(BuildingInfoLiveContext *);
void BuildingInfoLiveDrawGranaryOrders(BuildingInfoLiveContext *);
void BuildingInfoLiveDrawStorageOrders(BuildingInfoLiveContext *);
void BuildingInfoLiveDrawBazaarOrdersForeground(BuildingInfoLiveContext *);
void BuildingInfoLiveDrawGranaryOrdersForeground(BuildingInfoLiveContext *);
void BuildingInfoLiveDrawStorageOrdersForeground(BuildingInfoLiveContext *);
void BuildingInfoLiveDrawStorageScrollThumb(BuildingInfoLiveContext *);
