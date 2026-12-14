#include "platform/WindowsEventText.h"

#include <stddef.h>
#include <string.h>

#include "platform/WindowsCrtRuntime.h"
#include "platform/WindowsGameInput.h"
#include "platform/WindowsStartupHost.h"
#include "runtime/CrtLowio.h"
#include "runtime/ExitAndFormatWrappers.h"
#include "runtime/LocaleCaseLive.h"
#include "runtime/LowioReadLive.h"
#include "scenario/PlayerRecord.h"
#include "scenario/SavedSceneNative.h"
#include "scenario/SavedSceneStorage.h"
#include "ui/CityMessageText.h"
#include "ui/EventTextFormat.h"
#include "ui/MessageActions.h"
#include "ui/MessageTokens.h"
#include "ui/MonumentTokens.h"
#include "ui/MonumentNames.h"
#include "ui/BuildingInfoInitBindings.h"
#include "ui/BuildingInfoMonumentsLive.h"

/* One static object, as the native 0x00784F20 with its token rows. */
struct WindowsEventText {
    QuotedSettings phrases;           /* 0x00784F20 */
    TextPointerTable table;           /* its 0x004CBDB0 view */
    TokenExpansionOperations operations;
    CrtLocaleCaseContext locale;      /* 0x00562370/0x0056B240 */
    CrtFileStream stream;
    WindowsStartupHost *host;
    const SavedSceneStorage *saved;
    const CityMessageScenarioReset *records;
    MessageTokenContext message;
    char title[128];                         /* 0x00785424 */
    char amount[8], requestAmount[8];       /* 0x0078541C 0x00785414 */
    char timeAllotted[8], travelTime[8];   /* 0x0078540C 0x00785404 */
    char timeUntilAttack[8];               /* 0x007853FC */
    char reason[200];                        /* 0x00785334 */
    WindowsEventMonumentCells monumentCells;
    MonumentTokenContext monument;
    char percent[100], courses[100];         /* courses: 0x00785320 */
    char monumentPhrases[MonumentBufferCount][100]; /* 0x00784F38.. by 0x64 */
    int32_t state;                           /* 0 unbuilt, 1 built, -1 failed */
    uint32_t reported;
};

static WindowsEventText eventText;
static const uint32_t cLocale = 0; /* 0x0126648C: the game never sets a locale */
static const int32_t cWidth = 1;   /* 0x00604E64 */

static void Report(WindowsEventText *t, uint32_t bit, const char *line)
{
    if ((t->reported & bit) != 0) return;
    t->reported |= bit;
    WindowsDiagnosticLog(line);
}

/* ---- 0x00561A0A/0x00561CA1/0x00561994 over the host CRT descriptors ---- */

/* fopen(path, "rb"): the stream buffer is not observable by 0x004CBA60,
   which takes the length from the descriptor and reads the file once. */
static CrtFileStream *StreamOpen(void *user, const char *path,
    const char *mode)
{
    WindowsEventText *const t = user;
    (void)mode;
    const uint32_t fd = CrtOpenDefaultSharing(
        WindowsCrtRuntimeOpenShared, path, 0x8000u /* _O_BINARY */, 0);
    if (fd == UINT32_MAX) return NULL;
    memset(&t->stream, 0, sizeof t->stream);
    t->stream.descriptor = fd;
    return &t->stream;
}

static uint32_t StreamRead(void *user, void *out, uint32_t size, uint32_t count,
    CrtFileStream *f)
{
    WindowsEventText *const t = user;
    const uint32_t total = size * count;
    uint32_t done = 0;
    while (done < total) {
        const int32_t got = CrtReadDescriptorLive(&t->host->crt.read,
            f->descriptor, (uint8_t *)out + done, total - done);
        if (got <= 0) break;
        done += (uint32_t)got;
    }
    return size != 0 ? done / size : 0;
}

