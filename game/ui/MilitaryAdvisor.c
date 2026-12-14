/* Military advisor page and its scenario request scan. */
#include "events/EventActions.h"
#include "ui/MilitaryAdvisor.h"

#include <stddef.h>

#include <string.h>

#include "building/TypeQueries.h"
#include "events/EventQueries.h"
#include "scenario/PlayerRecord.h"
#include "walker/RecordQueries.h"
#include "walker/WalkerTypeIds.h"
#include "military/FormationRecord.h"

enum { RequestMilitary = 0x25 };

static int RequestGoesBySea(const EmpireRoute *routes, int32_t route)
{
    return route >= 0 && route < 0x32 && routes[route].kind == EmpireRouteSea;
}

/* A separate native procedure that 0x00521A60 calls. */
__declspec(noinline) void MilitaryRequestsScan(const RequestListOperations *r,
    const EmpireRoute *routes, int32_t *firstByLand, int32_t *firstBySea,
    int32_t *countByLand, int32_t *countBySea)
{
    *firstByLand = -1;
    *firstBySea = -1;
    *countByLand = 0;
    *countBySea = 0;
    for (const ScenarioEvent *q = r->next(r->userData, 0); q != 0; q = r->next(r->userData, q)) {
        int32_t route;
        if (r->isEnabled(r->userData, q) == 0 ||
            q->itemRuntimeValue != RequestMilitary) continue;
        route = q->routeRuntimeValue;
        if (route < 0 || route >= 0x32) continue;
        if (routes[route].kind == EmpireRouteSea) {
            if (*firstBySea < 0) *firstBySea = q->id;
            ++*countBySea;
        } else {
            if (*firstByLand < 0) *firstByLand = q->id;
            ++*countByLand;
        }
    }
}

__declspec(noinline) void MilitaryRequestsPresent(const RequestListOperations *r,
    const EmpireRoute *routes, uint8_t *anyByLand, uint8_t *anyBySea)
{
    int32_t firstByLand, firstBySea, countByLand, countBySea;
    MilitaryRequestsScan(r, routes, &firstByLand, &firstBySea, &countByLand,
        &countBySea);
    *anyByLand = countByLand > 0;
    *anyBySea = countBySea > 0;
}

#define OX (*g->originX)
#define OY (*g->originY)
#define PX (*g->panelX)
#define PY (*g->panelY)
#define TW (*g->textWidth)

static const CityRecord *Player(const MilitaryAdvisorContext *c)
{
    return c->players + *c->currentPlayer;
}

/* Status line: 0x0B when player +0x4644 (EA5EB4), 0x0A when +0x4634 (EA5EA4),
   then 9 during an invasion, else 8. */
static int32_t ThreatEntry(const MilitaryAdvisorContext *c)
{
    if (Player(c)->kingdomSoldiersPresent != 0) return 0x0b;
    if (Player(c)->enemiesInCity != 0) return 0x0a;
    return c->invasionRunning(c->userData) != 0 ? 9 : 8;
}

static void Border(const MilitaryAdvisorContext *c, int32_t x, int32_t y)
{
    const WindowGlobals *g = c->g;
    c->o->border(c->o->userData, 0, x, y, 0x1e, 0x1e, 0, OX, OY);
}

typedef struct MilitaryBattleFlags {
    uint8_t fightByLand, fightBySea, siegeByLand, siegeBySea;
} MilitaryBattleFlags;

/* Unfiltered request scan right after 0x00521A60: state 5 = battle, 6/7 =
   siege, split by city kind. */
static MilitaryBattleFlags ScanBattles(const MilitaryAdvisorContext *c)
{
    uint8_t fightByLand = 0, fightBySea = 0, siegeByLand = 0, siegeBySea = 0;
    MilitaryBattleFlags flags;
    for (const ScenarioEvent *q = c->requests->next(c->requests->userData, 0); q != 0;
         q = c->requests->next(c->requests->userData, q)) {
        int bySea;
        int16_t state;
        if (q->itemRuntimeValue != RequestMilitary) continue;
        bySea = RequestGoesBySea(c->routes, q->routeRuntimeValue);
        state = q->state;
        if (state == RequestReceived) {
            if (bySea) fightBySea = 1; else fightByLand = 1;
        }
        if (state == RequestTroopsReturn || state == RequestTroopsReturnTooLate) {
            if (bySea) siegeBySea = 1; else siegeByLand = 1;
        }
    }
    flags.fightByLand = fightByLand;
    flags.fightBySea = fightBySea;
    flags.siegeByLand = siegeByLand;
    flags.siegeBySea = siegeBySea;
    return flags;
}

