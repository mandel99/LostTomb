#ifndef PHARAOH_POPULATION_HOUSE_FREEZE_IDS_H
#define PHARAOH_POPULATION_HOUSE_FREEZE_IDS_H
/* The houses-frozen DWORD 0x00978D70. No code writes it; it arrives with
   the saved scene. Its four readers: the fire and collapse risk update
   0x00468B70 returns at once for 1, the sidebar build button 0x00403D70
   opens build menu category 13 instead of 1 for 1, the migrant update
   0x00489CA0 turns an emptied house into a vacant lot only for 0, and the
   selected house refresh 0x004539A0 redraws the house only while it is
   set. */
typedef enum PharaohHousesFrozen {
    HousesThawed = 0,
    HousesFrozen = 1
} PharaohHousesFrozen;
#endif