static int32_t StreamClose(void *user, CrtFileStream *f)
{
    WindowsEventText *const t = user;
    return CrtCloseDescriptor(&t->host->crt.lowio, f->descriptor);
}

static int32_t CompareCase(void *user, const char *left, const char *right)
{
    const WindowsEventText *const t = user;
    return CrtCompareCaseInsensitive(&t->locale,
        (const uint8_t *)left, (const uint8_t *)right);
}

static int32_t CompareN(void *user, const char *left, const char *right,
    size_t count)
{
    const WindowsEventText *const t = user;
    return CrtCompareCaseInsensitiveN(&t->locale,
        (const uint8_t *)left, (const uint8_t *)right, (uint32_t)count);
}

/* ---- message token cells ---------------------------------------------- */

/* 0x004CC110: the selection leaves its text in the current cell E20768. */
static const char *LookupText(void *user, int32_t group, int32_t entry)
{
    WindowsEventText *const t = user;
    TextSelect(&t->host->textSelection, group, entry);
    return t->host->textSelection.current;
}

static void FormatNested(void *user, int32_t id, char *out, size_t capacity,
    bool useAlternate)
{
    WindowsEventText *const t = user;
    (void)useAlternate; /* the context cell 0x007854A4 carries it */
    EventTextFormat(&t->table, WindowsEventTextTokens(),
        &t->operations, id, out, (int32_t)capacity);
}

static const void *NativeCell(const WindowsEventText *t, uint32_t address,
    uint32_t bytes)
{
    return SavedSceneNativeAddress(t->saved, address, bytes);
}

/* Refreshes the cells every token reads before it runs. Returns 0 when a
   cell is unbound; the token then expands to nothing. */
static int Refresh(WindowsEventText *t)
{
    const int32_t *const title = NativeCell(t, 0x00784f0cu, 4);
    const int32_t *const name = NativeCell(t, 0x00784f08u, 4);
    const int16_t *const enemy = NativeCell(t, 0x007848fcu, 2);
    const int32_t *const rank = NativeCell(t, 0x00ea5cbcu, 4);
    const void *const cities = NativeCell(t, 0x0077de00u, 4);
    MessageTokenContext *const c = &t->message;
    if (title == NULL || name == NULL || enemy == NULL || rank == NULL ||
            cities == NULL || t->records == NULL || t->records->messages == NULL ||
            t->records->shownIndex == NULL) {
        Report(t, 1u, "LostTomb: event message token cells unbound "
            "(784F0C/784F08/7848FC/EA5CBC/77DE00 or shown message)\n");
        return 0;
    }
    c->message = (const MessageRecord *)(const void *)
        ((const uint8_t *)(const void *)&t->records->messages[*t->records->shownIndex] + 16);
    c->cities = cities;
    c->playerName = t->host->settings.playerName; /* E38E74 */
    c->playerRank = *rank;
    c->playerTitleId = *title;
    c->nameId = *name;
    c->enemyType = *enemy;
    c->classicalCityNames = t->host->settings.classicalNames != 0; /* E39088 */
    return 1;
}

#define MESSAGE_TOKEN(name, call)                                             \
    static const char *name(void *user, const TokenExpansionEntry *e) \
    {                                                                         \
        WindowsEventText *const t = user;                              \
        (void)e;                                                              \
        if (!Refresh(t)) return NULL;                                         \
        return call(&t->message);                                             \
    }
