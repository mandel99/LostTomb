/* Advisor window frame, dispatch and labor advisor page. */
#include "pharaoh/ui/advisor_windows.h"

#include <string.h>

enum { PLAYERS = 0x00ea1870, PLAYER_BYTES = 0x49d8 };

#define OX (*g->origin_x)
#define OY (*g->origin_y)
#define PX (*g->panel_x)
#define PY (*g->panel_y)
#define TW (*g->text_width)
#define FONT(i) (g->fonts[(i)])

void pharaoh_advisor_frame_draw(const PharaohAdvisorFrameContext *c)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    const int32_t w = *g->screen_width, h = *g->screen_height;
    int32_t x, y, tab;
    *c->view_x = (0x400 - w) / 2;
    *c->view_width = w;
    *c->view_y = (0x300 - h) / 2;
    *c->view_height = h;
    if (*g->redraw_request == 1) o->sprite(o->user_data, *c->background_image, 0, 0);
    x = OX;
    y = OY + 0x1b0;
    o->sprite(o->user_data, *c->button_bar_image, x, y);
    /* The native refreshes the availability of the first 13 records only;
       the last record keeps its state while all 14 are drawn. */
    for (int32_t i = 0; i < PHARAOH_ADVISOR_BUTTON_COUNT - 1; ++i) {
        int32_t parameter;
        memcpy(&parameter, c->buttons[i].reserved_1c, sizeof parameter);
        c->buttons[i].enabled = c->advisor_available[parameter] != 0;
    }
    o->image_buttons(o->user_data, x, y, c->buttons, PHARAOH_ADVISOR_BUTTON_COUNT);
    tab = *c->current_advisor;
    /* Buttons 1 and 2 use records 0 and 1; later advisors skip one record. */
    if (tab >= 3) {
        const PharaohImageButtonRecord *b = &c->buttons[tab - 2];
        o->sprite(o->user_data, *c->button_highlight_image + tab * 4 - 6, b->x + x, b->y + y);
    } else {
        const PharaohImageButtonRecord *b = &c->buttons[tab - 1];
        o->sprite(o->user_data, *c->button_highlight_image + tab * 4 - 2, b->x + x, b->y + y);
    }
}

void pharaoh_advisor_window_draw(const PharaohAdvisorFrameContext *c)
{
    pharaoh_advisor_frame_draw(c);
    switch (*c->current_advisor) {
    case 1: c->draw_labor(c->user_data); break;
    case 2: c->draw_military(c->user_data); break;
    case 3: c->draw_navy(c->user_data); break;
    case 4: c->draw_request(c->user_data); break;
    case 5: c->draw_ratings(c->user_data); break;
    case 6: c->draw_resources(c->user_data); break;
    case 7: c->draw_population(c->user_data); break;
    case 8: c->draw_health(c->user_data); break;
    case 9: c->draw_education(c->user_data); break;
    case 10: c->draw_entertainment(c->user_data); break;
    case 11: c->draw_religion(c->user_data); break;
    case 12: c->draw_finance(c->user_data); break;
    case 13: c->draw_summary(c->user_data); break;
    case 14: c->draw_monuments(c->user_data); break;
    default: break;
    }
}

static int32_t player_dword(const PharaohLaborAdvisorContext *c, uint32_t address)
{
    int32_t v;
    memcpy(&v, c->players + (size_t)*c->current_player * PLAYER_BYTES + (address - PLAYERS), sizeof v);
    return v;
}

void pharaoh_labor_advisor_draw(const PharaohLaborAdvisorContext *c)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    void *u = o->user_data;
    const int32_t bonus = c->wage_bonus(c->user_data);
    const int32_t step = 5 - *g->open_ticks;
    const int32_t normal = FONT(PHARAOH_FONT_NORMAL), heading = FONT(PHARAOH_FONT_HEADING);
    PX = OX;
    PY = OY;
    *g->panel_width = 0x28;
    *g->panel_height = 0x1a;
    if (step >= 5) return;
    if (step > 0) {
        o->rect(u, step * 0x10 + OX, OY + step * 8, (0x28 - step * 2) * 0x10,
            (0x1a - step * 2) * 0x10, 0);
        return;
    }
    o->panel(u, OX, OY, 0x28, 0x1a);
    o->sprite(u, *c->portrait_image, PX + 10, PY + 10);
    o->text(u, 0x32, 0, PX + 0x3c, PY + 0x0c, FONT(PHARAOH_FONT_TITLE), 0, OX, OY);
    o->text(u, 0x32, 0x15, PX + 0x3c, PY + 0x38, normal, 0, OX, OY);
    o->text(u, 0x32, 0x16, PX + 0xaa, PY + 0x38, normal, 0, OX, OY);
    o->text(u, 0x32, 0x17, PX + 400, PY + 0x38, normal, 0, OX, OY);
    o->text(u, 0x32, 0x18, PX + 500, PY + 0x38, normal, 0, OX, OY);
    TW = 0;
    o->number(u, player_dword(c, 0x00ea4464), '@', c->space_text, PX + 0x20, PY + 0x140,
        normal, 0, OX, OY);
    o->text(u, 0x32, 0x0c, TW + 0x20 + PX, PY + 0x140, normal, 0, OX, OY);
    o->number(u, player_dword(c, 0x00ea4468), '@', c->space_text, TW + 0x32 + PX,
        PY + 0x140, normal, 0, OX, OY);
    o->text(u, 0x32, 0x0d, TW + 0x32 + PX, PY + 0x140, normal, 0, OX, OY);
    o->number(u, player_dword(c, 0x00ea446c), '@', c->percent_close_text, TW + 0x32 + PX,
        PY + 0x140, normal, 0, OX, OY);
    o->inner_panel(u, PX + 0x40, PY + 0x15e, 0x20, 2, OX, OY);
    TW = 0;
    o->text(u, 0x32, 0x0e, PX + 0x46, PY + 0x167, heading, 0, OX, OY);
    TW = 0;
    o->number(u, player_dword(c, 0x00ea4478), '@', c->space_text, PX + 0xe6, PY + 0x167,
        heading, 0, OX, OY);
    o->text(u, 0x32, 0x0f, TW + 0xe6 + PX, PY + 0x167, heading, 0, OX, OY);
    o->text(u, 0x32, 0x12, TW + 0xe6 + PX, PY + 0x167, heading, 0, OX, OY);
    o->number(u, player_dword(c, 0x00ea447c) + bonus, '@', c->space_close_text, TW + 0xe6 + PX,
        PY + 0x167, heading, 0, OX, OY);
    TW = 0;
    o->text(u, 0x32, 0x13, PX + 0x40, PY + 0x186, normal, 0, OX, OY);
    o->number(u, player_dword(c, 0x00ea5f10), '@', c->deben_text, TW + 0x40 + PX,
        PY + 0x186, normal, 0, OX, OY);
}

