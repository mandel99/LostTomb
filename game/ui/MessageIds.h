#pragma once

/* City message ids: the record of Pharaoh_MM.eng that
   CityMessagePost files. Each name is the record title ("MM"), with
   words from its text where titles repeat; untitled event records take the
   event name from Pharaoh_Text.eng ("TXT group/line") or say what the
   caller supplies. */
typedef enum MessageId {
    MessageFirstPopulationMilestone = 100, /* MM "Population milestone": 100 people */
    MessagePopulationMilestone = 101, /* MM "Population milestone" (500; +1 per milestone) */
    MessageForeignArmyMonthsAway = 113, /* invasion text: foreign or Bedouin army in 1 or 6 months */
    MessageShipAground = 114, /* MM "Ship aground" */
    MessageAdditionalFunds = 115, /* MM "Out of money!": additional funds granted */
    MessageDebt = 116, /* MM "Debt!" */
    MessageOutOfMoney = 117, /* MM "Out of money!" */
    MessageForeignArmyYearAway = 118, /* invasion text: foreign or Bedouin army in 12 months */
    MessageForeignArmyYearsAway = 119, /* invasion text: foreign or Bedouin army in 24 months */
    MessageAttackCalledOff = 120, /* MM "Attack called off" */
    MessageDebtAnniversary = 121, /* MM "Debt anniversary" */
    MessageBarbariansAttack = 122, /* MM "Barbarians attack!" */
    MessageLegionAttacks = 123, /* MM "Legion attacks" */
    MessagePharaohArmyMonthsAway = 124, /* invasion text: Pharaoh's army in 1 or 6 months */
    MessagePharaohArmyYearAway = 125, /* invasion text: Pharaoh's army in 12 months */
    MessagePharaohArmyYearsAway = 126, /* invasion text: Pharaoh's army in 24 months */
    MessageEgyptianArmyMonthsAway = 127, /* invasion text: an Egyptian city's army in 1 or 6 months */
    MessageEgyptianArmyYearAway = 128, /* invasion text: an Egyptian city's army in 12 months */
    MessageEgyptianArmyYearsAway = 129, /* invasion text: an Egyptian city's army in 24 months */
    MessageRequest = 130, /* MM placeholder "xxxxx": request text supplied by the event */
    MessageTextTemplate = 131, /* MM untitled type 2: text supplied by the caller */
    MessageGift = 132, /* MM untitled event text: gift */
    MessageInvasionWarning = 133, /* MM untitled type 2 subtype 7: invasion text */
    MessageCityUnemployment = 135, /* MM "City unemployment" */
    MessageEmployeesNeeded = 136, /* MM "Employees needed" */
    MessageCommonFestival = 137, /* MM "Common festival" */
    MessageLavishFestival = 138, /* MM "Lavish festival" */
    MessageGrandFestival = 139, /* MM "Grand festival" */
    MessageWrathOfOsirisNoFlood = 140, /* MM "Wrath of Osiris": next flood much worse, may not come */
    MessageWrathOfPtahNoIndustries = 141, /* MM "Wrath of Ptah": no industries to punish */
    MessageWrathOfPtahIndustriesDestroyed = 142, /* MM "Wrath of Ptah": destroyed industrial buildings */
    MessageWrathOfSethNoMilitary = 143, /* MM "Wrath of Seth": no military assets */
    MessageWrathOfBast = 144, /* MM "Wrath of Bast" */
    MessageBlessingFromPtahNoRoom = 145, /* MM "A blessing from Ptah": no storage yard with room */
    MessageMonumentComplete = 146, /* MM untitled type 2: monument text */
    MessageWrathOfOsirisLocusts = 147, /* MM "Wrath of Osiris": plague of locusts */
    MessageWrathOfPtahFrogs = 148, /* MM "Wrath of Ptah": plague of frogs */
    MessageWrathOfSethHailstorm = 149, /* MM "Wrath of Seth": hailstorm */
    MessageFoodOrFamine = 239, /* MM "Food or Famine?" (tutorial) */
    MessageEntertainment = 240, /* MM "Entertainment" (tutorial) */
    MessageGoldAndCrime = 241, /* MM "Gold and Crime" (tutorial) */
    MessageFarmingAlongTheNile = 242, /* MM "Farming along the Nile" (tutorial) */
    MessageDevelopingCulture = 243, /* MM "Developing Culture" (tutorial) */
    MessageGettingStarted = 244, /* MM "Getting Started" (tutorial) */
    MessageSoldiersAndForts = 245, /* MM "Soldiers and Forts" (tutorial) */
    MessageAtTheWatersEdge = 246, /* MM "At the Water's Edge" (tutorial) */
    MessageAtTheWatersEdgeBricks = 247, /* MM "At the Water's Edge": adds Making Bricks (tutorial) */
    MessageTheFinerThingsLuxuryGoods = 248, /* MM "The Finer Things": Luxury Goods (tutorial) */
    MessageHousingAndRoads = 249, /* MM "Housing and Roads" (tutorial) */
    MessageBasicHealthcare = 250, /* MM "Basic Healthcare" (tutorial) */
    MessageRequestsFromOtherCities = 251, /* MM "Requests from other cities" (tutorial) */
    MessageFireInTheVillage = 252, /* MM "Fire in the village!" (tutorial) */
    MessageCollapsedBuilding = 253, /* MM "Collapsed Building" (tutorial) */
    MessageEducation = 254, /* MM "Education" (tutorial) */
    MessageCleanWater = 255, /* MM "Clean Water" (tutorial) */
    MessageMunicipalStructures = 256, /* MM "Municipal Structures" (tutorial) */
    MessageTheGodsOfEgypt = 258, /* MM "The Gods of Egypt" (tutorial) */
    MessageIndustry = 259, /* MM "Industry" (tutorial) */
    MessageTradeWithOtherCities = 260, /* MM "Trade with other Cities" (tutorial) */
    MessageEarthquake = 261, /* MM untitled event text: earthquake */
    MessageEgyptianCitySaved = 262, /* MM untitled event text */
    MessagePharaohArmyMonthsAwayWon = 263, /* MM untitled event text */
    MessageLandTradeProblem = 264, /* TXT 38/5 "Land trade problem" */
    MessageSeaTradeProblem = 265, /* TXT 38/4 "Sea trade problem" */
    MessageTradeCityUnderSiege = 266, /* TXT 35/4 "trade city under siege" */
    MessagePharaohRaisesWages = 267, /* TXT 38/6 "Pharaoh raises wages" */
    MessagePharaohLowersWages = 268, /* TXT 38/7 "Pharaoh lowers wages" */
    MessageContaminatedWater = 269, /* TXT 38/8 "Contaminated water" */
    MessageGoldMineCollapse = 270, /* TXT 38/9 "Gold mine collapse" */
    MessageFloodedClayPit = 271, /* MM "Flooded Clay Pit" */
    MessageMilitaryRequest = 272, /* MM untitled event text: request for troops */
    MessageTradeIncreasesWithCity = 273, /* TXT 19/228 "Trade increases with city" */
    MessageTradeDecreasesWithCity = 274, /* TXT 19/227 "Trade decreases with city" */
    MessageFestivalRequest = 275, /* MM untitled event text: festival request */
    MessageConstructionRequest = 276, /* MM untitled event text: construction request */
    MessagePriceIncrease = 277, /* TXT 19/223 "Price increase" */
    MessagePriceDecrease = 278, /* TXT 19/224 "Price decrease" */
    MessageKingdomRoadBlocked = 279, /* MM "Kingdom Road blocked" */
    MessageWrathOfRaReputation = 280, /* MM "Wrath of Ra": reputation severely lowered */
    MessageWrathOfSethShips = 281, /* MM "Wrath of Seth": destroys all ships */
    MessageTheWorldMap = 282, /* MM "The World Map" (tutorial) */
    MessageMonuments = 283, /* MM "Monuments" (tutorial) */
    MessageTheFinerThingsJewelry = 284, /* MM "The Finer Things": Jewelry (tutorial) */
    MessageInnovations = 285, /* MM "Innovations" (tutorial) */
    MessageCompanyReturns = 287, /* MM "Company returns" */
    MessageHeroesReturn = 288, /* MM "Heroes return!" */
    MessageOsirisIsUpset = 290, /* MM "Osiris is upset" */
    MessageRaIsUpsetReputation = 291, /* MM "Ra is upset": reputation lowered */
    MessagePtahIsUpset = 292, /* MM "Ptah is upset" */
    MessageSethIsUpset = 293, /* MM "Seth is upset" */
    MessageBastIsUpset = 294, /* MM "Bast is upset" */
    MessageBlessingFromOsiris = 295, /* MM "A blessing from Osiris" */
    MessageBlessingFromRaTrade = 296, /* MM "A blessing from Ra": exports sell for more */
    MessageBlessingFromPtahStorageYard = 297, /* MM "A blessing from Ptah": storage yard filled */
    MessageBlessingFromSeth = 298, /* MM "A blessing from Seth" */
    MessageBlessingFromBast = 299, /* MM "A blessing from Bast" */
    MessageIllness = 301, /* MM "Illness" */
    MessageDisease = 302, /* MM "Disease" */
    MessagePestilence = 303, /* MM "Pestilence" */
    MessageCompliancePossibleDebens = 309, /* MM "Compliance now possible": enough debens */
    MessageFinances = 310, /* MM "Finances" (tutorial) */
    MessageDefeat = 311, /* MM "Defeat!" */
    MessageCompliancePossibleStorageYards = 314, /* MM "Compliance now possible": storage yards */
    MessageKingdomRoadObstructed = 315, /* MM "Kingdom road obstructed" */
    MessageNoWorkingDock = 316, /* MM "No Working Dock" */
    MessageHealth = 318, /* MM "Health" (tutorial) */
    MessageSmallBlessingFromOsiris = 321, /* MM "A small blessing from Osiris" */
    MessageMinorBlessingFromRaReputation = 322, /* MM "A Minor blessing from Ra": reputation */
    MessageMinorBlessingFromPtah = 323, /* MM "A Minor blessing from Ptah" */
    MessageMinorBlessingFromSeth = 324, /* MM "A Minor blessing from Seth" */
    MessageSmallBlessingFromBast = 325, /* MM "A small blessing from Bast" */
    MessageDiseaseStrikes = 326, /* MM "Disease Strikes" */
    MessagePlague = 327, /* MM "A Plague" */
    MessageMalaria = 328, /* MM "Malaria" */
    MessageBlessingFromRaReputation = 329, /* MM "A blessing from Ra": reputation */
    MessageFamine = 330, /* MM untitled event text; TXT 149/5 "Famine" */
    MessageMinorBlessingFromRaTrade = 331, /* MM "A minor blessing from Ra": trade */
    MessageWrathOfRaLessTrade = 332, /* MM "Wrath of Ra": partners trade far less */
    MessageWrathOfRaNoTrade = 333, /* MM "Wrath of Ra": no trade for a year */
    MessageRaIsUpsetTrade = 334, /* MM "Ra is Upset!": trade */
    MessageEgyptianCityFalls = 338, /* TXT 35/0 "Egyptian city falls" */
    MessageForeignCityConquered = 339, /* TXT 35/1 "foreign city conquered" */
    MessageOsirisBlessesYou = 340, /* MM "Osiris Blesses you" */
    MessageWrathOfOsirisPoorerFlood = 341, /* MM "Wrath of Osiris": poorer flood */
    MessageNilometerPredictionMediocre = 342, /* MM "Nilometer prediction": mediocre (gods off) */
    MessageNilometerPredictionPoor = 343, /* MM "Nilometer prediction": poor (gods off) */
    MessageNilometerPredictionNoInundation = 344, /* MM "Nilometer prediction": no inundation */
    MessageNilometerPredictionPoorOsiris = 345, /* MM "Nilometer prediction": poor, beseech Osiris */
    MessageNilometerPredictionMediocreOsiris = 346, /* MM "Nilometer prediction": mediocre, Osiris */
    MessageNilometerPredictionGood = 347, /* MM "Nilometer prediction": good */
    MessageNilometerPredictionExcellent = 348, /* MM "Nilometer prediction": excellent */
    MessageNilometerPredictionPerfect = 349, /* MM "Nilometer prediction": perfect */
    MessagePlagueOfLocusts = 483, /* MM "Plague of Locusts" */
    MessagePlagueOfFrogs = 484, /* MM "Plague of Frogs" */
    MessageHailstorm = 485, /* MM "Hailstorm" */
    MessageRiverOfBlood = 486, /* MM "River of Blood" */
    MessageCrimeWave = 491, /* MM "Crime Wave" */
    MessageMummyAttacks = 496, /* MM "Mummy Attacks!" */
} MessageId;

/* The record type and sub type of a Pharaoh_MM.eng record (TYPE= and
   SUB_TYPE= in Pharaoh_MM.txt). The message dialog formats type 2 records
   by sub type: disasters (fire, collapse, earthquake) and invasions get
   the "Go to site of event" line (Pharaoh_Text.eng 12:1), requests draw
   their event, emigration draws the low-mood cause (12:3 to 12:7),
   tutorials keep their own title position, and the demand and price
   change templates draw the trade city or the new price. */
typedef enum MessageType {
    MessageTypeHelp = 0,
    MessageTypeAbout = 1,
    MessageTypeMessage = 2
} MessageType;

typedef enum MessageSubtype {
    MessageSubtypeGeneral = 0,
    MessageSubtypeDisaster = 1,
    MessageSubtypeRequest = 2,
    MessageSubtypeEmigration = 3,
    MessageSubtypeTutorial = 4,
    MessageSubtypeDemandChange = 5,
    MessageSubtypePriceChange = 6,
    MessageSubtypeInvasion = 7
} MessageSubtype;