MESSAGE_TOKEN(tokenGreeting, MessageTokenPlayerRank)          /* 0x00447800 */
MESSAGE_TOKEN(tokenCityName, MessageTokenCityName)           /* 0x00447890 */
MESSAGE_TOKEN(tokenAmount, MessageTokenAmount)                 /* 0x00447910 */
MESSAGE_TOKEN(tokenItem, MessageTokenResourceName)            /* 0x00447A30 */
MESSAGE_TOKEN(tokenTimeAllotted, MessageTokenTimeAllotted)   /* 0x00447A80 */
MESSAGE_TOKEN(tokenTravelTime, MessageTokenTravelTime)       /* 0x00447AB0 */
MESSAGE_TOKEN(tokenTimeUntilAttack, MessageTokenTimeUntilAttack) /* 0x00447AE0 */
MESSAGE_TOKEN(tokenReasonPhrase, MessageTokenReasonPhrase)   /* 0x00447B10 */
MESSAGE_TOKEN(tokenPharaohName, MessageTokenPharaohName)     /* 0x00447B50 */
MESSAGE_TOKEN(tokenAmountGranted, MessageTokenRequestAmount) /* 0x004479B0 */
MESSAGE_TOKEN(tokenForeignArmy, MessageTokenForeignArmy)     /* 0x00447B80 */
MESSAGE_TOKEN(tokenGod, MessageTokenGod)                       /* 0x00447BB0 */
#undef MESSAGE_TOKEN

/* 0x00447840 saves the current text cell E20768 around its selection. */
static const char *TokenPlayerName(void *user, const TokenExpansionEntry *e)
{
    WindowsEventText *const t = user;
    (void)e;
    if (!Refresh(t)) return NULL;
    const char *const savedCurrent = t->host->textSelection.current;
    const char *const result = MessageTokenPlayerName(&t->message);
    if (t->message.playerTitleId != 0)
        t->host->textSelection.current = savedCurrent;
    return result;
}

/* ---- monument token cells ---------------------------------------------- */


static const char *HostMonumentName(void *user, int32_t building)
{
    const WindowsEventText *const t = user;
    return MonumentName(t->monumentCells.names, building); /* 0x00510DC0 */
}

static const char *HostMonumentResourceName(void *user, int32_t resource)
{
    const WindowsEventText *const t = user;
    return MonumentResourceName(t->monumentCells.names, resource); /* 0x00510F90 */
}

/* Copies the report cells the monument tokens read from their live owners. */
static int RefreshMonument(WindowsEventText *t)
{
    const WindowsEventMonumentCells *const m = &t->monumentCells;
    MonumentTokenContext *const c = &t->monument;
    if (m->reports == NULL || m->textResources == NULL || m->buildingId == NULL ||
            m->names == NULL) {
        Report(t, 2u, "LostTomb: event monument tokens 0x00447C20..0x00448270 unbound "
            "(monument report cells EADB30..EADD6C)\n");
        return 0;
    }
    const BuildingInfoInitReports *const r = m->reports;
    const int32_t id = *m->buildingId;                             /* EADD6C */
    const BuildingTypeRecord *const b = &m->names->buildings[id];
    const ScenarioPlayerRuntime *const player =
        (const ScenarioPlayerRuntime *)(const void *)m->names->players +
        *m->names->currentPlayer;
    c->buildingId = id;
    c->buildingType = b->buildingType;
    c->sphinxStage = player->sphinxStage;                         /* EA5BAA */
    c->obeliskProgress = b->pyramidWorkPhase;                    /* 799A2D */
    c->resources.first = m->textResources->first;                  /* EADB34 */
    c->resources.second = m->textResources->second;                /* EADB30 */
    c->pyramid = (PyramidProgressState){
        .height = r->pyramid.height,                                /* EADC4C */
        .frontierMain = r->pyramid.frontierMain,                   /* EADC60 */
        .frontierCasing = r->pyramid.frontierCasing,               /* EADC64 */
        .mainRemaining = r->pyramid.mainRemaining,                 /* EADC68 */
        .casingRemaining = r->pyramid.casingRemaining,             /* EADC6C */
        .mainTotal = r->pyramid.mainTotal,                         /* EADC70 */
        .casingTotal = r->pyramid.CasingTotal,                     /* EADC74 */
        .percent = r->pyramid.percent};                             /* EADC7C */
    c->caesareum = (ScriptedMonumentProgress){r->caesareum[5], r->caesareum[6], 0};
    c->lighthouse = (ScriptedMonumentProgress){r->lighthouse[5], r->lighthouse[6], 0};
    c->mausoleum = (ScriptedMonumentProgress){r->mausoleum[7], r->mausoleum[8],
        r->mausoleum[9]};                                           /* EADB74/78/7C */
    c->library = (MonumentStockProgress){r->library[11], r->library[12], 0};
    c->abuSimbelPercent = r->abuSimbel[3];                       /* EADBD4 */
    c->sunTempleMaterial = r->sunTemple[11];                     /* EADC3C */
    c->sunTemplePercent = r->sunTemple[12];                      /* EADC40 */
    c->sunTempleMaterialTotal = r->sunTemple[13];               /* EADC44 */
    c->tombPercent = r->royalTomb[5];                             /* EADB4C */
    return 1;
}