/* Nine category records of 0x14 bytes at player +0x2B2C (0x00EA439C):
   +0 needed, +4 assigned, +0x10 priority. */
void pharaoh_labor_advisor_draw_categories(const PharaohLaborAdvisorContext *c)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    void *u = o->user_data;
    if (*g->open_ticks <= 5) return;
    o->inner_panel(u, PX + 0x20, PY + 0x46, 0x24, 0x0f, OX, OY);
    for (int32_t i = 0, row = 0, rec = 0; row < 0xe1; ++i, row += 0x19, rec += 0x14) {
        const int32_t selected = *c->keyboard_focus == 1 ? *g->focus - 1 : *c->selected_category;
        const int32_t heading = FONT(PHARAOH_FONT_HEADING);
        int32_t needed, assigned;
        o->border(u, 0, PX + 0x28, row + 0x4d + PY, 0x230, 0x16, i == selected, OX, OY);
        if (player_dword(c, 0x00ea43ac + (uint32_t)rec) != 0) {
            o->sprite(u, *c->priority_image, PX + 0x46, row + 0x50 + PY);
            o->number(u, player_dword(c, 0x00ea43ac + (uint32_t)rec), '@', c->space_text,
                PX + 0x5a, row + 0x52 + PY, heading, 0, OX, OY);
        }
        TW = 0;
        o->text(u, 0x32, i + 1, PX + 0xaa, row + 0x52 + PY, heading, 0, OX, OY);
        needed = player_dword(c, 0x00ea439c + (uint32_t)rec);
        o->number(u, needed, '@', c->space_text, PX + 0x19a, row + 0x52 + PY, heading, 0,
            OX, OY);
        assigned = player_dword(c, 0x00ea43a0 + (uint32_t)rec);
        o->number(u, assigned, '@', c->space_text, PX + 0x1fe, row + 0x52 + PY,
            assigned != player_dword(c, 0x00ea439c + (uint32_t)rec) ?
                FONT(PHARAOH_FONT_HIGHLIGHT) : heading, 0, OX, OY);
    }
}

void pharaoh_labor_priority_popup_draw(const PharaohLaborAdvisorContext *c)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    void *u = o->user_data;
    o->panel(u, PX + 0xa0, PY + 0xb0, 0x14, 9);
    o->centered(u, 0x32, 0x19, PX + 0xa0, PY + 0xb9, 0x140, FONT(PHARAOH_FONT_TITLE), 0, OX, OY);
    for (int32_t x = 0, i = 0; x < 0x120; x += 0x20, ++i) {
        o->rect(u, x + 0xb2 + PX, PY + 0xdd, 0x1b, 0x1b, 0);
        o->centered(u, 0x32, i + 0x1b, x + 0xb2 + PX, PY + 0xe0, 0x1b, FONT(PHARAOH_FONT_TITLE),
            0, OX, OY);
        if (*c->priority_limit <= i) o->grey_rect(u, x + 0xb3 + PX, PY + 0xde, 0x19, 0x19, 1);
    }
    o->rect(u, PX + 0xb4, PY + 0x100, 0x118, 0x19, 0);
    o->centered(u, 0x32, 0x1a, PX + 0xb4, PY + 0x107, 0x118, FONT(PHARAOH_FONT_NORMAL), 0, OX, OY);
    o->centered(u, 0x0d, 3, PX + 0xa0, PY + 0x128, 0x140, FONT(PHARAOH_FONT_NORMAL), 0, OX, OY);
}

void pharaoh_labor_priority_popup_draw_focus(const PharaohLaborAdvisorContext *c)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    void *u = o->user_data;
    int32_t i = 0;
    for (int32_t x = 0; x < 0x120; x += 0x20, ++i)
        o->rect(u, x + 0xb2 + PX, PY + 0xdd, 0x1b, 0x1b, i == *g->focus - 2 ? 0xf800 : 0);
    /* The native loop runs 10 - 9 = 1 time. */
    for (int32_t n = 10 - i; n > 0; --n)
        o->rect(u, PX + 0xb4, PY + 0x100, 0x118, 0x19, *g->focus == 1 ? 0xf800 : 0);
}
