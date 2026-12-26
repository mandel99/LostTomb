#pragma once

#include <stdint.h>

#include "platform/WindowsStartupHost.h"
#include "scenario/MissionScene.h"
#include "platform/WindowsCityMessages.h"
#include "scenario/TutorialComplete.h"
#include "map/FerryRouting.h"
#include "scenario/TutorialMessages.h"
#include "building/ConstructionCommit.h"
#include "ui/AdvisorInitialize.h"
#include "monuments/RoyalTombImages.h"
#include "walker/Sound.h"

/* Host binding of the city simulation tick (0x00451C50) and day tick
   (0x00452370) to a loaded mission scene. Saved globals are resolved into
   the scene's chunks; runtime-only globals are owned here. Steps whose clean
   owners are not bound yet are skipped and reported by the masks below. */
typedef struct WindowsSimulation WindowsSimulation;

WindowsSimulation *WindowsSimulationCreate(WindowsStartupHost *host,
    MissionScene *scene);
/* Connect the city message channel (needs the mission media/directory
 * contexts); steps that post messages stay unbound until this succeeds. */
int32_t WindowsSimulationBindMessages(WindowsSimulation *simulation,
    FileMediaRootContext *media, const FileDirectoryResetContext *directory,
    RichTextState *richText);
/* Farm growth (0x00488350) redraws farm tiles through the mission renderer. */
struct FarmTileDrawContext;
void WindowsSimulationBindFarmDraw(WindowsSimulation *simulation,
    const struct FarmTileDrawContext *draw);
void WindowsSimulationDestroy(WindowsSimulation *simulation);

/* One native simulation tick 0x004D7090: random and animation counters, undo timer,
   city phase 0x00451C50 (the day tick after 50), floods, walkers and outcome. */
void WindowsSimulationTick(WindowsSimulation *simulation);
/* Diagnostics: step STEP (0..9) of the tick 0x004D7090 alone; 0 if unknown. */
int32_t WindowsSimulationTickStep(WindowsSimulation *simulation, int32_t step);

/* Bit n set: TickStep / DayTickStep n was reached but is not
   bound to its clean owner yet. */
uint64_t WindowsSimulationUnboundTickSteps(const WindowsSimulation *simulation);
uint64_t WindowsSimulationUnboundDaySteps(const WindowsSimulation *simulation);
/* Bit 0 armies, 1 gods, 2 god effect, 3 sound close, 4 invasion,
   5 walker action, 6 monument animation, 7 ratings, 8 autosave, 9 message,
   10 tutorial flag, 11 mission outcome, 12 earthquake, 13 farm warning:
   callbacks reached without a bound owner. */
uint32_t WindowsSimulationUnboundCallbacks(const WindowsSimulation *simulation);
/* Saved tick, day, month and year (0x0078D7CC/C4/C0/BC). */
void WindowsSimulationDate(const WindowsSimulation *simulation, int32_t out[4]);
/* Diagnostics: post city message MESSAGE as CityMessagePost (0x004E0CF0).
   Returns 0 without a simulation or a bound message channel. */
/* Diagnostics: flood state, floodplain flag and FloodManagerGetFloodQuality (0x004BD590). */
void WindowsSimulationDiagnosticFlood(const WindowsSimulation *simulation, int32_t out[3]);
/* Diagnostics: log each frame time the ticks give to srand (lockstep runs). */
void WindowsSimulationDiagnosticClockLog(WindowsSimulation *simulation, uint8_t on);
int32_t WindowsSimulationDiagnosticMessage(WindowsSimulation *simulation,
    int32_t message, uint32_t argument0, uint32_t argument1, uint8_t forcePopup);

/* Read-only owners shared with the city ingame dispatcher. NULL when there is no
   simulation; the message queue is NULL until WindowsSimulationBindMessages
   succeeds. The tutorial completion context and the undo commit are initialized
   by the simulation's bind step, so they are non-NULL whenever a simulation exists. */
/* The random tile sound of the city frame (0x004D6F73, 0x0053ACF0). */
void WindowsSimulationAmbientFrame(WindowsSimulation *simulation,
    CityPixelHit *mouseHit);
/* The ferry landing map context (0x0047CBD0 and the crossing scans), NULL until bound. */
FerryMapContext *WindowsSimulationFerryMap(WindowsSimulation *simulation);
const TutorialCompletionContext *WindowsSimulationTutorialCompletion(
    const WindowsSimulation *simulation);
const TutorialMissionMessagesContext *WindowsSimulationTutorialMessages(
    const WindowsSimulation *simulation);
/* The walker sound context 0x0053C7B0 plays from, or NULL without a simulation. */
const WalkerSoundContext *WindowsSimulationWalkerSound(
    const WindowsSimulation *simulation);
