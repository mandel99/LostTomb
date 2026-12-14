#pragma once

/* The raw material of a workshop, guild or service building, which fills the
   input words of its record. The stock rebuild turns each into a resource. */
typedef enum WorkshopInput {
    WorkshopInputNone = 0,
    WorkshopInputFlax = 1,
    WorkshopInputPlainStone = 3,
    WorkshopInputWood = 4,
    WorkshopInputClay = 5,
    WorkshopInputLimestone = 6,
    WorkshopInputBricks = 7,
    WorkshopInputWeapons = 8,
    WorkshopInputBarley = 9,
    WorkshopInputGems = 10,
    WorkshopInputReeds = 11,
    WorkshopInputPapyrus = 12,
    WorkshopInputStraw = 13,
    WorkshopInputChariots = 14,
    WorkshopInputGold = 15,
    WorkshopInputLinen = 16,
    WorkshopInputCopper = 17,
    WorkshopInputSandstone = 18,
    WorkshopInputBeer = 19,
    WorkshopInputHenna = 20,
    WorkshopInputMeat = 21,
    WorkshopInputGameMeat = 22,
    WorkshopInputOil = 23,
    WorkshopInputPottery = 24,
    WorkshopInputPaint = 25,
    WorkshopInputLamps = 26
} WorkshopInput;
