#pragma once
#include "scenario/PlayerRecord.h"

#include <stdint.h>

/* Burial provisions dialog (window 0x4C) of the monuments overseer
   (MonumentsOverseerBurialGoods). */
enum {
    BurialGoodsKindCount = 36,
    /* The player record (CityRecord) keeps the dialog's
       burialGoodsResource (EA41EC), burialGoodsDelivered (EA41F0),
       burialGoodsAmount (EA41F4) and resourcesStored (EA6160, 100 per load). */
    /* Popups of the opener (0x004264D0 with the callback 0x0051F780). */
    BurialGoodsPopupNotEnough = 0x1e,
    BurialGoodsPopupAllDelivered = 0x20
};

typedef struct MonumentsOverseerBurialGoodsContext {
    CityRecord *player;              /* EA1870 + current * 0x49D8 */
    const int32_t *required;      /* 0x00784DE8, 36 resources */
    int32_t *delivered;           /* 0x00784E78, 36 resources */
    uint8_t *currentWindow;      /* 0x00E38DDA */
    uint8_t *redrawRequested;    /* 0x00E38DCA */
    const uint8_t *leftPressed;  /* 0x00E38E03 */
    int32_t buttonParameter;     /* 0x00D3B198 */
    void *userData;
    void (*popupOpen)(void *userData, uint32_t key, uint32_t mode); /* 0x004264D0 */
} MonumentsOverseerBurialGoodsContext;

/* The send button 0x0040B1F0. The four royal tomb progress methods take the
   building and an optional statistics block; the native receivers are the tomb
   objects 0x006F9320, 0x006F5648, 0x006DE9E0 and 0x006E9188. */
struct BuildingTypeRecord;
typedef struct MonumentsOverseerBurialGoodsSendContext {
    MonumentsOverseerBurialGoodsContext dialog;
    int32_t playerId;                          /* 0x00EAAC28 */
    struct BuildingTypeRecord *buildings; /* 0x007999D8, stride 0x108 */
    const int32_t *buildingCount;              /* 0x0078D790 */
    void *userData;
    int32_t (*withdraw)(void *userData, int32_t player, int32_t resource,
        int32_t amount);                                              /* 0x0045B4D0 */
    uint8_t (*resourcesComplete)(void *userData);                   /* 0x004EA930 */
    int32_t (*smallTombProgress)(void *userData, int32_t building,
        int32_t *statistics);                                         /* 0x00545740 */
    int32_t (*mediumTombProgress)(void *userData, int32_t building,
        int32_t *statistics);                                         /* 0x00558BE0 */
    int32_t (*largeTombProgress)(void *userData, int32_t building,
        int32_t *statistics);                                         /* 0x00555E80 */
    int32_t (*grandTombProgress)(void *userData, int32_t building,
        int32_t *statistics);                                         /* 0x0054F470 */
    void (*tombUpdateMap)(void *userData, int32_t building);       /* 0x005468D0 */
    void (*mapRefresh)(void *userData);                             /* 0x004DEA50 */
} MonumentsOverseerBurialGoodsSendContext;

/* 0x0040B1F0: send the chosen amount; once every provision is delivered, mark
   finished royal tombs complete and redraw their map images. */
void MonumentsOverseerBurialGoodsConsumeGoods(const MonumentsOverseerBurialGoodsSendContext *c);

/* 0x0040CD30: the resource of the n-th required provision (1-based), else 0. */
int32_t MonumentsOverseerBurialGoodsResourceAt(const int32_t *required, int32_t n);
/* 0x0040AE00: show window 0x4C. */
void MonumentsOverseerBurialGoodsShow(uint8_t *currentWindow, uint8_t *redrawRequested);
/* 0x0040CD70: open the dialog for provision row buttonParameter. */
void MonumentsOverseerBurialGoodsOpen(const MonumentsOverseerBurialGoodsContext *c);
/* 0x0040B380: back to the monuments page, restoring the delivered amount. */
void MonumentsOverseerBurialGoodsBack(const MonumentsOverseerBurialGoodsContext *c);
/* 0x0040B3B0: choose all that is still needed, at most the stored loads. */
void MonumentsOverseerBurialGoodsSelectAll(const MonumentsOverseerBurialGoodsContext *c);
/* 0x0040B420 and 0x0040B4B0: the amount arrows. */
void MonumentsOverseerBurialGoodsIncrease(const MonumentsOverseerBurialGoodsContext *c);
void MonumentsOverseerBurialGoodsDecrease(const MonumentsOverseerBurialGoodsContext *c);
