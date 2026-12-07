#ifndef PHARAOH_UI_MILITARY_ADVISOR_H
#define PHARAOH_UI_MILITARY_ADVISOR_H

#include "pharaoh/ui/window_draw_operations.h"

/* Scenario request list 0x00785D70 walked through 0x0044BAF0 (thiscall);
   request WORD +0 id, +4 type, +0x1C city, +0x30 state. */
typedef struct PharaohRequestListOperations {
    void *user_data;
    const uint8_t *(*next)(void *, const uint8_t *previous);   /* 0x0044BAF0 */
    uint8_t (*is_enabled)(void *, const uint8_t *request);      /* 0x0044D4C0 */
} PharaohRequestListOperations;

/* Native 0x00521AA0: first id and count of enabled type-0x25 requests whose
   city (0..49, records 0x007770F0 stride 0x144, BYTE +0) is or is not of kind 2. */
void pharaoh_military_requests_scan(const PharaohRequestListOperations *requests,
    const uint8_t *cities, int32_t *first_other, int32_t *first_kind2,
    int32_t *count_other, int32_t *count_kind2);
/* Native 0x00521A60: report whether any of each kind exist. */
void pharaoh_military_requests_present(const PharaohRequestListOperations *requests,
    const uint8_t *cities, uint8_t *any_other, uint8_t *any_kind2);

typedef struct PharaohMilitaryAdvisorContext {
    const PharaohWindowGlobals *g;
    const PharaohWindowDrawOperations *o;
    const PharaohRequestListOperations *requests;
    const uint8_t *cities;            /* 0x007770F0 */
    const uint8_t *players;           /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;   /* 0x00EAAC28 */
    uint8_t *formations;              /* 0x00BCB9C8, stride 0x90 */
    int32_t *formation_count;         /* 0x00F53DD4 */
    const int32_t *portrait_image;    /* 0x00F5681C */
    const int32_t *bullet_image;      /* 0x00F5690C */
    const int32_t *standard_image, *ship_standard_image; /* 0x00F56814/0x00F56434 */
    const int32_t *button_image;      /* 0x00F56834 */
    const int32_t *morale_image;      /* 0x00F5642C */
    const int32_t *footer_image;      /* 0x00F5643C */
    const char *space_text; /* 0x0057C048 " " */
    const int16_t *return_rect, *recall_rect; /* 0x005C4EC8/0x005C4EE4 */
    uint8_t *recall_shown;            /* 0x005F8518 */
    /* Navy page. */
    uint8_t *walkers;                 /* 0x00BCD5F8, stride 0x184 */
    const uint8_t *buildings;         /* 0x007999D8, stride 0x108 */
    int32_t *ship_count;              /* 0x00F53DD0 */
    const int32_t *ship_image;        /* 0x00F56694 */
    int32_t *water_x, *water_y;       /* 0x00D3B4E4/0x00D3B4E0 */
    const int16_t *navy_return_rect, *navy_recall_rect; /* 0x005C50F8/0x005C5114 */
    void *user_data;
    int32_t (*active_formation_count)(void *);              /* 0x004B78F0 */
    int32_t (*nth_active_formation)(void *, int32_t index); /* 0x004B78B0 */
    int32_t (*formation_on_ship)(void *, int32_t formation);/* 0x0040B5E0 */
    int32_t (*invasion_running)(void *);                    /* 0x00446610 */
    void (*amount)(void *, int32_t group, int32_t entry, int32_t value, int32_t x,
        int32_t y, int32_t font, uint16_t color);           /* 0x004CCC30 */
    void (*multiline)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font, uint16_t color, int32_t origin_x,
        int32_t origin_y);                                  /* 0x004D6160 */
    int32_t (*nth_ship)(void *, int32_t index);             /* 0x004BC620 */
    int32_t (*crew_text)(void *, int32_t walker);           /* 0x0050FC70 */
    int32_t (*hull_text)(void *, int32_t walker);           /* 0x0050FC10 */
    void (*water_tile_next_to)(void *, int32_t x, int32_t y, int32_t size); /* 0x004806C0 */
} PharaohMilitaryAdvisorContext;

/* Native 0x00521B50: military advisor page (group 0x33). */
void pharaoh_military_advisor_draw(const PharaohMilitaryAdvisorContext *c);
/* Native 0x00522A60: focus borders of the legion buttons and footer buttons. */
void pharaoh_military_advisor_draw_foreground(const PharaohMilitaryAdvisorContext *c);
/* Native 0x00522D80: ship stands on the water tile next to its home dock
   (D3B4E4/E0 are preserved around 0x004806C0). */
uint8_t pharaoh_navy_advisor_ship_is_docked(
    const PharaohMilitaryAdvisorContext *c, int32_t walker);
/* Native 0x00522E10 (navy advisor page) and 0x00523BB0 (its foreground). */
void pharaoh_navy_advisor_draw(const PharaohMilitaryAdvisorContext *c);
void pharaoh_navy_advisor_draw_foreground(const PharaohMilitaryAdvisorContext *c);

#endif
