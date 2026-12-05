#ifndef PHARAOH_UI_MESSAGE_IDS_H
#define PHARAOH_UI_MESSAGE_IDS_H

/* City message ids: the record of Pharaoh_MM.eng that
   pharaoh_city_message_post files. Names follow the Pharaoh: A reference
   notification keys where one exists; every meaning is checked against the
   record's title and text in the original Pharaoh_MM.eng. "Major" and
   "Minor" follow the native god dispatch that posts the message. */
typedef enum PharaohMessageId {
    MessagePopulationMilestone500 = 101, /* Population milestone (500; +1 per milestone); reference Events/#Notif_PopulationMilestone */
    MessageDebt = 116, /* Debt!; reference Events/#Notif_Debt */
    MessageOutOfMoney = 117, /* Out of money!; reference Events/#Notif_OutOfMoney */
    MessageDebtAnniversary = 121, /* Debt anniversary; reference Events/#Notif_DebtAnniversary */
    MessageRequest = 130, /* request template; reference Events/#Request_DetailsTitle */
    MessageTextTemplate = 131, /* untitled type-2 text supplied by the caller */
    MessageInvasionWarning = 133, /* untitled type-2 invasion text; reference NotificationType.Invasion */
    MessageInsufficientWorkforce = 136, /* Employees needed; reference Events/#Notif_InsufficientWorkforce */
    MessageFestivalStartSmall = 137, /* Common festival; reference Religion/#Festival_Start_Small */
    MessageFestivalStartLavish = 138, /* Lavish festival; reference Religion/#Festival_Start_Lavish */
    MessageFestivalStartGrand = 139, /* Grand festival; reference Religion/#Festival_Start_Grand */
    MessageWrathMajorOsirisNoFlood = 140, /* Wrath of Osiris: next flood much worse or none; reference Religion/#Wrath_Major_Osiris_NoFlood */
    MessageWrathPtahIndustryFail = 141, /* Wrath of Ptah: no industries to punish; reference Religion/#Wrath_Minor_Ptah_IndustryFail */
    MessageWrathMajorPtahIndustry = 142, /* Wrath of Ptah: destroyed industrial buildings; reference Religion/#Wrath_Minor_Ptah_Industry */
    MessageWrathMinorSethFortFail = 143, /* Wrath of Seth: no military assets */
    MessageWrathMajorBastHouses = 144, /* Wrath of Bast: leveled some of the best houses */
    MessageBlessingMajorPtahStorageFail = 145, /* A blessing from Ptah: no storage yard with room; reference Religion/#Blessing_Major_Ptah_StorageFail */
    MessageMonumentFinished = 146, /* untitled type-2 monument text; reference Events/#Notif_Finished */
    MessageWrathMajorOsirisLocusts = 147, /* Wrath of Osiris: plague of locusts */
    MessageWrathMajorPtahFrogs = 148, /* Wrath of Ptah: plague of frogs */
    MessageWrathMajorSethHailstorm = 149, /* Wrath of Seth: hailstorm */
    MessageEgyptianCitySaved = 262, /* event template; reference Events/#EgyptianCitySaved */
    MessageDistantBattleWon = 263, /* event template; reference Events/#DistantBattleWon */
    MessageTradeLandProblem = 264, /* "see eventmsg.txt" template: land trade route problem */
    MessageTradeSeaProblem = 265, /* event template: sea trade route problem */
    MessageCityUnderSiege = 266, /* event template: Egyptian city under siege */
    MessageWagesRaised = 267, /* "see eventmsg.txt" template: Kingdom wages raised */
    MessageWagesLowered = 268, /* "see eventmsg.txt" template: Kingdom wages lowered */
    MessageContaminatedWater = 269, /* "see eventmsg.txt" template: contaminated water */
    MessageGoldMineCollapse = 270, /* "see eventmsg.txt" template: gold mine collapse */
    MessageFloodedClayPit = 271, /* Flooded Clay Pit */
    MessageMilitaryRequest = 272, /* event template: request for troops */
    MessageTradeIncreases = 273, /* "see eventmsg.txt" template: partner trades more */
    MessageTradeDecreases = 274, /* "see eventmsg.txt" template: partner trades less */
    MessageFestivalRequest = 275, /* event template: festival request */
    MessageConstructionRequest = 276, /* event template: construction request */
    MessagePriceIncrease = 277, /* "see eventmsg.txt" template: price rises */
    MessagePriceDecrease = 278, /* "see eventmsg.txt" template: price falls */
    MessageKingdomRoadBlocked = 279, /* Kingdom Road blocked; reference Events/#Notif_KingdomRoadBlocked */
    MessageWrathMajorRaKingdom = 280, /* Wrath of Ra: reputation severely lowered; reference Religion/#Wrath_Major_Ra_Kingdom */
    MessageWrathMajorSethNavy = 281, /* Wrath of Seth: destroys all ships; reference Religion/#Wrath_Major_Seth_Navy */
    MessageTroopsReturnDefeated = 287, /* Company returns; reference Events/#Notif_TroopsReturnDefeated */
    MessageTroopsReturnVictorious = 288, /* Heroes return!; reference Events/#Notif_TroopsReturnVictorious */
    MessageWrathMinorOsirisDestroyFarm = 290, /* Osiris is upset: next flood destroys farms; reference Religion/#Wrath_Major_Osiris_DestroyFarm */
    MessageWrathMinorRaKingdom = 291, /* Ra is upset: reputation lowered; reference Religion/#Wrath_Minor_Ra_Kingdom */
    MessageWrathMinorPtahStorage = 292, /* Ptah is upset: destroys a storage yard; reference Religion/#Wrath_Major_Ptah_Storage */
    MessageWrathMinorSethFort = 293, /* Seth is upset: destroys the best company and its fort; reference Religion/#Wrath_Minor_Seth_Fort */
    MessageWrathMinorBastPlague = 294, /* Bast is upset: plague; reference Religion/#Wrath_Minor_Bast_Plague */
    MessageBlessingMajorOsirisDoubleHarvest = 295, /* A blessing from Osiris: double harvest; reference Religion/#Blessing_Major_Osiris_DoubleHarvest */
    MessageBlessingMajorRaTrade = 296, /* A blessing from Ra: exports sell for more; reference Religion/#Blessing_Major_Ra_Trade */
    MessageBlessingMajorPtahStorage = 297, /* A blessing from Ptah: storage yard filled; reference Religion/#Blessing_Major_Ptah_Storage */
    MessageBlessingMajorSethKill = 298, /* A blessing from Seth: strikes down the next invader; reference Religion/#Blessing_Major_Seth_Kill */
    MessageBlessingMajorBastFullHouses = 299, /* A blessing from Bast: houses filled; reference Religion/#Blessing_Major_Bast_FullHouses */
    MessageCompliancePossibleDebens = 309, /* Compliance now possible (debens); reference Events/#Notif_CompliancePossible_Content_Debens */
    MessageDefeat = 311, /* Defeat!; reference Events/#Defeat */
    MessageCompliancePossibleResources = 314, /* Compliance now possible (storage yards); reference Events/#Notif_CompliancePossible_Content_Resources */
    MessageKingdomRoadCleared = 315, /* Kingdom road obstructed: construction demolished */
    MessageBlessingMinorOsirisFlood = 321, /* A small blessing from Osiris: better flood; reference Religion/#Blessing_Minor_Osiris */
    MessageBlessingMinorRaKingdom = 322, /* A Minor blessing from Ra: reputation raised; reference Religion/#Blessing_Minor_Ra_Kingdom */
    MessageBlessingMinorPtahStock = 323, /* A Minor blessing from Ptah: workshops stocked; reference Religion/#Blessing_Minor_Ptah_Stock */
    MessageBlessingMinorSethProtect = 324, /* A Minor blessing from Seth: soldiers protected; reference Religion/#Blessing_Minor_Seth_Protect */
    MessageBlessingMinorBastFestival = 325, /* A small blessing from Bast: festival; reference Religion/#Blessing_Minor_Bast_Festival */
    MessageBlessingMajorRaKingdom = 329, /* A blessing from Ra: reputation raised; reference Religion/#Blessing_Major_Ra_Kingdom */
    MessageFamineRequest = 330, /* event template: famine relief request */
    MessageBlessingMinorRaTrade = 331, /* A minor blessing from Ra: partners trade more; reference Religion/#Blessing_Minor_Ra_Trade */
    MessageWrathMajorRaTrade = 332, /* Wrath of Ra: partners trade far less */
    MessageWrathMajorRaNoTrade = 333, /* Wrath of Ra: no trade for a year */
    MessageWrathMinorRaTrade = 334, /* Ra is Upset!: partners trade less; reference Religion/#Wrath_Minor_Ra_Trade */
    MessageCityFellToEnemy = 338, /* event template: Egyptian city fell */
    MessageCityConquered = 339, /* event template: city conquered */
    MessageBlessingMajorOsirisPerfectFlood = 340, /* Osiris Blesses you: much better flood; reference Religion/#Blessing_Major_Osiris_PerfectFlood */
    MessageWrathMinorOsirisWorstFlood = 341, /* Wrath of Osiris: poorer flood; reference Religion/#Wrath_Minor_Osiris_WorstFlood */
    MessageFloodQualityMediocre = 342, /* Nilometer prediction: mediocre (gods off); reference Events/#Flood_Quality_Mediocre */
    MessageFloodQualityPoor = 343, /* Nilometer prediction: poor (gods off) */
    MessageFloodQualityNone = 344, /* Nilometer prediction: no inundation */
    MessageFloodQualityPoorOsiris = 345, /* Nilometer prediction: poor, beseech Osiris */
    MessageFloodQualityMediocreOsiris = 346, /* Nilometer prediction: mediocre, Osiris; reference Events/#Flood_Quality_Mediocre_Osiris */
    MessageFloodQualityGood = 347, /* Nilometer prediction: good */
    MessageFloodQualityExcellent = 348, /* Nilometer prediction: excellent */
    MessageFloodQualityPerfect = 349, /* Nilometer prediction: perfect */
    MessagePlagueOfLocusts = 483, /* Plague of Locusts */
    MessagePlagueOfFrogs = 484, /* Plague of Frogs */
    MessageHailstorm = 485, /* Hailstorm */
    MessageRiverOfBlood = 486, /* River of Blood */
    MessageCrimeWave = 491, /* Crime Wave */
    MessageMummyAttack = 496 /* Mummy Attacks! */
} PharaohMessageId;

#endif