const CityMessageQueueContext *WindowsSimulationMessageQueue(
    const WindowsSimulation *simulation);
/* The ten live 0x1C-byte shipwright queue slots at 0x009783C0. */
void *WindowsSimulationShipQueues(WindowsSimulation *simulation);
/* Live Native78D7BC owner used by the sidebar problem locator. */
const int32_t *WindowsSimulationCurrentYear(
    const WindowsSimulation *simulation);
/* 0x00F53FD0: set by tick phases 3 and 30, consumed by the sidebar minimap. */
int32_t *WindowsSimulationMinimapDirty(WindowsSimulation *simulation);
/* 0x00BC968C: set when the last construction may be undone. */
int32_t *WindowsSimulationUndoReady(WindowsSimulation *simulation);
/* 0x0044BB90 without creating: the next invasion event after `previous`
   (search flag 0x0078A634 and current index kept by the simulation). */
ScenarioEvent *WindowsSimulationNextInvasion(
    WindowsSimulation *simulation, const ScenarioEvent *previous);
/* The city warning poster 0x004E2970 the saved-game write 0x004D4E20 ends on. */
CityWarningContext *WindowsSimulationCityWarnings(
    WindowsSimulation *simulation);
WindowsCityMessages *WindowsSimulationCityMessages(
    WindowsSimulation *simulation);
/* The map rotation 0x00409EB0 (rotate buttons) over the live scene, or NULL
   before the scene, map leaf and messages are bound. */
struct CityRotationContext *WindowsSimulationCityRotation(
    WindowsSimulation *simulation);
/* Renew the copies of the map size and the highest walker 0x00BCD5F0 after
   another city was read into the scene. */
void WindowsSimulationMapReady(WindowsSimulation *simulation);
/* Cells the saved-game load 0x004D5100 needs: the music flag 0x00F55B94
   and the repair-queue owner the undo link pass rebuilds. */
int32_t *WindowsSimulationSoundPlaying(
    WindowsSimulation *simulation);
BuildingAllocationContext *WindowsSimulationBuildingAllocation(
    WindowsSimulation *simulation);

/* Runtime-only cells and owners the construction host shares with the simulation. */
typedef struct WindowsSimulationConstruction {
    uint32_t *placementCost;                 /* 0x00BC9728 */
    uint32_t *undoCursor; int32_t *undoTicks, *undoReady; /* 0x00BC9684/88/8C */
    int32_t *undoTool;                       /* 0x00BC9690 */
    uint32_t *placedCount;                   /* 0x00BC971C */
    uint32_t *tileRows, *tileColumns;       /* 0x00BC9738/0x00BC973C */
    int32_t *rawOrientation, *adjustedOrientation; /* 0x00BC96D8/0x00BC96DC */
    uint32_t *routeStart, *routeHead, *routeTail, *routeCalls; /* 0x00EAE004/00C/008, 0x00EADFD4 */
    uint8_t *routeMarks;                     /* 0x00EAE010 */
    uint32_t *rotation;                       /* 0x00BC9714 */
    int32_t *dockCount;                      /* 0x00BCB9B0 */
    uint32_t *distanceX, *distanceY;        /* 0x00D3B4FC/0x00D3B4F8, the one distance pair */
    const RouteTilePlacementContext *roads;
    const DisplacedPopulationContext *displaced;
    const DockAccessContext *dockAccess;
    FerryQueueRecord *ferryQueues;    /* 0x00EAAF68 */
    uint8_t *invasionSearchFlag;            /* 0x0078A634 */
    int32_t *currentEventIndex;             /* 0x005D9A40 */
    const int16_t *scenarioStartYear;
    const int32_t *year, *month;
    uint8_t *events;                          /* event manager: count, then records */
    const struct FarmTileDrawContext **farmDraw; /* bound by the runtime */
} WindowsSimulationConstruction;
void WindowsSimulationBindConstruction(WindowsSimulation *simulation,
    WindowsSimulationConstruction *out);
/* The one native distance pair 0x00D3B4FC/0x00D3B4F8; NULL without a simulation. */
void WindowsSimulationDistanceCells(WindowsSimulation *simulation,
    int32_t **x, int32_t **y);
/* The player cells the city input owns: the construction tool 0x006059E8 the
   mission outcome clears, and the selected ship cells 0x00D05700..0x00D0570C
   the ship figures read. NULL cells keep the simulation's own zeros. */
struct WindowsUnitSelectionCells;
void WindowsSimulationBindPlayerCells(WindowsSimulation *simulation,
    int32_t *constructionTool, const struct WindowsUnitSelectionCells *units);
