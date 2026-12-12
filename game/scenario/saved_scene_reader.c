#include "pharaoh/scenario/saved_scene_reader.h"
#include "pharaoh/core/pk_explode_data.h"
#include "pharaoh/events/event_manager_init.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/ui/message_actions.h"

#include <string.h>

/* Complete C translation of Pharaoh.exe 0x004D0D40: a 44-byte city message
   of a file before version 0x88 becomes the 48-byte record. The native
   builds it on the stack, whose last two bytes it never writes; they are
   zero here. A record past the stored count is cleared. */
typedef struct PharaohLegacyMenuMessageRecord {
    uint32_t first;
    int16_t kind;
    uint16_t second;          /* widened to a DWORD */
    int16_t message;
    int16_t sequence;
    uint8_t read;
    uint8_t source;
    int16_t template_id;
    uint8_t payload[28];      /* the first 28 payload bytes of today's record */
} PharaohLegacyMenuMessageRecord;

_Static_assert(sizeof(PharaohLegacyMenuMessageRecord) == 44 &&
    sizeof(PharaohMenuMessageRecord) == 48 &&
    offsetof(PharaohMenuMessageRecord, template_id) == 0x10,
    "city message records keep the native layouts");

void pharaoh_city_message_upgrade_record(void *record, int32_t existed)
{
    if ((uint8_t)existed == 0) {
        memset(record, 0, sizeof(PharaohMenuMessageRecord));
        return;
    }
    PharaohLegacyMenuMessageRecord old;
    PharaohMenuMessageRecord message;
    memcpy(&old, record, sizeof old);
    memset(&message, 0, sizeof message);
    message.first = old.first;
    message.second = old.second; /* zero-extended */
    message.kind = old.kind;
    message.message = old.message;
    message.sequence = old.sequence;
    message.read = old.read;
    message.source = old.source;
    message.template_id = old.template_id;
    memcpy(message.reserved_12, old.payload, sizeof old.payload);
    memcpy(record, &message, sizeof message);
}

static void upgrade_event_construct(void *context, void *element)
{
    (void)context;
    (void)pharaoh_editor_event_initialize(element);
}
static void upgrade_event_destroy(void *context, void *element) /* 0x0051F780 */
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
typedef struct PharaohLegacyScenarioEventObject {
    int32_t count;
    uint8_t events[150][0x68];  /* each the first 0x68 bytes of today's event */
    int32_t selected_event;
    int32_t list_scroll;
    uint8_t earthquake_due;
    uint8_t month_flag;
    uint8_t reserved_3cfe[0x0e];
} PharaohLegacyScenarioEventObject;

/* The native stack buffer: the manager, then unwritten bytes and the probe
   return address in its last DWORD. */
typedef union PharaohEventManagerBuffer {
    uint8_t bytes[0x48c4];
    struct {
        PharaohScenarioEventObject object;
        uint8_t unwritten[0x48c4 - sizeof(PharaohScenarioEventObject) - sizeof(uint32_t)];
        uint32_t probe_return;
    } stack;
} PharaohEventManagerBuffer;

_Static_assert(sizeof(PharaohLegacyScenarioEventObject) == 0x3d0c &&
    offsetof(PharaohLegacyScenarioEventObject, selected_event) == 0x3cf4 &&
    offsetof(PharaohScenarioEvent, parent_item) == 0x66 &&
    offsetof(PharaohScenarioEvent, parent_amount) == 0x68 &&
    sizeof(PharaohEventManagerBuffer) == 0x48c4,
    "event manager records keep the native layouts");

void pharaoh_event_manager_upgrade_record(void *record, int32_t existed)
{
    static const PharaohCrtEhVectorHost host = {NULL, NULL};
    static const PharaohEventManagerInitContext init = {
        &host, upgrade_event_construct, upgrade_event_destroy, NULL};
    PharaohEventManagerBuffer manager;
    const PharaohLegacyScenarioEventObject *const old = record;
    memset(&manager, 0, sizeof manager);
    manager.stack.probe_return = 0x004d0c6au;
    (void)pharaoh_event_manager_construct(&init, manager.bytes);
    if ((uint8_t)existed != 0) {
        memcpy(manager.bytes, old, sizeof *old);
        for (int32_t i = 0; i < 150; ++i) {
            PharaohScenarioEvent *const event = &manager.stack.object.table.events[i];
            memcpy(event, old->events[i], sizeof old->events[i]);
            event->parent_amount = 0;
            event->parent_item = 0;
        }
        manager.stack.object.selected_event = old->selected_event;
        manager.stack.object.list_scroll = old->list_scroll;
        manager.stack.object.earthquake_due = old->earthquake_due;
        manager.stack.object.month_flag = old->month_flag;
        memcpy(record, manager.bytes, sizeof manager.bytes);
    } else {
        memset(record, 0, sizeof manager.bytes);
    }
    pharaoh_crt_ehvec_dtor(&host, manager.stack.object.table.events, sizeof(PharaohScenarioEvent),
        150, upgrade_event_destroy, NULL);
}

static const PharaohChunkMigrationRecord message_migrations[2] = {
    {44,1000,0x88,pharaoh_city_message_upgrade_record},{0,0,0,NULL}
};
static const PharaohChunkMigrationRecord event_migrations[2] = {
    {15628,1,0x82,pharaoh_event_manager_upgrade_record},{0,0,0,NULL}
};

