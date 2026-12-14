#include "scenario/SavedSceneReader.h"
#include "core/PkExplodeData.h"
#include "events/EventManagerInit.h"
#include "events/EventQueries.h"
#include "ui/MessageActions.h"
#include "walker/RecordQueries.h"

#include <stddef.h>
#include <string.h>

/* Complete C translation of Pharaoh.exe 0x004D0D40: a 44-byte city message
   of a file before version 0x88 becomes the 48-byte record. The native
   builds it on the stack, whose last two bytes it never writes; they are
   zero here. A record past the stored count is cleared. */
typedef struct LegacyMenuMessageRecord {
    uint32_t first;
    int16_t kind;
    uint16_t second;          /* widened to a DWORD */
    int16_t message;
    int16_t sequence;
    uint8_t read;
    uint8_t source;
    int16_t templateId;
    uint8_t payload[28];      /* the first 28 payload bytes of today's record */
} LegacyMenuMessageRecord;

_Static_assert(sizeof(LegacyMenuMessageRecord) == 44 &&
    sizeof(MenuMessageRecord) == 48 &&
    offsetof(MenuMessageRecord, templateId) == 0x10,
    "city message records keep the native layouts");

void CityMessageUpgradeRecord(void *record, int32_t existed)
{
    if ((uint8_t)existed == 0) {
        memset(record, 0, sizeof(MenuMessageRecord));
        return;
    }
    LegacyMenuMessageRecord old;
    MenuMessageRecord message;
    memcpy(&old, record, sizeof old);
    memset(&message, 0, sizeof message);
    message.first = old.first;
    message.second = old.second; /* zero-extended */
    message.kind = old.kind;
    message.message = old.message;
    message.sequence = old.sequence;
    message.read = old.read;
    message.source = old.source;
    message.templateId = old.templateId;
    memcpy(message.reserved, old.payload, sizeof old.payload);
    memcpy(record, &message, sizeof message);
}

static void UpgradeEventConstruct(void *context, void *element)
{
    (void)context;
    (void)EditorEventInitialize(element);
}
static void UpgradeEventDestroy(void *context, void *element) /* 0x0051F780 */
{
    (void)context;
    (void)element;
}

/* Complete C translation of Pharaoh.exe 0x004D0C60: the 0x3D0C-byte event
   manager of a file before version 0x82 becomes the 0x48C4-byte manager. A
   constructed manager (0x0044BA20) is overlaid with the old bytes, each of
   the 150 events moves from its 0x68-byte slot to its 0x7C-byte slot with
   WORDs +0x66/+0x68 cleared, and the trailer moves from +0x3CF4. Of the
   native's unwritten stack bytes after +0x48B5, the last DWORD holds the
   return address 0x004D0C6A of its stack probe call and the one before it
   the caller's ECX saved by the probe; that and the rest are zero here. */
typedef struct LegacyScenarioEventObject {
    int32_t count;
    uint8_t events[150][0x68];  /* each the first 0x68 bytes of today's event */
    int32_t selectedEvent;
    int32_t listScroll;
    uint8_t earthquakeDue;
    uint8_t monthFlag;
    uint8_t reserved[0x0e];
} LegacyScenarioEventObject;

/* The native stack buffer: the manager, then unwritten bytes and the probe
   return address in its last DWORD. */
typedef union EventManagerBuffer {
    uint8_t bytes[0x48c4];
    struct {
        ScenarioEventObject object;
        uint8_t unwritten[0x48c4 - sizeof(ScenarioEventObject) - sizeof(uint32_t)];
        uint32_t probeReturn;
    } stack;
} EventManagerBuffer;

_Static_assert(sizeof(LegacyScenarioEventObject) == 0x3d0c &&
    offsetof(LegacyScenarioEventObject, selectedEvent) == 0x3cf4 &&
    offsetof(ScenarioEvent, parentItem) == 0x66 &&
    offsetof(ScenarioEvent, parentAmount) == 0x68 &&
    sizeof(EventManagerBuffer) == 0x48c4,
    "event manager records keep the native layouts");

void EventManagerUpgradeRecord(void *record, int32_t existed)
{
    static const CrtEhVectorHost host = {NULL, NULL};
    static const EventManagerInitContext init = {
        &host, UpgradeEventConstruct, UpgradeEventDestroy, NULL};
    EventManagerBuffer manager;
    const LegacyScenarioEventObject *const old = record;
    memset(&manager, 0, sizeof manager);
    manager.stack.probeReturn = 0x004d0c6au;
    (void)EventManagerConstruct(&init, manager.bytes);
    if ((uint8_t)existed != 0) {
        memcpy(manager.bytes, old, sizeof *old);
        for (int32_t i = 0; i < 150; ++i) {
            ScenarioEvent *const event = &manager.stack.object.table.events[i];
            memcpy(event, old->events[i], sizeof old->events[i]);
            event->parentAmount = 0;
            event->parentItem = 0;
        }
        manager.stack.object.selectedEvent = old->selectedEvent;
        manager.stack.object.listScroll = old->listScroll;
        manager.stack.object.earthquakeDue = old->earthquakeDue;
        manager.stack.object.monthFlag = old->monthFlag;
        memcpy(record, manager.bytes, sizeof manager.bytes);
    } else {
        memset(record, 0, sizeof manager.bytes);
    }
    CrtEhvecDtor(&host, manager.stack.object.table.events, sizeof(ScenarioEvent),
        150, UpgradeEventDestroy, NULL);
}