int32_t WindowsSimulationWageBonus(WindowsSimulation *simulation);
/* Native 0x0046EC70 for the current player. */
void WindowsSimulationKingdomExplanation(WindowsSimulation *simulation);
int32_t *WindowsSimulationObeliskState(WindowsSimulation *simulation);
const ConstructionCommitContext *WindowsSimulationUndoCommit(
    const WindowsSimulation *simulation);
/* The undo context whose temple complex creation 0x004C3420 the loader uses. */
struct CityUndoLiveContext *WindowsSimulationUndoLive(
    WindowsSimulation *simulation);
/* Sidebar undo 0x00406010 -> 0x00485230: state, grids, maintenance,
   pyramid and capture members from the construction owner; NULL unbinds
   them. The remaining members are the simulation cells. */
void WindowsSimulationBindUndoBackups(WindowsSimulation *simulation,
    const struct CityUndoLiveContext *backups);

/* Fills every member of the 0x0040A160 context from the live simulation; returns 0 if a member has no owner. */
/* Native 0x004E9890 and 0x004550E0 for the entertainment advisor page. */
void WindowsSimulationUpdateGodMood(WindowsSimulation *simulation, int32_t advance);
void WindowsSimulationCalculateCulture(WindowsSimulation *simulation);
/* Native 0x00446610 (military advisor); -1 while unbound. */
int32_t WindowsSimulationInvasionRunning(WindowsSimulation *simulation);
/* Fill the shared pools of the legion order owners (0x004B6C20 and the other
   NativeOrders.h commands): formations, walkers, slot links, the citizen route
   search with its water line and the warnings. The caller binds the UI cells
   (command lock, button parameter, selected formation, redraws). */
struct NativeLegionOrderContext;
/* The year-start autosave 0x004D4E20 ("last.sav") of the day tick writes
   through the mission's saved-game writer. */
/* The city ambient stream (channel 2) of the game frame 0x004D6F9F: the
   selector 0x0053B960 on the city windows, closed elsewhere. */
void WindowsSimulationAmbientStream(WindowsSimulation *simulation,
    uint8_t window, const uint32_t scores[12], const uint32_t *total);
/* The tomb overlay refresh 0x00547A60 over the four royal tombs' image
   contexts; NULL while the tomb images are unbound. */
const struct CityOverlayRefreshContext *WindowsSimulationTombOverlay(
    WindowsSimulation *simulation);
/* Binds the monuments an earlier mission keeps (0x00418BF0) to this city. */
void WindowsSimulationBindMissionRecords(WindowsSimulation *simulation);
void WindowsSimulationBindAutosave(WindowsSimulation *simulation,
    int32_t (*save)(void *user, const char *file), void *user);
int32_t WindowsSimulationBindLegionOrders(WindowsSimulation *simulation,
    struct NativeLegionOrderContext *out);
/* The shipwright order queues 0x009783B0 the dock assignment 0x004A45D0
   reads; NULL before the repair queue is allocated. */
struct ShipwrightOrderRecord;
const struct ShipwrightOrderRecord *WindowsSimulationShipwrightOrders(
    WindowsSimulation *simulation);
int32_t WindowsSimulationBindAdvisors(WindowsSimulation *simulation, AdvisorInitializeContext *out);

struct LuxuryGoodsContext;
/* Luxury goods context (0x004B0A40 inputs) of the current player. */
int32_t WindowsSimulationBindLuxury(WindowsSimulation *simulation,
    struct LuxuryGoodsContext *context);

struct MessageTokenContext;
/* Invasion-running inputs (0x00446610) for advisor pages; 0 while unbound. */
int32_t WindowsSimulationBindInvasionTokens(WindowsSimulation *simulation,
    struct MessageTokenContext *context);

/* The four map-load steps the custom map load 0x004DE600 runs with the
   simulation's own owners: 0x004BBC10 (flood walkers), 0x004BB3F0 (herds),
   0x0046D480 (native settlements) and 0x004860D0 (vegetation). distanceX/y
   are the scratch cells 0x00D3B4FC/0x00D3B4F8 the construction unit holds.
   Returns 0, and runs nothing, while an owner of the step is unbound. */
typedef struct WindowsSimulationMapLoadCells {
    uint32_t *distanceX, *distanceY;
} WindowsSimulationMapLoadCells;
int32_t WindowsSimulationMapLoadStep(WindowsSimulation *simulation,
    uint32_t nativeAddress, const WindowsSimulationMapLoadCells *cells);
/* 0x004BBD40, which 0x004DE820 runs for a custom map outside the editor:
   the river walkers at 0x00784B74/0x00784B84 and, when generate is set, the
   entry walkers at (x, y). 0 while an owner is unbound. */
