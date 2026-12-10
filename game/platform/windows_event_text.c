#include "pharaoh/platform/windows_event_text.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/platform/windows_crt_runtime.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/runtime/exit_and_format_wrappers.h"
#include "pharaoh/runtime/locale_case_live.h"
#include "pharaoh/runtime/lowio_read_live.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/scenario/saved_scene_storage.h"
#include "pharaoh/ui/city_message_text.h"
#include "pharaoh/ui/event_text_format.h"
#include "pharaoh/ui/message_actions.h"
#include "pharaoh/ui/message_tokens.h"
#include "pharaoh/ui/monument_tokens.h"
#include "pharaoh/ui/monument_names.h"
#include "pharaoh/ui/building_info_init_bindings.h"
#include "pharaoh/ui/building_info_monuments_live.h"

/* One static object, as the native 0x00784F20 with its token rows. */
struct PharaohWindowsEventText {
    PharaohQuotedSettings phrases;           /* 0x00784F20 */
    PharaohTextPointerTable table;           /* its 0x004CBDB0 view */
    PharaohTokenExpansionOperations operations;
    PharaohCrtLocaleCaseContext locale;      /* 0x00562370/0x0056B240 */
    PharaohCrtFileStream stream;
    PharaohWindowsStartupHost *host;
    const PharaohSavedSceneStorage *saved;
    const PharaohCityMessageScenarioReset *records;
    PharaohMessageTokenContext message;
    char title[128];                         /* 0x00785424 */
    char amount[8], request_amount[8];       /* 0x0078541C 0x00785414 */
    char time_allotted[8], travel_time[8];   /* 0x0078540C 0x00785404 */
    char time_until_attack[8];               /* 0x007853FC */
    char reason[200];                        /* 0x00785334 */
    PharaohWindowsEventMonumentCells monument_cells;
    PharaohMonumentTokenContext monument;
    char percent[100], courses[100];         /* courses: 0x00785320 */
    char monument_phrases[PHARAOH_MONUMENT_BUFFER_COUNT][100]; /* 0x00784F38.. by 0x64 */
    int32_t state;                           /* 0 unbuilt, 1 built, -1 failed */
    uint32_t reported;
};

static PharaohWindowsEventText event_text;
static const uint32_t c_locale = 0; /* 0x0126648C: the game never sets a locale */
static const int32_t c_width = 1;   /* 0x00604E64 */

static void report(PharaohWindowsEventText *t, uint32_t bit, const char *line)
{
    if ((t->reported & bit) != 0) return;
    t->reported |= bit;
    pharaoh_windows_diagnostic_log(line);
}

/* ---- 0x00561A0A/0x00561CA1/0x00561994 over the host CRT descriptors ---- */

/* fopen(path, "rb"): the stream buffer is not observable by 0x004CBA60,
   which takes the length from the descriptor and reads the file once. */
static PharaohCrtFileStream *stream_open(void *user, const char *path,
    const char *mode)
{
    PharaohWindowsEventText *const t = user;
    (void)mode;
    const uint32_t fd = pharaoh_crt_open_default_sharing(
        pharaoh_windows_crt_runtime_open_shared, path, 0x8000u /* _O_BINARY */, 0);
    if (fd == UINT32_MAX) return NULL;
    memset(&t->stream, 0, sizeof t->stream);
    t->stream.descriptor = fd;
    return &t->stream;
}

static uint32_t stream_read(void *user, void *out, uint32_t size, uint32_t count,
    PharaohCrtFileStream *f)
{
    PharaohWindowsEventText *const t = user;
    const uint32_t total = size * count;
    uint32_t done = 0;
    while (done < total) {
        const int32_t got = pharaoh_crt_read_descriptor_live(&t->host->crt.read,
            f->descriptor, (uint8_t *)out + done, total - done);
        if (got <= 0) break;
        done += (uint32_t)got;
    }
    return size != 0 ? done / size : 0;
}

static int32_t stream_close(void *user, PharaohCrtFileStream *f)
{
    PharaohWindowsEventText *const t = user;
    return pharaoh_crt_close_descriptor(&t->host->crt.lowio, f->descriptor);
}