/* The battle line at y+0x184. */
static void DrawBattleLine(const MilitaryAdvisorContext *c,
    MilitaryBattleFlags f, uint8_t anyByLand, uint8_t anyBySea)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    const uint8_t fightByLand = f.fightByLand, fightBySea = f.fightBySea;
    const uint8_t siegeByLand = f.siegeByLand, siegeBySea = f.siegeBySea;
    int32_t entry;
    o->sprite(o->userData, *c->bulletImage, PX + 0x32, PY + 0x185);
    entry = siegeByLand ? 0x0f : siegeBySea ? 0x1c : fightByLand ? 0x0e : fightBySea ? 0x1b :
        anyByLand ? 0x0d : anyBySea ? 0x1a : 0x0c;
    o->text(o->userData, 0x33, entry, PX + 0x46, PY + 0x184, g->fonts[FontNormal], 0,
        OX, OY);
}

static void DrawFormationRow(const MilitaryAdvisorContext *c, int32_t formation,
    int32_t row, uint8_t anyByLand, uint8_t anyBySea)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    void *u = o->userData;
    FormationRecord *const f = c->formations + formation;
    const int32_t onShip = c->formationOnShip(c->userData, formation);
    const int32_t small = g->fonts[FontAlternate];
    const int16_t type = f->walkerType;
    int32_t entry;
    o->sprite(u, f->legionId + (onShip == 0 ? *c->standardImage : *c->shipStandardImage), PX + 0x30,
        row + 0x52 + PY);
    o->text(u, 0x8a, f->legionId, PX + 100, row + 0x53 + PY, g->fonts[FontHeading], 0, OX, OY);
    TW = 0;
    o->number(u, f->memberCount, '@', c->spaceText, PX + 100, row + 100 + PY, small, 0, OX, OY);
    entry = type == Charioteer ? 0x21 : type == Archer ? 0x23 : 0x22;
    o->text(u, 0x8a, entry, TW + 100 + PX, row + 100 + PY, small, 0, OX, OY);
    o->centered(u, 0x8a, f->morale / 5 + 0x25, PX + 200, row + 0x5b + PY, 0x96, small, 0,
        OX, OY);
    if (f->requestEventId < 0) {
        Border(c, PX + 0x1b8, row + 0x53 + PY);
        o->sprite(u, *c->buttonImage, PX + 0x1bb, row + 0x56 + PY);
        Border(c, PX + 500, row + 0x53 + PY);
        o->sprite(u, *c->buttonImage + (f->isAtFort == 0 ? 1 : 2), PX + 0x1f7, row + 0x56 + PY);
        Border(c, PX + 0x230, row + 0x53 + PY);
        if ((onShip != 0 ? anyBySea : anyByLand) == 0) {
            f->empireService = 0;
            o->sprite(u, *c->buttonImage + 5, PX + 0x233, row + 0x56 + PY);
        } else {
            o->sprite(u, *c->buttonImage + (f->empireService == 0 ? 4 : 3), PX + 0x233, row + 0x56 + PY);
        }
    } else {
        o->text(u, 0x33, 0x1d, PX + 500, row + 0x56 + PY, small, 0, OX, OY);
    }
    Border(c, PX + 0x168, row + 0x53 + PY);
    o->sprite(u, (f->strength + 10) / 0x14 + *c->moraleImage, PX + 0x16b, row + 0x56 + PY);
}