/* The player index is loaded by the reader. Resolve this destination when
 * the upgrade actually executes, rather than capturing the previous player. */
static void reset_monuments(void *data)
{
    PharaohSavedSceneReader *const r = data;
    PharaohSavedGameUpgradeBindings *const b = &r->upgrades;
    int32_t *const completed = (int32_t *)(void *)((uint8_t *)
        &r->read.players[*r->read.current_player] + 0x2988);
    pharaoh_monuments_reset_runtime_fields(r->read.buildings,
        *b->pyramid_style, b->pyramid_parts, b->mastaba_parts, completed);
}

void pharaoh_saved_scene_reader_bind(PharaohSavedSceneReader *r,
    PharaohSavedSceneStorage *s, const PharaohSavedSceneReaderInputs *in)
{
    memset(r, 0, sizeof(*r));
    r->scene = s;
    r->read.operations = &r->operations;
    r->history_memory = (PharaohHistoryMemory){in->io.user_data,
        in->io.allocate, in->io.free};
    r->upgrades = (PharaohSavedGameUpgradeBindings){
        .read=&r->read, .default_resource_prices=in->default_resource_prices,
        .pyramid_style=in->pyramid_style, .pyramid_parts=in->pyramid_parts,
        .mastaba_parts=in->mastaba_parts, .histories=r->histories,
        .history_memory=&r->history_memory, .crt_random=in->random
    };
    pharaoh_saved_scene_bind_upgrades(s, &r->upgrades);
    pharaoh_saved_game_bind_upgrade_steps(&r->operations, &r->upgrades);
    r->operations.upgrade[PHARAOH_SAVE_V92_MONUMENTS] = reset_monuments;
    r->operations.upgrade_user_data[PHARAOH_SAVE_V92_MONUMENTS] = r;
    r->spots.random = in->random;
    pharaoh_saved_scene_bind_work_spots(s, &r->spots);
    pharaoh_saved_game_bind_work_spot_steps(&r->operations, &r->spots);
    const int route_heap = in->route_allocate != NULL && in->route_free != NULL;
    r->routes = (PharaohSavedRouteBindings){
        route_heap ? in->route_user_data : in->io.user_data,
        route_heap ? in->route_allocate : in->io.allocate,
        route_heap ? in->route_free : in->io.free,
        (const PharaohRouteMapObject *)(const void *)s->view.empire_objects,
        in->route_images, in->route_image_count};
    pharaoh_saved_game_bind_route_samples(&r->operations, &r->routes);
    PharaohCompressedChunkState codec = in->compressed;
    codec.explode_tables = &pharaoh_pk_explode_tables;
    codec.crc_table = pharaoh_compression_crc_table;
    pharaoh_saved_scene_bind_reader(s, &r->io, &r->read,
        message_migrations, event_migrations, &in->io, &codec);
}

void pharaoh_saved_scene_reader_close(PharaohSavedSceneReader *r)
{
    if (r->scene == NULL) return;
    for (uint32_t i=0; i<50; ++i) {
        PharaohEditorRoute *const route = &r->scene->view.routes[i];
        if (route->samples != NULL) {
            r->routes.release(r->routes.user_data, route->samples);
            route->samples = NULL;
        }
        route->capacity = 0;
        route->sample_count = 0;
    }
    for (uint32_t i=0; i<10; ++i)
        pharaoh_history_release(&r->histories[i].queue, &r->history_memory);
    memset(r, 0, sizeof(*r));
}

void pharaoh_walker_upgrade_record_v6f(void *record, int32_t existed)
{
    if ((uint8_t)existed == 0) memset(record, 0, 0x184);
}

/* Widens byte 0x63 to a word and moves the fields from 0x64 up by one. */
void pharaoh_walker_upgrade_record_v6d(void *record, int32_t existed)
{
    uint8_t *const r = record;
    if ((uint8_t)existed == 0) {
        memset(r, 0, 0x88);
        pharaoh_walker_upgrade_record_v6f(record, existed);
        return;
    }
    uint8_t walker[0x88];
    const uint16_t widened = r[0x63];
    memcpy(walker, r, sizeof walker);
    memcpy(walker + 0x64, &widened, 2);
    memcpy(walker + 0x66, r + 0x64, 11);
    memcpy(walker + 0x72, r + 0x70, 8);
    walker[0x7a] = r[0x78];
    walker[0x7b] = r[0x79];
    memcpy(walker + 0x7c, r + 0x7a, 6);
    walker[0x82] = r[0x80];
    walker[0x83] = r[0x81];
    memcpy(walker + 0x84, r + 0x84, 4);
    memcpy(r, walker, sizeof walker);
    pharaoh_walker_upgrade_record_v6f(record, existed);
}

void pharaoh_walker_upgrade_record_v6a(void *record, int32_t existed)
{
    uint8_t *const r = record;
    if ((uint8_t)existed != 0) {
        r[0x80] = 0;
        r[0x81] = 0;
        memset(r + 0x84, 0, 4);
    } else {
        memset(r, 0, 0x88);
    }
    pharaoh_walker_upgrade_record_v6d(record, existed);
}

void pharaoh_walker_upgrade_record_v66(void *record, int32_t existed)
{
    if ((uint8_t)existed == 0) memset(record, 0, 0x80);
    pharaoh_walker_upgrade_record_v6a(record, existed);
}