#define MONUMENT_TOKEN(name, call)                                            \
    static const char *name(void *user, const TokenExpansionEntry *e) \
    {                                                                         \
        WindowsEventText *const t = user;                              \
        (void)e;                                                              \
        if (!RefreshMonument(t)) return NULL;                                \
        return call(&t->monument);                                            \
    }
MONUMENT_TOKEN(tokenMonumentName, MonumentTokenName)               /* 0x00447C20 */
MONUMENT_TOKEN(tokenPercent, MonumentTokenPercentComplete)         /* 0x00447C30 */
MONUMENT_TOKEN(tokenCourses, MonumentTokenCoursesComplete)         /* 0x00447D60 */
MONUMENT_TOKEN(tokenNeededCurrentMain, MonumentTokenNeededCurrentMain)
MONUMENT_TOKEN(tokenNeededCurrentSecondary, MonumentTokenNeededCurrentSecondary)
MONUMENT_TOKEN(tokenNeededRemainderMain, MonumentTokenNeededRemainderMain)
MONUMENT_TOKEN(tokenNeededRemainderSecondary, MonumentTokenNeededRemainderSecondary)
MONUMENT_TOKEN(tokenLoadsCurrentMain, MonumentTokenLoadsCurrentMain)
MONUMENT_TOKEN(tokenLoadsCurrentSecondary, MonumentTokenLoadsCurrentSecondary)
MONUMENT_TOKEN(tokenLoadsRemainderMain, MonumentTokenLoadsRemainderMain)
MONUMENT_TOKEN(tokenLoadsRemainderSecondary, MonumentTokenLoadsRemainderSecondary)
MONUMENT_TOKEN(tokenTotalMain, MonumentTokenTotalMain)            /* 0x004481B0 */
MONUMENT_TOKEN(tokenTotalSecondary, MonumentTokenTotalSecondary)  /* 0x00448270 */
#undef MONUMENT_TOKEN

void WindowsEventTextBindMonuments(WindowsEventText *text,
    const WindowsEventMonumentCells *cells)
{
    if (text == NULL || cells == NULL) return;
    text->monumentCells = *cells;
}

/* 0x005D2EC8, in native row order; the native id column is the row index. */
static const TokenExpansionEntry tokens[27] = {
    {"greeting", tokenGreeting}, {"player_name", TokenPlayerName},
    {"city_name", tokenCityName}, {"amount", tokenAmount},
    {"item", tokenItem}, {"time_allotted", tokenTimeAllotted},
    {"travel_time", tokenTravelTime}, {"time_until_attack", tokenTimeUntilAttack},
    {"reason_phrase", tokenReasonPhrase}, {"pharaoh_name", tokenPharaohName},
    {"amount_granted", tokenAmountGranted}, {"a_foreign_army", tokenForeignArmy},
    {"god", tokenGod}, {"monument_name", tokenMonumentName},
    {"percent_complete", tokenPercent}, {"number_courses_complete", tokenCourses},
    {"quantity_needed_current_course_main", tokenNeededCurrentMain},
    {"quantity_needed_current_course_secondary", tokenNeededCurrentSecondary},
    {"quantity_needed_remainder_main", tokenNeededRemainderMain},
    {"quantity_needed_remainder_secondary", tokenNeededRemainderSecondary},
    {"number_loads_current_course_main", tokenLoadsCurrentMain},
    {"number_loads_current_course_secondary", tokenLoadsCurrentSecondary},
    {"number_loads_remainder_main", tokenLoadsRemainderMain},
    {"number_loads_remainder_secondary", tokenLoadsRemainderSecondary},
    {"quantity_total_main", tokenTotalMain}, {"quantity_total_secondary", tokenTotalSecondary},
    {NULL, NULL}};