static int32_t compare_case(void *user, const char *left, const char *right)
{
    const PharaohWindowsEventText *const t = user;
    return pharaoh_crt_compare_case_insensitive(&t->locale,
        (const uint8_t *)left, (const uint8_t *)right);
}

static int32_t compare_n(void *user, const char *left, const char *right,
    size_t count)
{
    const PharaohWindowsEventText *const t = user;
    return pharaoh_crt_compare_case_insensitive_n(&t->locale,
        (const uint8_t *)left, (const uint8_t *)right, (uint32_t)count);
}

/* ---- message token cells ---------------------------------------------- */

/* 0x004CC110: the selection leaves its text in the current cell E20768. */
static const char *lookup_text(void *user, int32_t group, int32_t entry)
{
    PharaohWindowsEventText *const t = user;
    pharaoh_text_select(&t->host->text_selection, group, entry);
    return t->host->text_selection.current;
}

static void format_nested(void *user, int32_t id, char *out, size_t capacity,
    bool use_alternate)
{
    PharaohWindowsEventText *const t = user;
    (void)use_alternate; /* the context cell 0x007854A4 carries it */
    pharaoh_event_text_format(&t->table, pharaoh_windows_event_text_tokens(),
        &t->operations, id, out, (int32_t)capacity);
}

static const void *native_cell(const PharaohWindowsEventText *t, uint32_t address,
    uint32_t bytes)
{
    return pharaoh_saved_scene_native_address(t->saved, address, bytes);
}

/* Refreshes the cells every token reads before it runs. Returns 0 when a
   cell is unbound; the token then expands to nothing. */
static int refresh(PharaohWindowsEventText *t)
{
    const int32_t *const title = native_cell(t, 0x00784f0cu, 4);
    const int32_t *const pharaoh_name = native_cell(t, 0x00784f08u, 4);
    const int16_t *const enemy = native_cell(t, 0x007848fcu, 2);
    const int32_t *const rank = native_cell(t, 0x00ea5cbcu, 4);
    const void *const cities = native_cell(t, 0x0077de00u, 4);
    PharaohMessageTokenContext *const c = &t->message;
    if (title == NULL || pharaoh_name == NULL || enemy == NULL || rank == NULL ||
            cities == NULL || t->records == NULL || t->records->messages == NULL ||
            t->records->shown_index == NULL) {
        report(t, 1u, "LostTomb: event message token cells unbound "
            "(784F0C/784F08/7848FC/EA5CBC/77DE00 or shown message)\n");
        return 0;
    }
    c->message = (const PharaohMessageRecord *)(const void *)
        ((const uint8_t *)(const void *)&t->records->messages[*t->records->shown_index] + 16);
    c->cities = cities;
    c->player_name = t->host->settings.player_name; /* E38E74 */
    c->player_rank = *rank;
    c->player_title_id = *title;
    c->pharaoh_name_id = *pharaoh_name;
    c->enemy_type = *enemy;
    c->classical_city_names = t->host->settings.classical_names != 0; /* E39088 */
    return 1;
}

#define MESSAGE_TOKEN(name, call)                                             \
    static const char *name(void *user, const PharaohTokenExpansionEntry *e) \
    {                                                                         \
        PharaohWindowsEventText *const t = user;                              \
        (void)e;                                                              \
        if (!refresh(t)) return NULL;                                         \
        return call(&t->message);                                             \
    }