static const ChunkMigrationRecord messageMigrations[2] = {
    {44,1000,0x88,CityMessageUpgradeRecord},{0,0,0,NULL}
};
static const ChunkMigrationRecord eventMigrations[2] = {
    {15628,1,0x82,EventManagerUpgradeRecord},{0,0,0,NULL}
};

/* The player index is loaded by the reader. Resolve this destination when
 * the upgrade actually executes, rather than capturing the previous player. */
static void ResetMonuments(void *data)
{
    SavedSceneReader *const r = data;
    SavedGameUpgradeBindings *const b = &r->upgrades;
    int32_t *const completed = (int32_t *)(void *)((uint8_t *)
        &r->read.players[*r->read.currentPlayer] + 0x2988);
    MonumentsResetRuntimeFields(r->read.buildings,
        *b->pyramidStyle, b->pyramidParts, b->mastabaParts, completed);
}

void SavedSceneReaderBind(SavedSceneReader *r,
    SavedSceneStorage *s, const SavedSceneReaderInputs *in)
{
    memset(r, 0, sizeof(*r));
    r->scene = s;
    r->read.operations = &r->operations;
    r->historyMemory = (HistoryMemory){in->io.userData,
        in->io.allocate, in->io.free};
    r->upgrades = (SavedGameUpgradeBindings){
        .read=&r->read, .defaultResourcePrices=in->defaultResourcePrices,
        .pyramidStyle=in->pyramidStyle, .pyramidParts=in->pyramidParts,
        .mastabaParts=in->mastabaParts, .histories=r->histories,
        .historyMemory=&r->historyMemory, .crtRandom=in->random
    };
    SavedSceneBindUpgrades(s, &r->upgrades);
    SavedGameBindUpgradeSteps(&r->operations, &r->upgrades);
    r->operations.upgrade[SaveV92Monuments] = ResetMonuments;
    r->operations.upgradeUserData[SaveV92Monuments] = r;
    r->spots.random = in->random;
    SavedSceneBindWorkSpots(s, &r->spots);
    SavedGameBindWorkSpotSteps(&r->operations, &r->spots);
    const int routeHeap = in->routeAllocate != NULL && in->routeFree != NULL;
    r->routes = (SavedRouteBindings){
        routeHeap ? in->routeUserData : in->io.userData,
        routeHeap ? in->routeAllocate : in->io.allocate,
        routeHeap ? in->routeFree : in->io.free,
        (const RouteMapObject *)(const void *)s->view.empireObjects,
        in->routeImages, in->routeImageCount};
    SavedGameBindRouteSamples(&r->operations, &r->routes);
    CompressedChunkState codec = in->compressed;
    codec.explodeTables = &pkExplodeTables;
    codec.crcTable = compressionCrcTable;
    SavedSceneBindReader(s, &r->io, &r->read,
        messageMigrations, eventMigrations, &in->io, &codec);
}

void SavedSceneReaderClose(SavedSceneReader *r)
{
    if (r->scene == NULL) return;
    for (uint32_t i=0; i<50; ++i) {
        EditorRoute *const route = &r->scene->view.routes[i];
        if (route->samples != NULL) {
            r->routes.release(r->routes.userData, route->samples);
            route->samples = NULL;
        }
        route->capacity = 0;
        route->sampleCount = 0;
    }
    for (uint32_t i=0; i<10; ++i)
        HistoryRelease(&r->histories[i].queue, &r->historyMemory);
    memset(r, 0, sizeof(*r));
}

void WalkerUpgradeRecordV6f(void *record, int32_t existed)
{
    if ((uint8_t)existed == 0) memset(record, 0, 0x184);
}

/* The first 0x88 bytes of a walker saved before version 0x6D. The native
   upgrade's byte moves define the old positions; each field is named by the
   current walker field it moves into. */
typedef struct LegacyWalkerHeadV6C {
    uint8_t unchanged000[0x63];   /* kept in place */
    uint8_t displacedPeople;      /* 0x63: also kept; widened into 0x64 */
    uint8_t serviceBytes[2];       /* 0x64..0x6E move up by two */
    int16_t leadingWalkerId;
    uint8_t combatDelay;
    uint8_t attackTimer;
    int8_t cartOffsetX;
    int8_t cartOffsetY;
    uint8_t tradeCityId;
    uint8_t tradeLoadsHeld;
    uint8_t nameIdLow;           /* 0x6E: the low byte of nameId */
    uint8_t dropped06f;           /* not moved */
    uint8_t terrainUsage;         /* 0x70..0x77 move up by two */
    uint8_t nameIdHigh;          /* 0x71: also kept as the high byte of nameId */
    uint16_t carriedAmount;
    uint8_t isBoat;
    uint8_t heightAdjustedTicks;
    uint8_t currentHeight;
    uint8_t targetHeight;
    uint8_t carrierStockIndex;   /* 0x78..0x81 move up by two */
    uint8_t dockWaitTicks;
    uint8_t phraseBytes[3];
    uint8_t traderRecordId;
    uint8_t waitTicksNextTarget;
    uint8_t reserved;
    int16_t targetWalkerId;
    uint8_t dropped082[2];        /* not moved */
    int16_t targetedByWalkerId;         /* 0x84..0x87 stay in place */
    int16_t createdSequence;
} LegacyWalkerHeadV6C;

