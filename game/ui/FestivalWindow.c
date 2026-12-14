/* Festival window: god selection and festival size rows. */
#include "ui/FestivalWindow.h"

#include <stddef.h>
#include "religion/GodIds.h"
#include "scenario/PlayerRecord.h"


enum { GROUP = 0x3a, Gods = 5, AmountGroup = 8, RowX = 0x84, RowWidth = 0x1ae, RowHeight = 0x1a };

static CityRecord *Player(const FestivalWindowState *s)
{
    return &s->players[*s->currentPlayer];
}

/* 0x00516080: five god portraits; a disabled god is greyed and, when selected,
   the selection moves on to the next god. */
void FestivalWindowDrawBackground(const FestivalWindowState *s,
    const FestivalWindowOperations *o)
{
    o->panel(o->userData, 0x4e, 0x4e, 0x22, 0x14);
    for (int32_t god = Osiris, x = 100; x < 600; ++god, x += 100) {
        CityRecord *p = Player(s);
        if (s->godsEnabled[god] == 0) {
            if (god == p->festivalGodChoice) {
                ++p->festivalGodChoice;
            }
            o->image(o->userData, *s->godImageBase + 0x10 + god, x, 0x7e);
            o->greyRect(o->userData, x + 5, 0x83, 0x48, 0x52, 0);
        } else if (god == p->festivalGodChoice) {
            o->border(o->userData, 1, x - 4, 0x7a, 0x5a, 100, 1, *s->originX, *s->originY);
            o->image(o->userData, *s->godImageBase + 0x15 + god, x, 0x7e);
        } else {
            o->image(o->userData, *s->godImageBase + 0x10 + god, x, 0x7e);
        }
    }
    if (Player(s)->festivalGodChoice < Gods) {
        o->centered(o->userData, GROUP, Player(s)->festivalGodChoice + 0x19, 0x4e, 0x5a, 0x220,
            *s->fontTitle, 0, *s->originX, *s->originY);
    }
    *s->textWidth = 0;
    o->text(o->userData, GROUP, Player(s)->festivalSizeChoice + 0x1e, 0xd2, 0x160,
        *s->fontNormal, 0, *s->originX, *s->originY);
}

static void Row(const FestivalWindowState *s, const FestivalWindowOperations *o,
    int32_t y, int32_t focusItem, int32_t entry)
{
    o->border(o->userData, 1, RowX, y, RowWidth, RowHeight, *s->focus == focusItem,
        *s->originX, *s->originY);
    *s->textWidth = 0;
    o->text(o->userData, GROUP, entry, 0x8c, y + 8, *s->fontNormal, 0, *s->originX,
        *s->originY);
}

/* 0x00516210: small, large and grand festival rows with their costs; rows the
   treasury cannot pay for are greyed (all of them below -4999). */
void FestivalWindowDrawForeground(const FestivalWindowState *s,
    const FestivalWindowOperations *o)
{
    const int32_t font = *s->fontNormal;
    int32_t textEnd;
    const CityRecord *p;

    Row(s, o, 0xf6, 6, 0x1f);
    o->amount(o->userData, AmountGroup, 0, Player(s)->festivalSmallCost, *s->textWidth + 0x8c, 0xfe,
        font, 0);
    Row(s, o, 0x114, 7, 0x20);
    o->amount(o->userData, AmountGroup, 0, Player(s)->festivalLargeCost, *s->textWidth + 0x8c, 0x11c,
        font, 0);
    Row(s, o, 0x132, 8, 0x21);
    textEnd = *s->textWidth;
    o->amount(o->userData, AmountGroup, 0, Player(s)->festivalGrandCost, *s->textWidth + 0x8c, 0x13a,
        font, 0);
    textEnd += *s->textWidth;
    *s->textWidth = textEnd;
    o->amount(o->userData, AmountGroup, 10, Player(s)->festivalGrandBeer, textEnd + 0x96,
        0x13a, font, 0);
    *s->textWidth += textEnd;
    o->image(o->userData, *s->coinImageBase + 0x0f, *s->textWidth + 0x96, 0x135);
    p = Player(s);
    if (p->treasury < -4999) {
        o->greyRect(o->userData, 0x86, 0xf8, 0x1aa, 0x16, 0);
        o->greyRect(o->userData, 0x86, 0x116, 0x1aa, 0x16, 0);
        o->greyRect(o->userData, 0x86, 0x134, 0x1aa, 0x16, 0);
        return;
    }
    if (p->treasury < p->festivalSmallCost) {
        o->greyRect(o->userData, 0x86, 0xf8, 0x1aa, 0x16, 0);
    }
    if (p->treasury < p->festivalLargeCost) {
        o->greyRect(o->userData, 0x86, 0x116, 0x1aa, 0x16, 0);
    }
    if (p->treasury < p->festivalGrandCost || p->festivalGrandUnavailable != 0) {
        o->greyRect(o->userData, 0x86, 0x134, 0x1aa, 0x16, 0);
    }
}