MESSAGE_TOKEN(token_greeting, pharaoh_message_token_player_rank)          /* 0x00447800 */
MESSAGE_TOKEN(token_city_name, pharaoh_message_token_city_name)           /* 0x00447890 */
MESSAGE_TOKEN(token_amount, pharaoh_message_token_amount)                 /* 0x00447910 */
MESSAGE_TOKEN(token_item, pharaoh_message_token_resource_name)            /* 0x00447A30 */
MESSAGE_TOKEN(token_time_allotted, pharaoh_message_token_time_allotted)   /* 0x00447A80 */
MESSAGE_TOKEN(token_travel_time, pharaoh_message_token_travel_time)       /* 0x00447AB0 */
MESSAGE_TOKEN(token_time_until_attack, pharaoh_message_token_time_until_attack) /* 0x00447AE0 */
MESSAGE_TOKEN(token_reason_phrase, pharaoh_message_token_reason_phrase)   /* 0x00447B10 */
MESSAGE_TOKEN(token_pharaoh_name, pharaoh_message_token_pharaoh_name)     /* 0x00447B50 */
MESSAGE_TOKEN(token_amount_granted, pharaoh_message_token_request_amount) /* 0x004479B0 */
MESSAGE_TOKEN(token_foreign_army, pharaoh_message_token_foreign_army)     /* 0x00447B80 */
MESSAGE_TOKEN(token_god, pharaoh_message_token_god)                       /* 0x00447BB0 */
#undef MESSAGE_TOKEN

/* 0x00447840 saves the current text cell E20768 around its selection. */
static const char *token_player_name(void *user, const PharaohTokenExpansionEntry *e)
{
    PharaohWindowsEventText *const t = user;
    (void)e;
    if (!refresh(t)) return NULL;
    const char *const saved_current = t->host->text_selection.current;
    const char *const result = pharaoh_message_token_player_name(&t->message);
    if (t->message.player_title_id != 0)
        t->host->text_selection.current = saved_current;
    return result;
}

/* ---- monument token cells ---------------------------------------------- */

static int32_t dword_at(const void *base, size_t offset)
{
    int32_t v;
    memcpy(&v, (const uint8_t *)base + offset, sizeof v);
    return v;
}

static const char *monument_name(void *user, int32_t building)
{
    const PharaohWindowsEventText *const t = user;
    return pharaoh_monument_name(t->monument_cells.names, building); /* 0x00510DC0 */
}

static const char *monument_resource_name(void *user, int32_t resource)
{
    const PharaohWindowsEventText *const t = user;
    return pharaoh_monument_resource_name(t->monument_cells.names, resource); /* 0x00510F90 */
}

/* Copies the report cells the monument tokens read from their live owners. */
static int refresh_monument(PharaohWindowsEventText *t)
{
    const PharaohWindowsEventMonumentCells *const m = &t->monument_cells;
    PharaohMonumentTokenContext *const c = &t->monument;
    if (m->reports == NULL || m->text_resources == NULL || m->building_id == NULL ||
            m->names == NULL) {
        report(t, 2u, "LostTomb: event monument tokens 0x00447C20..0x00448270 unbound "
            "(monument report cells EADB30..EADD6C)\n");
        return 0;
    }
    const PharaohBuildingInfoInitReports *const r = m->reports;
    const int32_t id = *m->building_id;                             /* EADD6C */
    const uint8_t *const b = (const uint8_t *)(const void *)&m->names->buildings[id];
    const uint8_t *const player = m->names->players +
        (size_t)*m->names->current_player * 0x49d8u;
    int16_t word;
    c->building_id = id;
    memcpy(&word, b + 0x10, sizeof word);
    c->building_type = word;
    memcpy(&word, player + 0x433a, sizeof word);                    /* EA5BAA */
    c->sphinx_stage = word;
    c->obelisk_progress = b[0x55];                                  /* 799A2D */
    c->resources.first = m->text_resources->first;                  /* EADB34 */
    c->resources.second = m->text_resources->second;                /* EADB30 */
    c->pyramid = (PharaohPyramidProgress){
        .height = dword_at(&r->pyramid, 0x04),                      /* EADC4C */
        .frontier_main = dword_at(&r->pyramid, 0x18),               /* EADC60 */
        .frontier_casing = dword_at(&r->pyramid, 0x1c),             /* EADC64 */
        .main_remaining = dword_at(&r->pyramid, 0x20),              /* EADC68 */
        .casing_remaining = dword_at(&r->pyramid, 0x24),            /* EADC6C */
        .main_total = dword_at(&r->pyramid, 0x28),                  /* EADC70 */
        .casing_total = dword_at(&r->pyramid, 0x2c),                /* EADC74 */
        .percent = dword_at(&r->pyramid, 0x34)};                    /* EADC7C */
    c->caesareum = (PharaohScriptedMonumentProgress){r->caesareum[5], r->caesareum[6], 0};
    c->lighthouse = (PharaohScriptedMonumentProgress){r->lighthouse[5], r->lighthouse[6], 0};
    c->mausoleum = (PharaohScriptedMonumentProgress){r->mausoleum[7], r->mausoleum[8],
        r->mausoleum[9]};                                           /* EADB74/78/7C */
    c->library = (PharaohMonumentStockProgress){r->library[11], r->library[12], 0};
    c->abu_simbel_percent = r->abu_simbel[3];                       /* EADBD4 */
    c->sun_temple_material = r->sun_temple[11];                     /* EADC3C */
    c->sun_temple_percent = r->sun_temple[12];                      /* EADC40 */
    c->sun_temple_material_total = r->sun_temple[13];               /* EADC44 */
    c->tomb_percent = r->royal_tomb[5];                             /* EADB4C */
    return 1;
}