void MilitaryAdvisorDraw(const MilitaryAdvisorContext *c)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    void *u = o->userData;
    const int32_t normal = g->fonts[FontNormal];
    const int32_t step = 5 - *g->openTicks;
    uint8_t anyByLand, anyBySea;
    MilitaryBattleFlags battles;
    int32_t line;
    PX = OX;
    PY = OY;
    *g->panelWidth = 0x28;
    *g->panelHeight = 0x1a;
    if (step > 4) return;
    if (step > 0) {
        o->rect(u, step * 0x10 + OX, OY + step * 8, (0x28 - step * 2) * 0x10,
            (0x1a - step * 2) * 0x10, 0);
        return;
    }
    o->panel(u, OX, OY, 0x28, 0x1a);
    o->sprite(u, *c->portraitImage + 1, PX + 10, PY + 10);
    o->text(u, 0x33, 0, PX + 0x3c, PY + 0x0c, g->fonts[FontTitle], 0, OX, OY);
    o->text(u, 0x33, 1, PX + 0x1a9, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 2, PX + 0x1a9, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x33, 3, PX + 0x1ea, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 4, PX + 0x1ea, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x33, 0x11, PX + 0x15e, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 0x12, PX + 0x14a, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x8a, 0x24, PX + 0xfa, PY + 0x3a, normal, 0, OX, OY);
    *c->formationCount = c->activeFormationCount(c->userData);
    MilitaryRequestsPresent(c->requests, c->routes, &anyByLand, &anyBySea);
    battles = ScanBattles(c);
    if (*c->formationCount < 1) {
        o->sprite(u, *c->bulletImage, PX + 0x32, PY + 0x167);
        o->text(u, 0x33, ThreatEntry(c), PX + 0x46, PY + 0x166, normal, 0, OX, OY);
    } else {
        o->sprite(u, *c->bulletImage, PX + 0x32, PY + 0x15d);
        TW = 0;
        c->amount(c->userData, 8, 0x2e, Player(c)->militaryCounts[PlayerCountSoldiers], PX + 0x46, PY + 0x15c,
            normal, 0);
        o->text(u, 0x33, 7, TW + 0x46 + PX, PY + 0x15c, normal, 0, OX, OY);
        c->amount(c->userData, 8, 0x30, Player(c)->militaryCounts[PlayerCountLegions], TW + 0x46 + PX, PY + 0x15c,
            normal, 0);
        o->sprite(u, *c->bulletImage, PX + 0x32, PY + 0x171);
        o->text(u, 0x33, ThreatEntry(c), PX + 0x46, PY + 0x170, normal, 0, OX, OY);
    }
    DrawBattleLine(c, battles, anyByLand, anyBySea);
    o->innerPanel(u, PX + 0x20, PY + 0x46, 0x24, 0x11, OX, OY);
    if (*c->formationCount < 1) {
        c->multiline(c->userData, 0x33, 0x10, PX + 0x40, PY + 200, 0x1f0,
            g->fonts[FontAlternate], 0, OX, OY);
    } else {
        line = 0;
        for (int32_t i = 0; i < *c->formationCount; line += 0x2c)
            DrawFormationRow(c, c->nthActiveFormation(c->userData, ++i), line, anyByLand,
                anyBySea);
    }
    o->sprite(u, *c->footerImage + 1, PX + 0x214, PY + 0x15b);
}

void MilitaryAdvisorDrawForeground(const MilitaryAdvisorContext *c)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    void *u = o->userData;
    const int32_t normal = g->fonts[FontNormal];
    uint8_t anyByLand, anyBySea, recall = 0;
    if (5 - *g->openTicks > 0) return;
    PX = OX;
    PY = OY;
    *g->panelWidth = 0x28;
    *g->panelHeight = 0x1a;
    *c->formationCount = c->activeFormationCount(c->userData);
    MilitaryRequestsPresent(c->requests, c->routes, &anyByLand, &anyBySea);
    for (int32_t i = 0, focus = 2, row = 0; i < *c->formationCount; focus += 3, row += 0x2c) {
        const int32_t formation = c->nthActiveFormation(c->userData, ++i);
        const FormationRecord *f = c->formations +
            formation;
        int32_t onShip;
        if (f->requestEventId >= 0) continue;
        o->border(u, 0, PX + 0x1b8, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus - 1, OX, OY);
        o->border(u, 0, PX + 500, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus, OX, OY);
        onShip = c->formationOnShip(c->userData, formation);
        o->border(u, 0, PX + 0x230, row + 0x53 + PY, 0x1e, 0x1e,
            (onShip != 0 ? anyBySea : anyByLand) != 0 && *g->focus == focus + 1, OX, OY);
        if (f->empireService != 0) recall = 1;
    }
    o->borderRect(u, 0, c->returnRect, *g->focus == 0x13, 0, 0);
    if (recall) {
        o->borderRect(u, 0, c->recallRect, *g->focus == 0x14, 0, 0);
        o->text(u, 0x33, 0x1e, PX + 0x226, PY + 0x28, normal, 0, OX, OY);
        o->text(u, 0x33, 0x1f, PX + 0x226, PY + 0x36, normal, 0, OX, OY);
        *c->recallShown = 1;
        return;
    }
    o->text(u, 0x33, 5, PX + 0x226, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 6, PX + 0x226, PY + 0x3a, normal, 0, OX, OY);
    *c->recallShown = 0;
}


