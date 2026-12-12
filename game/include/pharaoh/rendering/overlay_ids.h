#ifndef PHARAOH_RENDERING_OVERLAY_IDS_H
#define PHARAOH_RENDERING_OVERLAY_IDS_H

/* The game's city overlay ids (the current overlay word). Names follow
   Pharaoh_Text.eng group 14, the overlay menu, one name per id; ids 1-3
   and 5-7 are menu headings the tooltip rejects. Overlay 21 (text
   "Dentist") shows the dentist walker and the house dentist access that
   walker fills; 22 ("Physician") shows the physician walker, which also
   gives the plague protection the disease overlay reports. 32 repeats
   "Problems": no overlay menu row or submenu (0x00409DA0 tables) selects
   it, no native code compares the overlay word with it and every overlay
   switch sends it to its default arm. */
typedef enum PharaohOverlayId {
    OverlayNone = 0,
    OverlayRisksMenu = 1,
    OverlayWaterMenu = 2,
    OverlayEntertainmentMenu = 3,
    OverlayReligion = 4,
    OverlayEducationMenu = 5,
    OverlayHealthMenu = 6,
    OverlayAdministrationMenu = 7,
    OverlayFire = 8,
    OverlayDamage = 9,
    OverlayCrime = 10,
    OverlayEntertainment = 11,
    OverlayJuggler = 12,
    OverlayMusician = 13,
    OverlayDancer = 14,
    OverlaySenetPlayers = 15,
    OverlayZookeepers = 16,
    OverlayEducation = 17,
    OverlayScribalSchools = 18,
    OverlayLibrary = 19,
    OverlayWaterCrossings = 20,
    OverlayDentist = 21,
    OverlayPhysician = 22,
    OverlayApothecary = 23,
    OverlayMortuary = 24,
    OverlayTaxIncome = 25,
    OverlayBazaarAccess = 26,
    OverlayDesirability = 27,
    OverlayFertility = 28,
    OverlayLabor = 29,
    OverlayNative = 30,
    OverlayProblems = 31,
    OverlayUnusedProblems = 32,
    OverlayGrain = 33,
    OverlayChickpeas = 34,
    OverlayPomegranates = 35,
    OverlayFigs = 36,
    OverlayMeat = 37,
    OverlayGame = 38,
    OverlayPottery = 39,
    OverlayJewelry = 40,
    OverlayLinen = 41,
    OverlayBeer = 42,
    OverlayDisease = 43,
    OverlayInfectedHousing = 44,
    OverlayWater = 45,
    OverlayEmptyHousing = 46,
    OverlayIrrigation = 47,
    OverlayMalaria = 48,
    OverlayCityDefenses = 49,
    OverlayMagistrate = 50,
    OverlayHideCliffs = 51
} PharaohOverlayId;

#endif