_Static_assert(sizeof(LegacyWalkerHeadV6C) == 0x88 &&
    offsetof(LegacyWalkerHeadV6C, displacedPeople) == 0x63 &&
    offsetof(LegacyWalkerHeadV6C, serviceBytes) == 0x64 &&
    offsetof(LegacyWalkerHeadV6C, nameIdLow) == 0x6e &&
    offsetof(LegacyWalkerHeadV6C, terrainUsage) == 0x70 &&
    offsetof(LegacyWalkerHeadV6C, carrierStockIndex) == 0x78 &&
    offsetof(LegacyWalkerHeadV6C, targetWalkerId) == 0x80 &&
    offsetof(LegacyWalkerHeadV6C, targetedByWalkerId) == 0x84 &&
    offsetof(WalkerQueryRecord, displacedPeople) == 0x64 &&
    offsetof(WalkerQueryRecord, serviceBytes) == 0x66 &&
    offsetof(WalkerQueryRecord, nameId) == 0x70 &&
    offsetof(WalkerQueryRecord, terrainUsage) == 0x72 &&
    offsetof(WalkerQueryRecord, carrierStockIndex) == 0x7a &&
    offsetof(WalkerQueryRecord, targetWalkerId) == 0x82 &&
    offsetof(WalkerQueryRecord, createdSequence) == 0x86,
    "walker version 0x6D upgrade layouts");

/* Widens the byte at 0x63 to a word and moves the fields from 0x64 up. */
void WalkerUpgradeRecordV6d(void *record, int32_t existed)
{
    if ((uint8_t)existed == 0) {
        memset(record, 0, sizeof(LegacyWalkerHeadV6C));
        WalkerUpgradeRecordV6f(record, existed);
        return;
    }
    LegacyWalkerHeadV6C old;
    WalkerQueryRecord *const w = record;
    memcpy(&old, record, sizeof old);
    w->displacedPeople = old.displacedPeople;
    w->isGhost = 0;
    memcpy(w->serviceBytes, old.serviceBytes, sizeof w->serviceBytes);
    w->leadingWalkerId = old.leadingWalkerId;
    w->combatDelay = old.combatDelay;
    w->attackTimer = old.attackTimer;
    w->cartOffsetX = old.cartOffsetX;
    w->cartOffsetY = old.cartOffsetY;
    w->tradeCityId = old.tradeCityId;
    w->tradeLoadsHeld = old.tradeLoadsHeld;
    w->nameId = (int16_t)(((uint16_t)old.nameIdHigh << 8) | old.nameIdLow);
    w->terrainUsage = old.terrainUsage;
    w->reserved9 = old.nameIdHigh;
    w->carriedAmount = old.carriedAmount;
    w->isBoat = old.isBoat;
    w->heightAdjustedTicks = old.heightAdjustedTicks;
    w->currentHeight = old.currentHeight;
    w->targetHeight = old.targetHeight;
    w->carrierStockIndex = old.carrierStockIndex;
    w->dockWaitTicks = old.dockWaitTicks;
    memcpy(w->phraseBytes, old.phraseBytes, sizeof w->phraseBytes);
    w->traderRecordId = old.traderRecordId;
    w->waitTicksNextTarget = old.waitTicksNextTarget;
    w->reserved11 = old.reserved;
    w->targetWalkerId = old.targetWalkerId;
    w->targetedByWalkerId = old.targetedByWalkerId;
    w->createdSequence = old.createdSequence;
    WalkerUpgradeRecordV6f(record, existed);
}

/* Clears the target fields of a pre-0x6A walker in the pre-0x6D layout. */
void WalkerUpgradeRecordV6a(void *record, int32_t existed)
{
    LegacyWalkerHeadV6C *const r = record;
    if ((uint8_t)existed != 0) {
        r->targetWalkerId = 0;
        r->targetedByWalkerId = 0;
        r->createdSequence = 0;
    } else {
        memset(r, 0, sizeof *r);
    }
    WalkerUpgradeRecordV6d(record, existed);
}

void WalkerUpgradeRecordV66(void *record, int32_t existed)
{
    /* A pre-0x66 walker head ends where the 0x6A target fields begin. */
    if ((uint8_t)existed == 0)
        memset(record, 0, offsetof(LegacyWalkerHeadV6C, targetWalkerId));
    WalkerUpgradeRecordV6a(record, existed);
}