uint8_t NavyAdvisorShipIsDocked(const MilitaryAdvisorContext *c,
    int32_t walker)
{
    const WalkerRecord *w = c->walkers + walker;
    const BuildingRecord *b =
        c->buildings + w->buildingId;
    const int32_t savedX = *c->waterX, savedY = *c->waterY;
    uint8_t docked = 1;
    c->waterTileNextTo(c->userData, b->x, b->y, b->size);
    if (w->destinationX != *c->waterX || w->destinationY != *c->waterY) docked = 0;
    *c->waterX = savedX;
    *c->waterY = savedY;
    return docked;
}

static void DrawShipRow(const MilitaryAdvisorContext *c, int32_t walker, int32_t row,
    uint8_t anyBySea)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    void *u = o->userData;
    WalkerRecord *const w = c->walkers + walker;
    const int32_t small = g->fonts[FontAlternate];
    o->sprite(u, *c->shipImage, PX + 0x30, row + 0x52 + PY);
    o->text(u, 0x33, 0x14, PX + 100, row + 0x53 + PY, g->fonts[FontHeading], 0, OX, OY);
    o->centered(u, 0xb8, c->crewText(c->userData, walker), PX + 0x8c, row + 0x5b + PY, 0x96,
        small, 0, OX, OY);
    if (w->requestEventId < 0) {
        Border(c, PX + 0x1b8, row + 0x53 + PY);
        o->sprite(u, *c->buttonImage, PX + 0x1bb, row + 0x56 + PY);
        Border(c, PX + 500, row + 0x53 + PY);
        o->sprite(u, *c->buttonImage +
            (NavyAdvisorShipIsDocked(c, walker) == 0 ? 1 : 2),
            PX + 0x1f7, row + 0x56 + PY);
        Border(c, PX + 0x230, row + 0x53 + PY);
        if (anyBySea == 0) {
            w->kingdomService = 0;
            o->sprite(u, *c->buttonImage + 5, PX + 0x233, row + 0x56 + PY);
        } else {
            o->sprite(u, *c->buttonImage + (w->kingdomService == 0 ? 4 : 3), PX + 0x233, row + 0x56 + PY);
        }
    } else {
        o->text(u, 0x33, 0x1d, PX + 500, row + 0x56 + PY, small, 0, OX, OY);
    }
    o->centered(u, 0xb8, c->hullText(c->userData, walker), PX + 0x111, row + 0x5b + PY, 0x96,
        small, 0, OX, OY);
}

