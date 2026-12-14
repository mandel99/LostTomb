#include "scenario/SavedWalkerNames.h"
#include "building/BuildingTypeIds.h"
#include "building/TypeQueries.h"
#include "walker/WalkerTypeIds.h"
#include "religion/GodIds.h"
#include "military/FormationRecord.h"

static int32_t NormalNameGroup(uint8_t type)
{
    switch (type) {
    case Immigrant: case Emigrant: case DeliveryMan: case Citizen: case Warehouseman: case Worker: case Docker:
    case EgyptianInfantry: case EgyptianArcher: case EgyptianChariot: case Lumberjack: case Carpenter: case Bricklayer: case StoneMason:
    case Laborer: case WaterCarrier: case ReedGathererWalker: case SledPuller: case PlaguedCitizen: case TombArtisan: return 254;
    case Homeless: return 255;
    case TaxCollectorWalker: return 277;
    case Architect: return 275;
    case Fireman: return 274;
    case Juggler: case SenetPlayer: case Zookeeper: return 263;
    case Musician: return 264;
    case Dancer: return 265;
    case TradeCaravan: case CaravanDonkey: return 262;
    case TradeShip: return 261;
    case Protester: case Criminal: case TombRobber: return 256;
    case BazaarTrader: case BazaarBuyer: return 259;
    case Teacher: case Librarian: return 271;
    case DentistWalker: case PhysicianWalker: case Herbalist: return 272;
    case Embalmer: return 273;
    case Scribe: return 257;
    case Sentry: return 280;
    case DeliveryBoy: return 260;
    case Hunter: return 258;
    case FerryBoat: return 279;
    case Constable: return 276;
    case Magistrate: return 278;
    case EnemyTransport: case EnemyWarship: case EgyptianWarship: case EgyptianTransport: return 289;
    case BedouinInfantry: return 290;
    default: return -2;
    }
}

void SavedWalkerNamesRepair(WalkerRecord walkers[2000],
    const BuildingRecord *buildings,
    const FormationRecord *formations,
    WalkerNameCounters *counters)
{
    static const int16_t enemies[12] = {
        285, 287, 286, 288, 284, 283, 282, 281, 300, 301, 302, 303
    };
    for (int32_t id = 1; id < 2000; ++id) {
        WalkerRecord *const walker = &walkers[id];
        uint8_t type = walker->type;
        if (type == FestivalPriest) {
            uint8_t replacement;
            switch (buildings[walker->buildingId].buildingType) {
            case Bandstand: case Conservatory: replacement = 16; break;
            case Booth: case SenetHouse: case JugglerSchool: case Zoo: replacement = 15; break;
            case Pavilion: case DanceSchool: replacement = 17; break;
            case ScribalSchool: case Library: replacement = 29; break;
            case TempleOsiris: case TempleRa: case TemplePtah: case TempleSeth: case TempleBast:
            case TempleComplexOsiris: case TempleComplexRa: case TempleComplexPtah: case TempleComplexSeth: case TempleComplexBast:
            case TempleGod5: case TempleComplexGod5: replacement = 27; break;
            default: replacement = 40; break;
            }
            walker->resourceId = replacement;
            type = replacement;
        }
        int32_t group;
        if (type == Priest) {
            const int32_t god = BuildingGroupIndex(
                buildings, walker->buildingId);
            if ((uint32_t)god >= GodCount) continue;
            group = 266 + god;
        } else if (type == EnemyArcher || type == EnemyInfantry || type == EnemyChariot) {
            const uint8_t enemy = formations[walker->herdTargetId].enemyType;
            group = enemy < 12 ? enemies[enemy] : -1;
        } else {
            group = NormalNameGroup(type);
        }
        walker->nameGroup = group;
        if (group == -2) {
            walker->nameId = -1;
        } else if (group >= 0) {
            const int32_t slot = group >= 300 ? 303 - group : 294 - group;
            int32_t maximum = 15;
            if (group == 254) maximum = 127;
            else if (group == 255 || group == 257 || group == 259 ||
                group == 263 || group == 264 || group == 271 ||
                group == 272 || group == 280) maximum = 31;
            else if (group == 288) maximum = 16;
            if (counters->bySlot[slot] > maximum)
                counters->bySlot[slot] = 0;
        }
    }
}
