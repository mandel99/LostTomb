#pragma once

/* The open group of the build menu: a row of 30 building types in the menu
   table. The editor groups list choices instead of types. */
typedef enum BuildMenuGroup {
    MenuRocks = 0,
    MenuHousing = 1,
    MenuClearLand = 2,
    MenuRoads = 3,
    MenuFood = 4,
    MenuWaterAndHealth = 5,
    MenuReligion = 6,
    MenuEducation = 7,
    MenuEntertainment = 8,
    MenuMunicipal = 9,
    MenuIndustry = 10,
    MenuMilitary = 11,
    MenuStorage = 12,
    MenuEditorHouses = 13,
    MenuBrushSize = 14,
    MenuEntryExit = 15,
    MenuElevation = 16,
    MenuInvasionPoints = 17,
    MenuRiverEntryExit = 18,
    MenuNatives = 19,
    MenuFarms = 20,
    MenuRawMaterials = 21,
    MenuGuilds = 22,
    MenuTemples = 23,
    MenuTempleComplexes = 24,
    MenuForts = 25,
    MenuAnimalPoints = 26,
    MenuWaterTerrain = 27,
    MenuMonuments = 28,
    MenuShrines = 29,
    MenuMudDefenses = 30,
    MenuBrickDefenses = 31,
    MenuStoneDefenses = 32,
    MenuWaterCrossings = 34,
    MenuBeautification = 35,
    MenuComplexUpgrades = 36,
    MenuPredatorPoints = 37
} BuildMenuGroup;

/* Menu rows that open a further group instead of choosing a building. They
   share the number space of the building types. */
typedef enum BuildMenuRow {
    SubmenuFarms = 2,
    SubmenuRawMaterials = 3,
    SubmenuGuilds = 4,
    WaterLiftTool = 7,
    SubmenuBeautification = 91,
    SubmenuTemples = 96,
    SubmenuTempleComplexes = 97,
    SubmenuReserved137 = 137,
    SubmenuShrines = 150,
    SubmenuMudDefenses = 174,
    SubmenuBrickDefenses = 175,
    SubmenuStoneDefenses = 176
} BuildMenuRow;