#define MONUMENT_TOKEN(name, call)                                            \
    static const char *name(void *user, const PharaohTokenExpansionEntry *e) \
    {                                                                         \
        PharaohWindowsEventText *const t = user;                              \
        (void)e;                                                              \
        if (!refresh_monument(t)) return NULL;                                \
        return call(&t->monument);                                            \
    }
MONUMENT_TOKEN(token_monument_name, pharaoh_monument_token_name)               /* 0x00447C20 */
MONUMENT_TOKEN(token_percent, pharaoh_monument_token_percent_complete)         /* 0x00447C30 */
MONUMENT_TOKEN(token_courses, pharaoh_monument_token_courses_complete)         /* 0x00447D60 */
MONUMENT_TOKEN(token_needed_current_main, pharaoh_monument_token_needed_current_main)
MONUMENT_TOKEN(token_needed_current_secondary, pharaoh_monument_token_needed_current_secondary)
MONUMENT_TOKEN(token_needed_remainder_main, pharaoh_monument_token_needed_remainder_main)
MONUMENT_TOKEN(token_needed_remainder_secondary, pharaoh_monument_token_needed_remainder_secondary)
MONUMENT_TOKEN(token_loads_current_main, pharaoh_monument_token_loads_current_main)
MONUMENT_TOKEN(token_loads_current_secondary, pharaoh_monument_token_loads_current_secondary)
MONUMENT_TOKEN(token_loads_remainder_main, pharaoh_monument_token_loads_remainder_main)
MONUMENT_TOKEN(token_loads_remainder_secondary, pharaoh_monument_token_loads_remainder_secondary)
MONUMENT_TOKEN(token_total_main, pharaoh_monument_token_total_main)            /* 0x004481B0 */
MONUMENT_TOKEN(token_total_secondary, pharaoh_monument_token_total_secondary)  /* 0x00448270 */
#undef MONUMENT_TOKEN

void pharaoh_windows_event_text_bind_monuments(PharaohWindowsEventText *text,
    const PharaohWindowsEventMonumentCells *cells)
{
    if (text == NULL || cells == NULL) return;
    text->monument_cells = *cells;
}

/* 0x005D2EC8, in native row order; the native id column is the row index. */
static const PharaohTokenExpansionEntry tokens[27] = {
    {"greeting", token_greeting}, {"player_name", token_player_name},
    {"city_name", token_city_name}, {"amount", token_amount},
    {"item", token_item}, {"time_allotted", token_time_allotted},
    {"travel_time", token_travel_time}, {"time_until_attack", token_time_until_attack},
    {"reason_phrase", token_reason_phrase}, {"pharaoh_name", token_pharaoh_name},
    {"amount_granted", token_amount_granted}, {"a_foreign_army", token_foreign_army},
    {"god", token_god}, {"monument_name", token_monument_name},
    {"percent_complete", token_percent}, {"number_courses_complete", token_courses},
    {"quantity_needed_current_course_main", token_needed_current_main},
    {"quantity_needed_current_course_secondary", token_needed_current_secondary},
    {"quantity_needed_remainder_main", token_needed_remainder_main},
    {"quantity_needed_remainder_secondary", token_needed_remainder_secondary},
    {"number_loads_current_course_main", token_loads_current_main},
    {"number_loads_current_course_secondary", token_loads_current_secondary},
    {"number_loads_remainder_main", token_loads_remainder_main},
    {"number_loads_remainder_secondary", token_loads_remainder_secondary},
    {"quantity_total_main", token_total_main}, {"quantity_total_secondary", token_total_secondary},
    {NULL, NULL}};

