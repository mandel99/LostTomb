/* Advisor window frame, dispatch and labor advisor page. */
#include "ui/AdvisorWindows.h"
#include "scenario/PlayerRecord.h"

#include <string.h>
#include "ui/AdvisorIds.h"


#define OX (*g->originX)
#define OY (*g->originY)
#define PX (*g->panelX)
#define PY (*g->panelY)
#define TW (*g->textWidth)
#define FONT(i) (g->fonts[(i)])

void AdvisorFrameDraw(const AdvisorFrameContext *c)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    const int32_t w = *g->screenWidth, h = *g->screenHeight;
    int32_t x, y, tab;
    *c->viewX = (0x400 - w) / 2;
    *c->viewWidth = w;
    *c->viewY = (0x300 - h) / 2;
    *c->viewHeight = h;
    if (*g->redrawRequest == 1) o->sprite(o->userData, *c->backgroundImage, 0, 0);
    x = OX;
    y = OY + 0x1b0;
    o->sprite(o->userData, *c->buttonBarImage, x, y);
    /* The native refreshes the availability of the first 13 records only;
       the last record keeps its state while all 14 are drawn. */
    for (int32_t i = 0; i < AdvisorButtonCount - 1; ++i) {
        int32_t parameter;
        memcpy(&parameter, c->buttons[i].primaryParameter, sizeof parameter);
        c->buttons[i].enabled = c->advisorAvailable[parameter] != 0;
    }
    o->imageButtons(o->userData, x, y, c->buttons, AdvisorButtonCount);
    tab = *c->currentAdvisor;
    /* Buttons 1 and 2 use records 0 and 1; later advisors skip one record. */
    if (tab >= AdvisorNavy) {
        const ImageButtonRecord *b = &c->buttons[tab - 2];
        o->sprite(o->userData, *c->buttonHighlightImage + tab * 4 - 6, b->x + x, b->y + y);
    } else {
        const ImageButtonRecord *b = &c->buttons[tab - 1];
        o->sprite(o->userData, *c->buttonHighlightImage + tab * 4 - 2, b->x + x, b->y + y);
    }
}

void AdvisorWindowDraw(const AdvisorFrameContext *c)
{
    AdvisorFrameDraw(c);
    switch (*c->currentAdvisor) {
    case AdvisorLabor: c->drawLabor(c->userData); break;
    case AdvisorMilitary: c->drawMilitary(c->userData); break;
    case AdvisorNavy: c->drawNavy(c->userData); break;
    case AdvisorPolitical: c->drawRequest(c->userData); break;
    case AdvisorRatings: c->drawRatings(c->userData); break;
    case AdvisorTrade: c->drawResources(c->userData); break;
    case AdvisorPopulation: c->drawPopulation(c->userData); break;
    case AdvisorHealth: c->drawHealth(c->userData); break;
    case AdvisorEducation: c->drawEducation(c->userData); break;
    case AdvisorEntertainment: c->drawEntertainment(c->userData); break;
    case AdvisorReligion: c->drawReligion(c->userData); break;
    case AdvisorFinance: c->drawFinance(c->userData); break;
    case AdvisorSummary: c->drawSummary(c->userData); break;
    case AdvisorMonuments: c->drawMonuments(c->userData); break;
    default: break;
    }
}

static const ScenarioPlayerRuntime *LaborPlayer(const LaborAdvisorContext *c)
{
    return (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
}

void LaborAdvisorDraw(const LaborAdvisorContext *c)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    void *u = o->userData;
    const int32_t bonus = c->wageBonus(c->userData);
    const int32_t step = 5 - *g->openTicks;
    const int32_t normal = FONT(FontNormal), heading = FONT(FontHeading);
    PX = OX;
    PY = OY;
    *g->panelWidth = 0x28;
    *g->panelHeight = 0x1a;
    if (step >= 5) return;
    if (step > 0) {
        o->rect(u, step * 0x10 + OX, OY + step * 8, (0x28 - step * 2) * 0x10,
            (0x1a - step * 2) * 0x10, 0);
        return;
    }
    o->panel(u, OX, OY, 0x28, 0x1a);
    o->sprite(u, *c->portraitImage, PX + 10, PY + 10);
    o->text(u, 0x32, 0, PX + 0x3c, PY + 0x0c, FONT(FontTitle), 0, OX, OY);
    o->text(u, 0x32, 0x15, PX + 0x3c, PY + 0x38, normal, 0, OX, OY);
    o->text(u, 0x32, 0x16, PX + 0xaa, PY + 0x38, normal, 0, OX, OY);
    o->text(u, 0x32, 0x17, PX + 400, PY + 0x38, normal, 0, OX, OY);
    o->text(u, 0x32, 0x18, PX + 500, PY + 0x38, normal, 0, OX, OY);
    TW = 0;
    o->number(u, LaborPlayer(c)->laborEmployed, '@', c->spaceText, PX + 0x20, PY + 0x140,
        normal, 0, OX, OY);
    o->text(u, 0x32, 0x0c, TW + 0x20 + PX, PY + 0x140, normal, 0, OX, OY);
    o->number(u, LaborPlayer(c)->laborFreeWorkers, '@', c->spaceText, TW + 0x32 + PX,
        PY + 0x140, normal, 0, OX, OY);
    o->text(u, 0x32, 0x0d, TW + 0x32 + PX, PY + 0x140, normal, 0, OX, OY);
    o->number(u, LaborPlayer(c)->unemploymentRate, '@', c->percentCloseText, TW + 0x32 + PX,
        PY + 0x140, normal, 0, OX, OY);
    o->innerPanel(u, PX + 0x40, PY + 0x15e, 0x20, 2, OX, OY);
    TW = 0;
    o->text(u, 0x32, 0x0e, PX + 0x46, PY + 0x167, heading, 0, OX, OY);
    TW = 0;
    o->number(u, LaborPlayer(c)->wageRate, '@', c->spaceText, PX + 0xe6, PY + 0x167,
        heading, 0, OX, OY);
    o->text(u, 0x32, 0x0f, TW + 0xe6 + PX, PY + 0x167, heading, 0, OX, OY);
    o->text(u, 0x32, 0x12, TW + 0xe6 + PX, PY + 0x167, heading, 0, OX, OY);
    o->number(u, LaborPlayer(c)->wageRateKingdom + bonus, '@', c->spaceCloseText, TW + 0xe6 + PX,
        PY + 0x167, heading, 0, OX, OY);
    TW = 0;
    o->text(u, 0x32, 0x13, PX + 0x40, PY + 0x186, normal, 0, OX, OY);
    o->number(u, (int32_t)LaborPlayer(c)->wagesForecast, '@', c->debenText, TW + 0x40 + PX,
        PY + 0x186, normal, 0, OX, OY);
}