void NavyAdvisorDraw(const MilitaryAdvisorContext *c)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    void *u = o->userData;
    const int32_t normal = g->fonts[FontNormal];
    const int32_t step = 5 - *g->openTicks;
    uint8_t anyByLand, anyBySea;
    MilitaryBattleFlags battles;
    PX = OX;
    PY = OY;
    *g->panelWidth = 0x28;
    *g->panelHeight = 0x1a;
    if (step > 4) return;
    if (step > 0) {
        o->rect(u, step * 0x10 + OX, OY + step * 8, (0x28 - step * 2) * 0x10,
            (0x1a - step * 2) * 0x10, 0);
        return;
    }
    o->panel(u, OX, OY, 0x28, 0x1a);
    o->sprite(u, *c->portraitImage + 1, PX + 10, PY + 10);
    o->text(u, 0x33, 0x13, PX + 0x3c, PY + 0x0c, g->fonts[FontTitle], 0, OX, OY);
    o->text(u, 0x33, 1, PX + 0x1a7, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 0x14, PX + 0x1a7, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x33, 3, PX + 0x1e0, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 0x15, PX + 0x1e0, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x33, 0x16, PX + 0x13b, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 0x17, PX + 300, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x33, 0x18, PX + 0xaa, PY + 0x3a, normal, 0, OX, OY);
    *c->shipCount = Player(c)->militaryCounts[PlayerCountWarships];
    MilitaryRequestsPresent(c->requests, c->routes, &anyByLand, &anyBySea);
    battles = ScanBattles(c);
    if (*c->shipCount < 1) {
        o->sprite(u, *c->bulletImage, PX + 0x32, PY + 0x167);
        o->text(u, 0x33, ThreatEntry(c), PX + 0x46, PY + 0x166, normal, 0, OX, OY);
    } else {
        o->sprite(u, *c->bulletImage, PX + 0x32, PY + 0x15d);
        TW = 0;
        c->amount(c->userData, 8, 0x32, Player(c)->militaryCounts[PlayerCountWarships], PX + 0x46, PY + 0x15c,
            normal, 0);
        if (Player(c)->transportShips != 0) {
            o->text(u, 0x33, 0x20, TW + 0x46 + PX, PY + 0x15c, normal, 0, OX, OY);
            c->amount(c->userData, 8, 0x3a, Player(c)->transportShips, TW + 0x46 + PX,
                PY + 0x15c, normal, 0);
        }
        o->sprite(u, *c->bulletImage, PX + 0x32, PY + 0x171);
        o->text(u, 0x33, ThreatEntry(c), PX + 0x46, PY + 0x170, normal, 0, OX, OY);
    }
    DrawBattleLine(c, battles, anyByLand, anyBySea);
    o->innerPanel(u, PX + 0x20, PY + 0x46, 0x24, 0x11, OX, OY);
    if (*c->shipCount < 1) {
        c->multiline(c->userData, 0x33, 0x19, PX + 0x40, PY + 200, 0x1f0,
            g->fonts[FontAlternate], 0, OX, OY);
    } else {
        for (int32_t i = 0, row = 0; i < *c->shipCount; row += 0x2c)
            DrawShipRow(c, c->nthShip(c->userData, ++i), row, anyBySea);
    }
    o->sprite(u, *c->footerImage, PX + 0x214, PY + 0x15b);
}

void NavyAdvisorDrawForeground(const MilitaryAdvisorContext *c)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    void *u = o->userData;
    const int32_t normal = g->fonts[FontNormal];
    uint8_t anyByLand, anyBySea, recall = 0;
    if (5 - *g->openTicks > 0) return;
    PX = OX;
    PY = OY;
    *c->shipCount = Player(c)->militaryCounts[PlayerCountWarships];
    *g->panelWidth = 0x28;
    *g->panelHeight = 0x1a;
    MilitaryRequestsPresent(c->requests, c->routes, &anyByLand, &anyBySea);
    for (int32_t i = 0, focus = 2, row = 0; i < *c->shipCount; focus += 3, row += 0x2c) {
        const int32_t walker = c->nthShip(c->userData, ++i);
        const WalkerRecord *w = c->walkers +
            walker;
        if (w->requestEventId >= 0) continue;
        o->border(u, 0, PX + 0x1b8, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus - 1, OX, OY);
        if (w->kingdomService != 0) recall = 1;
        o->border(u, 0, PX + 500, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus, OX, OY);
        o->border(u, 0, PX + 0x230, row + 0x53 + PY, 0x1e, 0x1e,
            anyBySea != 0 && *g->focus == focus + 1, OX, OY);
    }
    o->borderRect(u, 0, c->navyReturnRect, *g->focus == 0x13, 0, 0);
    if (recall) {
        o->borderRect(u, 0, c->navyRecallRect, *g->focus == 0x14, 0, 0);
        o->text(u, 0x33, 0x1e, PX + 0x226, PY + 0x28, normal, 0, OX, OY);
        o->text(u, 0x33, 0x1f, PX + 0x226, PY + 0x36, normal, 0, OX, OY);
        *c->recallShown = 1;
        return;
    }
    o->text(u, 0x33, 5, PX + 0x226, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 6, PX + 0x226, PY + 0x3a, normal, 0, OX, OY);
    *c->recallShown = 0;
}
