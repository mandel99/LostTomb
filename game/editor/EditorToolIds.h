#pragma once

/* The map editor brushes and point tools. They share the construction tool
   cell with the building types, at ids no building uses in the game. */
typedef enum EditorTool {
    EditorToolClear = 116,
    EditorToolTrees = 117,
    EditorToolWater = 118,
    EditorToolEarthquakePoint = 119,
    EditorToolShrub = 120,
    EditorToolMeadow = 122,
    EditorToolRaiseLand = 123,
    EditorToolLowerLand = 124,
    EditorToolRoad = 125,
    EditorToolInvasionPoint = 126,
    EditorToolEntryPoint = 127,
    EditorToolExitPoint = 128,
    EditorToolAccessRamp = 129,
    EditorToolRiverEntry = 130,
    EditorToolRiverExit = 131,
    EditorToolFishingPoint = 132,
    EditorToolHerdPoint = 133,
    EditorToolFloodplain = 134,
    EditorToolCanal = 135,
    EditorToolPredatorPoint = 139,
    EditorToolRock = 163,
    EditorToolOreRock = 164,
    EditorToolSecondOreRock = 165,
    EditorToolThirdOreRock = 166,
    EditorToolMarsh = 197,
    EditorToolDune = 198,
    EditorToolLandingPoint = 214,
    EditorToolMonumentRock = 223
} EditorTool;

/* The editor sidebar button that chose the tool (0x00605A30). The status
   panel prints its name and the build menu splits one button into several
   tools. */
typedef enum EditorAction {
    EditorActionClear = 0,
    EditorActionTrees = 1,
    EditorActionWater = 2,
    EditorActionEarthquakePoint = 3,
    EditorActionShrub = 4,
    EditorActionRock = 5,
    EditorActionMeadow = 6,
    EditorActionElevation = 7,
    EditorActionBrushSize = 8,
    EditorActionAccessRamp = 9,
    EditorActionRoad = 10,
    EditorActionRaiseLand = 11,
    EditorActionLowerLand = 12,
    EditorActionInvasionPoint = 13,
    EditorActionEntryExit = 14,
    EditorActionEntryPoint = 15,
    EditorActionExitPoint = 16,
    EditorActionRiver = 17,
    EditorActionRiverEntry = 18,
    EditorActionRiverExit = 19,
    EditorActionNatives = 20,
    EditorActionNativeHut = 21,
    EditorActionNativeMeeting = 22,
    EditorActionNativeCrops = 23,
    EditorActionFishingPoint = 24,
    EditorActionHerdPoint = 25,
    EditorActionFloodplain = 26,
    EditorActionIrrigationDitch = 27,
    EditorActionPredatorPoint = 28,
    EditorActionMarsh = 29,
    EditorActionDune = 30,
    EditorActionLandingPoint = 31,
    EditorActionPredators = 32,
    EditorActionMonumentRock = 33
} EditorAction;