const PharaohTokenExpansionEntry *pharaoh_windows_event_text_tokens(void)
{
    return tokens;
}

PharaohWindowsEventText *pharaoh_windows_event_text_bind(
    PharaohWindowsStartupHost *host, const PharaohSavedSceneStorage *saved,
    const PharaohCityMessageScenarioReset *records)
{
    PharaohWindowsEventText *const t = &event_text;
    if (host == NULL || saved == NULL || records == NULL ||
            host->crt.process_heap == NULL) return NULL;
    t->host = host;
    t->saved = saved;
    t->records = records;
    if (t->state == 0) {
        t->locale = (PharaohCrtLocaleCaseContext){.locale = &c_locale,
            .width = &c_width};
        const PharaohQuotedSettingsContext load = {.heap = &host->crt.heap,
            .lowio = &host->crt.lowio, .user = t, .open = stream_open,
            .read = stream_read, .close = stream_close, .compare_case = compare_case};
        (void)pharaoh_quoted_settings_construct_live(&load, &t->phrases,
            "EVENTMSG.TXT", pharaoh_event_phrase_keys); /* 0x004482F0 */
        t->table = (PharaohTextPointerTable){
            .entries = (const char *const *)t->phrases.values,
            .count = t->phrases.values != NULL ? t->phrases.count : 0};
        t->operations = (PharaohTokenExpansionOperations){.user_data = t,
            .compare_n = compare_n};
        t->message = (PharaohMessageTokenContext){.lookup_text = lookup_text,
            .format_event_text = format_nested, .user_data = t,
            .player_title_format = "%s %s", /* 0x005D9A10 */
            .title_buffer = {t->title, sizeof t->title},
            .amount_buffer = {t->amount, sizeof t->amount},
            .request_amount_buffer = {t->request_amount, sizeof t->request_amount},
            .time_allotted_buffer = {t->time_allotted, sizeof t->time_allotted},
            .travel_time_buffer = {t->travel_time, sizeof t->travel_time},
            .time_until_attack_buffer = {t->time_until_attack, sizeof t->time_until_attack},
            .reason_phrase_buffer = {t->reason, sizeof t->reason}};
        t->monument = (PharaohMonumentTokenContext){.lookup_text = lookup_text,
            .monument_name = monument_name, .resource_name = monument_resource_name,
            .user_data = t, .percent_buffer = {t->percent, sizeof t->percent},
            .courses_buffer = {t->courses, sizeof t->courses}};
        for (int32_t i = 0; i < PHARAOH_MONUMENT_BUFFER_COUNT; ++i)
            t->monument.phrase_buffers[i] = (PharaohTextBuffer){t->monument_phrases[i], sizeof t->monument_phrases[i]};
        t->state = t->table.count > 0 ? 1 : -1;
        if (t->state < 0)
            pharaoh_windows_diagnostic_log("LostTomb: EVENTMSG.TXT phrase table 0x00784F20 "
                "could not be built\n");
    }
    return t->state > 0 ? t : NULL;
}

void pharaoh_windows_event_text_format(PharaohWindowsEventText *text, int32_t id,
    char *out, int32_t size)
{
    if (text == NULL) {
        if (out != NULL && size > 0) out[0] = 0;
        return;
    }
    pharaoh_event_text_format(&text->table, tokens, &text->operations, id, out, size);
}

const PharaohTextPointerTable *pharaoh_windows_event_text_table(
    const PharaohWindowsEventText *text)
{
    return &text->table;
}

const PharaohTokenExpansionOperations *pharaoh_windows_event_text_operations(
    const PharaohWindowsEventText *text)
{
    return &text->operations;
}