const TokenExpansionEntry *WindowsEventTextTokens(void)
{
    return tokens;
}

WindowsEventText *WindowsEventTextBind(
    WindowsStartupHost *host, const SavedSceneStorage *saved,
    const CityMessageScenarioReset *records)
{
    WindowsEventText *const t = &eventText;
    if (host == NULL || saved == NULL || records == NULL ||
            host->crt.processHeap == NULL) return NULL;
    t->host = host;
    t->saved = saved;
    t->records = records;
    if (t->state == 0) {
        t->locale = (CrtLocaleCaseContext){.locale = &cLocale,
            .width = &cWidth};
        const QuotedSettingsContext load = {.heap = &host->crt.heap,
            .lowio = &host->crt.lowio, .user = t, .open = StreamOpen,
            .read = StreamRead, .close = StreamClose, .compareCase = CompareCase};
        (void)QuotedSettingsConstructLive(&load, &t->phrases,
            "EVENTMSG.TXT", eventPhraseKeys); /* 0x004482F0 */
        t->table = (TextPointerTable){
            .entries = (const char *const *)t->phrases.values,
            .count = t->phrases.values != NULL ? t->phrases.count : 0};
        t->operations = (TokenExpansionOperations){.userData = t,
            .compareN = CompareN};
        t->message = (MessageTokenContext){.lookupText = LookupText,
            .formatEventText = FormatNested, .userData = t,
            .playerTitleFormat = "%s %s", /* 0x005D9A10 */
            .titleBuffer = {t->title, sizeof t->title},
            .amountBuffer = {t->amount, sizeof t->amount},
            .requestAmountBuffer = {t->requestAmount, sizeof t->requestAmount},
            .timeAllottedBuffer = {t->timeAllotted, sizeof t->timeAllotted},
            .travelTimeBuffer = {t->travelTime, sizeof t->travelTime},
            .timeUntilAttackBuffer = {t->timeUntilAttack, sizeof t->timeUntilAttack},
            .reasonPhraseBuffer = {t->reason, sizeof t->reason}};
        t->monument = (MonumentTokenContext){.lookupText = LookupText,
            .monumentName = HostMonumentName, .resourceName = HostMonumentResourceName,
            .userData = t, .percentBuffer = {t->percent, sizeof t->percent},
            .coursesBuffer = {t->courses, sizeof t->courses}};
        for (int32_t i = 0; i < MonumentBufferCount; ++i)
            t->monument.phraseBuffers[i] = (TextBuffer){t->monumentPhrases[i], sizeof t->monumentPhrases[i]};
        t->state = t->table.count > 0 ? 1 : -1;
        if (t->state < 0)
            WindowsDiagnosticLog("LostTomb: EVENTMSG.TXT phrase table 0x00784F20 "
                "could not be built\n");
    }
    return t->state > 0 ? t : NULL;
}

void WindowsEventTextFormat(WindowsEventText *text, int32_t id,
    char *out, int32_t size)
{
    if (text == NULL) {
        if (out != NULL && size > 0) out[0] = 0;
        return;
    }
    EventTextFormat(&text->table, tokens, &text->operations, id, out, size);
}

const TextPointerTable *WindowsEventTextTable(
    const WindowsEventText *text)
{
    return &text->table;
}

const TokenExpansionOperations *WindowsEventTextOperations(
    const WindowsEventText *text)
{
    return &text->operations;
}
