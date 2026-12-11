#ifndef PHARAOH_UI_ADVISOR_PLAYER_FIELDS_H
#define PHARAOH_UI_ADVISOR_PLAYER_FIELDS_H

#include "pharaoh/ui/window_ids.h"

/* Byte offsets in the player record (EA1870 + player * 0x49D8). Names come from
   existing typed views where one exists; otherwise from the advisor code that reads
   them, with the offset kept in the name when only its use is known. */
enum PharaohAdvisorPlayerField {
    PHARAOH_PLAYER_TREASURY = 0x000c,
    PHARAOH_PLAYER_CITY_SENTIMENT = 0x0010,       /* summary row 1 */
    PHARAOH_PLAYER_HEALTH = 0x0018,
    PHARAOH_PLAYER_POPULATION = 0x0024,
    PHARAOH_PLAYER_MIGRATION_0038 = 0x0038,       /* summary row 2 condition */
    PHARAOH_PLAYER_MIGRATION_2728 = 0x2728,       /* summary row 2 condition */
    PHARAOH_PLAYER_MIGRATION_PERCENTAGE = 0x272c,
    PHARAOH_PLAYER_MIGRATION_NEWCOMERS = 0x273c,
    PHARAOH_PLAYER_MIGRATION_STATE = 0x2740,
    PHARAOH_PLAYER_TRADE_MODE = 0x2826,           /* WORD per resource */
    PHARAOH_PLAYER_TRADE_AMOUNT = 0x286e,         /* WORD per resource, hundreds */
    PHARAOH_PLAYER_INDUSTRY_OFF = 0x28b6,         /* WORD per resource */
    PHARAOH_PLAYER_FOOD_STORED_296C = 0x296c,     /* summary row 4 */
    PHARAOH_PLAYER_STOCKPILED = 0x2a88,           /* DWORD per resource */
    PHARAOH_PLAYER_FOOD_KINDS_2B18 = 0x2b18,      /* summary row 4 */
    PHARAOH_PLAYER_UNEMPLOYMENT_PERCENTAGE = 0x2bfc,
    PHARAOH_PLAYER_WORKERS_NEEDED = 0x2c04,
    PHARAOH_PLAYER_FINANCE_2C3C = 0x2c3c,         /* summary row 8, four DWORDs */
    PHARAOH_PLAYER_FINANCE_2C40 = 0x2c40,
    PHARAOH_PLAYER_FINANCE_2C44 = 0x2c44,
    PHARAOH_PLAYER_FINANCE_2C48 = 0x2c48,
    PHARAOH_PLAYER_FINANCE_2CBC = 0x2cbc,         /* compared with the treasury */
    PHARAOH_PLAYER_GOD_MOODS = 0x4390,            /* five signed BYTEs */
    PHARAOH_PLAYER_MIGRATION_REASON = 0x4410,
    PHARAOH_PLAYER_FESTIVAL_GOD_CHOICE = 0x44f0,  /* dialog selection */
    PHARAOH_PLAYER_FESTIVAL_SIZE_CHOICE = 0x44f4, /* dialog selection 1..3 */
    PHARAOH_PLAYER_FESTIVAL_SIZE = 0x44f8,        /* planned festival, 0 = none */
    PHARAOH_PLAYER_FESTIVAL_MONTHS_LEFT = 0x44fc,
    PHARAOH_PLAYER_FESTIVAL_GOD = 0x4500,
    PHARAOH_PLAYER_FESTIVAL_SMALL_COST = 0x4504,
    PHARAOH_PLAYER_FESTIVAL_LARGE_COST = 0x4508,
    PHARAOH_PLAYER_FESTIVAL_GRAND_COST = 0x450c,
    PHARAOH_PLAYER_FESTIVAL_GRAND_BEER = 0x4510,
    PHARAOH_PLAYER_FESTIVAL_GRAND_UNAVAILABLE = 0x4514,
    PHARAOH_PLAYER_FESTIVAL_WAIT_A = 0x4528,
    PHARAOH_PLAYER_FESTIVAL_WAIT_B = 0x452c,
    PHARAOH_PLAYER_SENTIMENT_ADVICE_4540 = 0x4540, /* summary row 1 advice */
    PHARAOH_PLAYER_LABOR_NEEDED = 0x45ac,
    PHARAOH_PLAYER_ENEMIES = 0x4634,
    PHARAOH_PLAYER_KINGDOM_SOLDIERS = 0x4644,
    PHARAOH_PLAYER_EMPIRE_SERVICE_LEGIONS = 0x466d, /* BYTE, cleared by a request row */
    PHARAOH_PLAYER_SOLDIERS = 0x4678,
    PHARAOH_PLAYER_FESTIVAL_SPENT = 0x4758,       /* festival costs are added here */
    PHARAOH_PLAYER_CRIME_4760 = 0x4760,           /* summary row 9 */
    PHARAOH_PLAYER_ADVICE_ADVISOR = 0x4768,       /* advisor button of window 0x4F */
    PHARAOH_PLAYER_FESTIVAL_SQUARE_X = 0x47a0,
    PHARAOH_PLAYER_FESTIVAL_SQUARE_Y = 0x47a4,
    PHARAOH_PLAYER_FESTIVAL_SQUARE_PLACED = 0x4814, /* WORD */
    PHARAOH_PLAYER_RESOURCE_SCROLL = 0x4834,
    PHARAOH_PLAYER_STORED = 0x48f0,               /* DWORD per resource */
    PHARAOH_PLAYER_RA_MODIFIERS = 0x4984          /* three WORDs */
};

#endif