/* Nine category records of 0x14 bytes at player +0x2B2C (0x00EA439C):
   +0 needed, +4 assigned, +0x10 priority. */
void LaborAdvisorDrawCategories(const LaborAdvisorContext *c)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    void *u = o->userData;
    if (*g->openTicks <= 5) return;
    o->innerPanel(u, PX + 0x20, PY + 0x46, 0x24, 0x0f, OX, OY);
    for (int32_t i = 0, row = 0; row < 0xe1; ++i, row += 0x19) {
        const LaborCategory *category = &LaborPlayer(c)->laborCategories[i];
        const int32_t selected = *c->keyboardFocus == 1 ? *g->focus - 1 : *c->selectedCategory;
        const int32_t heading = FONT(FontHeading);
        int32_t needed, assigned;
        o->border(u, 0, PX + 0x28, row + 0x4d + PY, 0x230, 0x16, i == selected, OX, OY);
        if (category->priority != 0) {
            o->sprite(u, *c->priorityImage, PX + 0x46, row + 0x50 + PY);
            o->number(u, category->priority, '@', c->spaceText,
                PX + 0x5a, row + 0x52 + PY, heading, 0, OX, OY);
        }
        TW = 0;
        o->text(u, 0x32, i + 1, PX + 0xaa, row + 0x52 + PY, heading, 0, OX, OY);
        needed = category->demand;
        o->number(u, needed, '@', c->spaceText, PX + 0x19a, row + 0x52 + PY, heading, 0,
            OX, OY);
        assigned = category->allocated;
        o->number(u, assigned, '@', c->spaceText, PX + 0x1fe, row + 0x52 + PY,
            assigned != category->demand ?
                FONT(FontHighlight) : heading, 0, OX, OY);
    }
}

void LaborPriorityPopupDraw(const LaborAdvisorContext *c)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    void *u = o->userData;
    o->panel(u, PX + 0xa0, PY + 0xb0, 0x14, 9);
    o->centered(u, 0x32, 0x19, PX + 0xa0, PY + 0xb9, 0x140, FONT(FontTitle), 0, OX, OY);
    for (int32_t x = 0, i = 0; x < 0x120; x += 0x20, ++i) {
        o->rect(u, x + 0xb2 + PX, PY + 0xdd, 0x1b, 0x1b, 0);
        o->centered(u, 0x32, i + 0x1b, x + 0xb2 + PX, PY + 0xe0, 0x1b, FONT(FontTitle),
            0, OX, OY);
        if (*c->priorityLimit <= i) o->greyRect(u, x + 0xb3 + PX, PY + 0xde, 0x19, 0x19, 1);
    }
    o->rect(u, PX + 0xb4, PY + 0x100, 0x118, 0x19, 0);
    o->centered(u, 0x32, 0x1a, PX + 0xb4, PY + 0x107, 0x118, FONT(FontNormal), 0, OX, OY);
    o->centered(u, 0x0d, 3, PX + 0xa0, PY + 0x128, 0x140, FONT(FontNormal), 0, OX, OY);
}

void LaborPriorityPopupDrawFocus(const LaborAdvisorContext *c)
{
    const WindowGlobals *g = c->g;
    const WindowDrawOperations *o = c->o;
    void *u = o->userData;
    int32_t i = 0;
    for (int32_t x = 0; x < 0x120; x += 0x20, ++i)
        o->rect(u, x + 0xb2 + PX, PY + 0xdd, 0x1b, 0x1b, i == *g->focus - 2 ? 0xf800 : 0);
    /* The native loop runs 10 - 9 = 1 time. */
    for (int32_t n = 10 - i; n > 0; --n)
        o->rect(u, PX + 0xb4, PY + 0x100, 0x118, 0x19, *g->focus == 1 ? 0xf800 : 0);
}
