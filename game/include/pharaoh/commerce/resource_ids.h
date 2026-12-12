#ifndef PHARAOH_COMMERCE_RESOURCE_IDS_H
#define PHARAOH_COMMERCE_RESOURCE_IDS_H

/* The game's resource (goods) ids: the walker record resource_id, the
   storage, trade and production resource indexes. Names follow
   Pharaoh_Text.eng group 23 (one resource name per id; 27 is "Unused12",
   36 the deben and 37 the troops). */
typedef enum PharaohResourceId {
    ResourceNone = 0,
    ResourceGrain = 1,
    ResourceMeat = 2,
    ResourceLettuce = 3,
    ResourceChickpeas = 4,
    ResourcePomegranates = 5,
    ResourceFigs = 6,
    ResourceFish = 7,
    ResourceGameMeat = 8,
    ResourceStraw = 9,
    ResourceWeapons = 10,
    ResourceClay = 11,
    ResourceBricks = 12,
    ResourcePottery = 13,
    ResourceBarley = 14,
    ResourceBeer = 15,
    ResourceFlax = 16,
    ResourceLinen = 17,
    ResourceGems = 18,
    ResourceLuxuryGoods = 19,
    ResourceWood = 20,
    ResourceGold = 21,
    ResourceReeds = 22,
    ResourcePapyrus = 23,
    ResourcePlainStone = 24,
    ResourceLimestone = 25,
    ResourceGranite = 26,
    ResourceUnused27 = 27,
    ResourceChariots = 28,
    ResourceCopper = 29,
    ResourceSandstone = 30,
    ResourceOil = 31,
    ResourceHenna = 32,
    ResourcePaint = 33,
    ResourceLamps = 34,
    ResourceMarble = 35,
    ResourceDeben = 36,
    ResourceTroops = 37
} PharaohResourceId;

#endif
