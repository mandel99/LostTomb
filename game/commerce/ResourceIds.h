#pragma once

/* The game's resource (goods) ids: the walker record resourceId, the
   storage, trade and production resource indexes. Names follow
   Pharaoh_Text.eng group 23 (one resource name per id; 27 is "Unused12",
   36 the deben and 37 the troops). */
typedef enum ResourceId {
    ResourceNone = 0,
    Grain = 1,
    Meat = 2,
    Lettuce = 3,
    Chickpeas = 4,
    Pomegranates = 5,
    Figs = 6,
    Fish = 7,
    GameMeat = 8,
    Straw = 9,
    Weapons = 10,
    Clay = 11,
    Bricks = 12,
    Pottery = 13,
    Barley = 14,
    Beer = 15,
    Flax = 16,
    Linen = 17,
    Gems = 18,
    LuxuryGoods = 19,
    Wood = 20,
    Gold = 21,
    Reeds = 22,
    Papyrus = 23,
    PlainStone = 24,
    Limestone = 25,
    Granite = 26,
    UnusedResource = 27,
    Chariots = 28,
    Copper = 29,
    Sandstone = 30,
    Oil = 31,
    Henna = 32,
    Paint = 33,
    Lamps = 34,
    Marble = 35,
    Deben = 36,
    Troops = 37,
    ResourceFoodEnd = 9,      /* first id past the foods */
    ResourceStorableEnd = 36  /* first id past the goods a yard stores */
} ResourceId;
