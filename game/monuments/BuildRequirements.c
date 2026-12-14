#include "monuments/BuildRequirements.h"
#include "building/BuildingTypeIds.h"

_Static_assert(offsetof(ScenarioPlayerRuntime,sphinxStage)==0x433a,
    "native signed progress WORD");

static uint8_t UsesResource(const MonumentDefinition *d,int32_t resource)
{
    return d->resources[0]==resource || d->resources[1]==resource ||
        d->resources[2]==resource;
}

/* Complete prior MenuBuildingOptions C reuse, native004F5050. Progress
 * getters must still run when includeCompleted is nonzero: they can clear
 * worker claims. The logical native result is AL, not incidental upper EAX. */
uint8_t MonumentResourceIsRequired(MonumentBuildRequirements *c,
    int32_t resource,uint8_t includeCompleted)
{
    for (int32_t slot=0;slot<3;++slot) {
        const int32_t player=*c->demand->currentPlayer;
        const int32_t kind=c->demand->players[player].monumentDefinitionIds[slot];
        if (!kind) {
            if (UsesResource(&c->definitions[c->demand->plannedKinds[slot]],resource))
                return 1;
        } else {
            const int32_t id=c->demand->players[player].monumentBuildingIds[slot];
            const BuildingTypeRecord *b;
            int32_t percent;
            uint8_t incomplete;
            if (!id) continue;
            b=&c->demand->complex->buildings[id];
            switch (b->buildingType) {
            case Pyramid: {
                PyramidProgressReport out;
                PyramidBuildProgressReport(c->demand->pyramid,id,&out);
                percent=out.percent;break;
            }
            case SmallObelisk:case LargeObelisk:
                incomplete=b->pyramidWorkPhase!=100;goto knownState;
            case Sphinx:
                incomplete=c->demand->players[*c->demand->currentPlayer].sphinxStage<16;
                goto knownState;
            case SunTemple:percent=SunTempleProgress(c->demand->complex,id,NULL);break;
            case AlexandriaLibrary:percent=LibraryProgress(c->library,id,NULL);break;
            case Caesareum:percent=CaesareumProgress(c->caesareum,id,NULL);break;
            case Lighthouse:percent=LighthouseProgress(c->lighthouse,id,NULL);break;
            case SmallRoyalTomb:percent=SmallRoyalTombProgress(c->royalTombs,id,NULL);break;
            case AbuSimbel:percent=AbuSimbelProgress(c->demand->complex->buildings,id,NULL);break;
            case MediumRoyalTomb:percent=MediumRoyalTombProgress(c->royalTombs,id,NULL);break;
            case LargeRoyalTomb:percent=LargeRoyalTombProgress(c->royalTombs,id,NULL);break;
            case GrandRoyalTomb:percent=GrandRoyalTombProgress(c->royalTombs,id,NULL);break;
            default:percent=MausoleumProgress(c->demand->complex,id,NULL);break;
            }
            incomplete=percent<100;
knownState:
            if ((incomplete || includeCompleted) &&
                UsesResource(&c->definitions[kind],resource)) return 1;
        }
    }
    return 0;
}

/* Complete prior Unit02166 C reuse, native004F5470. Preserve short-circuit
 * order, including repeated real progress getters across resource probes. */
uint8_t MonumentGuildIsRequired(MonumentBuildRequirements *c,
    int32_t buildingType)
{
    static const int32_t stone[6]={PlainStone,Limestone,Granite,Sandstone,Lamps,Marble};
    switch (buildingType) {
    case CarpentersGuild:return MonumentResourceIsRequired(c,Wood,0);
    case BricklayersGuild:return MonumentResourceIsRequired(c,Bricks,0);
    case StonemasonsGuild:
        for (int32_t i=0;i<6;++i)
            if (MonumentResourceIsRequired(c,stone[i],0)) return 1;
        return 0;
    case ArtisansGuild:
        return MonumentResourceIsRequired(c,Paint,0) ||
            MonumentResourceIsRequired(c,Clay,0);
    default:return 0;
    }
}

void MonumentRequirementsBindRecords(MonumentBuildRequirements *c)
{
    BaseMonumentProgress *objects[4]={c->library,c->caesareum,c->lighthouse,c->royalTombs};
    for (int32_t i=0;i<4;++i) {
        objects[i]->buildings=c->demand->complex->buildings;
        objects[i]->walkers=c->demand->complex->walkers;
    }
}