/* The cells of the new-game setup 0x00540A10 this simulation owns. */
typedef struct WindowsSimulationNewGameCellsContext {
    uint8_t *outcome;              /* 0x00E38DD9 */
    uint8_t *populationFailure;   /* 0x00EA17FC */
    uint8_t *forceWin;            /* 0x00E38DD8 */
    int32_t *highestWalker;       /* 0x00BCD5F0 */
    uint8_t *invasionSearchFlag; /* 0x0078A634 */
    int32_t *currentEventIndex;  /* 0x005D9A40 */
    /* 0x0078D5C8, 0x0078D5CC, 0x0078D5DC and 0x0078D5E0: the four of the
       ten DWORDs 0x0046A080 clears that the tick-47 counters own. */
    uint32_t *maintenanceCounters[4];
} WindowsSimulationNewGameCellsContext;
void WindowsSimulationNewGameCells(WindowsSimulation *simulation,
    WindowsSimulationNewGameCellsContext *out);
/* The editor paint 0x00478440 over the simulation's owners: the building
   tiles 0x0047C480, the building delete 0x0046AC10, the animal terrain rule
   0x004EC410 and the desirability rings of the fertility refresh 0x00488E90.
   Each returns 0 while its owner is not bound. */
struct DesirabilityRingContext;
int32_t WindowsSimulationEditorClearBuilding(WindowsSimulation *simulation,
    int32_t building,int32_t x,int32_t y);
int32_t WindowsSimulationEditorDeleteBuilding(WindowsSimulation *simulation,
    int32_t building);
int32_t WindowsSimulationEditorAnimalTerrain(WindowsSimulation *simulation,
    uint32_t terrain,int8_t wide,uint32_t *allowed);
const struct DesirabilityRingContext *WindowsSimulationDesirabilityRings(
    WindowsSimulation *simulation);
/* The terrain kind rules of 0x004EC410 (animal rows 0x005E4C24/0x005E4CB4,
   climate, predator and the editor DWORD), as the map validation reads them.
   NULL until the herd owners are bound. */
struct EditorTerrainKindContext;
const struct EditorTerrainKindContext *WindowsSimulationEditorTerrainKinds(
    WindowsSimulation *simulation);
int32_t WindowsSimulationSetRiverEntry(WindowsSimulation *simulation,
    int32_t x, int32_t y, int32_t generate);
/* The walker creation owner 0x004B4800 over the live city, for the editor's
   reserved walkers 0x004BB090; NULL until every member is bound. */
struct WalkerCreateContext *WindowsSimulationWalkerCreate(
    WindowsSimulation *simulation);
/* The god-effect dispatcher 0x004C47A0 over the live city; 0 when one of its
   inputs has no host owner. */
int WindowsSimulationGodEffect(WindowsSimulation *simulation,
    int32_t god, int32_t forced);
/* The operations of the event cheats 0x0041CA80..0x0041CCB0 over the live
   city; 0 when the scene has no view. */
struct CheatEventOperations;
int WindowsSimulationCheatOperations(WindowsSimulation *simulation,
    struct CheatEventOperations *operations);
/* Ancient Astronauts 0x0041CC80; 0 when the god-effect inputs are unbound. */
int WindowsSimulationAncientAstronauts(WindowsSimulation *simulation);
/* The cheats mockattack1 0x00446530 (which 1) and mockattack2 0x004465A0
   (which 2) over the invasion launch 0x00446A30; 0 when it is not hosted. */
int WindowsSimulationMockAttack(WindowsSimulation *simulation, int which);
/* Hippo Stomp 0x0041CD00 at the hovered tile 0x00BCA2C8/0x00BCA2CC; 0 when
   the herd owners are unbound. */
int WindowsSimulationHippoStomp(WindowsSimulation *simulation,
    const uint8_t *window, const int32_t *tileX, const int32_t *tileY);

/* Storage for one royal tomb image binding: small, medium, large or grand tomb. */
typedef struct WindowsTombImages {
    MonumentImageContext images;
    RoyalTombImageContext query;
    MapRockVariantContext rock;
} WindowsTombImages;
/* The advisor host owns the tomb objects' idle state (+0x54); the simulation
   binds the tomb image receivers 0x006F9320/0x006F5648/0x006DE9E0/0x006E9188
   through this binder. */
typedef int (*WindowsTombImageBinder)(void *data, int32_t kind, WindowsTombImages *out);
void WindowsSimulationSetTombImages(WindowsSimulation *simulation,
    WindowsTombImageBinder binder, void *data);

/* 0x0044E890 for the gift buttons 0x0044EE30/0x0044EEA0/0x0044EEF0. */
struct ScenarioEvent;
void WindowsSimulationProcessGift(WindowsSimulation *simulation,
    struct ScenarioEvent *event);
