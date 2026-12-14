#include "ui/BuildingInfoInitSupport.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"
#include "walker/WalkerTypeIds.h"

_Static_assert(offsetof(BuildingTypeRecord,resourceId)==0x43,"native resource BYTE");
_Static_assert(offsetof(BuildingModelRecord,laborers)==0x14,"native labor DWORD");
_Static_assert(offsetof(MonumentDefinition,unknown0c)+2==0x0e,"native advisor BYTE");
_Static_assert(offsetof(ScenarioPlayerRuntime,monumentDefinitionIds)==0x4730,"native goal DWORDs");
_Static_assert(offsetof(ScenarioEvent,itemRuntimeValue)==4,"native request runtime WORD");
_Static_assert(sizeof(InfoPortraitScript)==48,"native portrait script stride");
_Static_assert(offsetof(WalkerQueryRecord,resourceId)==0xb,"native alternate kind BYTE");
_Static_assert(offsetof(WalkerQueryRecord,buildingId)==0x5a,"native home building WORD");

static int32_t SignedBits(uint32_t v)
{ return v<=INT32_MAX?(int32_t)v:(int32_t)(v&INT32_MAX)-INT32_MAX-1; }

/* Whole prior MenuMonumentSearch C; Native70 instructions, RET0. */
int32_t InfoPyramidFromComplex(
    const InfoPyramidSelectionContext *c,int32_t building)
{
    MapSurfaceContext *s=c->surface;
    uint32_t id=1;
    s->pyramidPlacement->targetBuilding=(uint32_t)building;
    do {
        const BuildingTypeRecord *b=&s->buildings[id];
        if(b->state!=BuildingStateUnused&&b->buildingType==Pyramid) {
            uint32_t kind=b->pyramidSizeVariant;
            if(PyramidHasComplexTemple((int32_t)*s->pyramidStyle,
                s->pyramidComplexOffsets,(int32_t)kind)) {
                const int32_t delta=SignedBits((uint32_t)s->pyramidComplexOffsets[kind]+
                    (uint32_t)b->gridOffset-(uint32_t)s->map->origin);
                PyramidMapSegmentUpdate(s,delta%228,delta/228,6,0);
                if(s->pyramidPlacement->found!=0)return SignedBits(id);
            }
            kind=s->buildings[id].pyramidSizeVariant;
            const uint32_t step=*s->pyramidStyle==5?
                c->mastabaPartCounts[kind]:c->partCounts[kind];
            id+=step-1u;
        }
        ++id;
    } while(SignedBits(id)<4000);
    return building;
}

static const BuildingTypeRecord *Selected(const InfoAdvisorButtonsContext *c)
{ return &c->ui->buildings[c->ui->window->buildingId]; }
static void Workers(const InfoAdvisorButtonsContext *c,volatile uint32_t *out)
{
    const BuildingTypeRecord *b=Selected(c);
    if(b->numWorkers<c->models[b->buildingType].laborers)out[1]=1;
}
static int Material(uint32_t resource)
{
    switch(resource) {
    case Grain:case GameMeat:case Weapons:case Pottery:case Beer:case Linen:case Gems:case LuxuryGoods:
    case Wood:case Papyrus:case PlainStone:case Limestone:case Granite:case Chariots:case Sandstone:return 1;
    default:return 0;
    }
}
static void Supply(const InfoAdvisorButtonsContext *c,volatile uint32_t *out)
{
    const uint32_t resource=Selected(c)->resourceId;
    if(Material(resource)&&c->resourceAdvisors[resource]!=0)out[14]=1;
}

/* Whole prior MenuBuildingOptions C; Native536 instructions. */
void InfoAdvisorButtons(const InfoAdvisorButtonsContext *c,
    uint32_t output[15])
{
    volatile uint32_t *out=output;
    uint32_t i,kind;
    int32_t type;
    for(i=0;i<15;++i)out[i]=0;
    type=Selected(c)->buildingType;
    switch(type) {
    case Bandstand:case Booth:case SenetHouse:case Pavilion:case Conservatory:case DanceSchool:case JugglerSchool:
    case BullfightSchool:case Zoo:Workers(c,out);out[10]=1;break;
    case Plaza:case Gardens:case SmallStatue:case MediumStatue:case LargeStatue:case SmallBridge:case LargeBridge:
    case FerryLanding:case Roadblock:out[13]=1;break;
    case FortCharioteers:case FortArchers:case FortInfantry:case Wall:out[2]=1;break;
    case Apothecary:case Mortuary:case Dentist:case WaterSupply:case Physician:out[8]=1;Workers(c,out);break;
    case ScribalSchool:case Library:out[9]=1;Workers(c,out);break;
    case PoliceStation:case ArchitectPost:case Firehouse:case Courthouse:out[13]=1;Workers(c,out);break;
    case Bazaar:case FishingWharf:case BazaarUp:case CattleRanch:out[7]=1;Workers(c,out);break;
    case Granary:case StorageYard: {
        Workers(c,out);i=0;out[type==Granary?7:6]=1;
        ScenarioEvent *event=ScenarioRequestNextActive(c->events,*c->eventCount,NULL);
        while(event!=NULL) {
            if(EventRecordIsPendingRequest((const uint8_t *)(const void *)event)) {
                if(i>=5)break;
                const int32_t resource=event->itemRuntimeValue;
                if(type==Granary?(resource>0&&resource<=GameMeat):resource<36){out[4]=1;break;}
                ++i;
            }
            event=ScenarioRequestNextActive(c->events,*c->eventCount,event);
        }
        break;
    }
    case Shipwright:case TransportWharf:case WarshipWharf:Workers(c,out);out[3]=1;break;
    case Dock:case ClayPit:case Brewery:case Weaver:case Jeweler:case Potter:case GemstoneMine:
    case DockUp:case ReedGatherer:out[6]=1;Workers(c,out);Supply(c,out);break;
    case PersonalMansion:case FamilyMansion:case DynastyMansion:out[4]=1;Workers(c,out);break;
    case TaxCollector:case TaxCollectorUp:case GoldMine:case VillagePalaceUp:case TownPalaceUp:case CityPalace:
        out[12]=1;out[5]=1;Workers(c,out);break;
    case WaterLift:Workers(c,out);break;
    case Well:out[8]=1;break;
    case MilitaryAcademy:case Recruiter:case Gatehouse:case Tower:case GatehouseUp:
        out[2]=1;Workers(c,out);Supply(c,out);break;
    case StoneQuarry:case LimestoneQuarry:case WoodCutter:case GraniteQuarry:case SandstoneQuarry: {
        Workers(c,out);
        const int32_t resource=type==StoneQuarry?PlainStone:type==LimestoneQuarry?Limestone:type==WoodCutter?Wood:type==GraniteQuarry?Granite:Sandstone;
        if(MonumentResourceIsRequired(c->requirements,resource,1))out[14]=1;
        Supply(c,out);break;
    }
    case Weaponsmith:case ChariotMaker:out[2]=1;out[6]=1;Workers(c,out);Supply(c,out);break;
    case HuntingLodge:out[7]=1;Workers(c,out);Supply(c,out);break;
    case CarpentersGuild:case BricklayersGuild:case StonemasonsGuild:Workers(c,out);out[14]=1;break;
    case Pyramid:case SmallObelisk:case LargeObelisk:case Sphinx:case SunTemple:case Mausoleum:out[14]=1;break;
    case WorkCamp: {
        Workers(c,out);
        const MonumentResourceDemand *d=c->requirements->demand;
        const ScenarioPlayerRuntime *player=&d->players[*d->currentPlayer];
        for(i=0;i<3;++i) {
            int32_t definition=player->monumentDefinitionIds[i];
            if(definition==0)definition=d->plannedKinds[i];
            if(c->requirements->definitions[definition].unknown0c[2]!=0){out[14]=1;break;}
        }
        break;
    }
    case PapyrusMaker:out[6]=1;out[9]=1;Workers(c,out);Supply(c,out);break;
    case Brickworks:
        Workers(c,out);
        if(MonumentResourceIsRequired(c->requirements,Bricks,1))out[14]=1;
        break;
    default:break;
    }
    type=Selected(c)->buildingType;
    if(type>=10&&type<=HousePalatialEstate) {
        Supply(c,out);
        /* The high byte of houseEvolveWord is the house overlay at +85. */
        kind=((const uint8_t *)(const void *)Selected(c))[0x85];
        if(kind<Bandstand)kind+=30;
        kind=kind>=68?MudWall:BuildingAdvisorOptionCategory(kind);
        if(kind!=BuildingNone)out[kind]=1;
        out[7]=1;
    }
    if((uint8_t)BuildingIsFarm(c->ui->buildings,c->ui->window->buildingId)) {
        out[7]=1;Workers(c,out);
    }
    type=Selected(c)->buildingType;if(type>=140&&type<=ShrineGod9)out[11]=1;
    type=Selected(c)->buildingType;
    if((type>=TempleOsiris&&type<=TempleComplexBast)||type==FestivalSquare){out[11]=1;Workers(c,out);}
}

/* Whole65 instruction prior RestoreActorWalkerCode C. */
int32_t InfoWalkerPortraitCode(
    const InfoWalkerPortraitCodeContext *c,int32_t walker)
{
    const WalkerQueryRecord *w=&c->walkers[walker];
    const int32_t building=w->buildingId;
    int32_t code=c->portraitCodes[w->type];
    if(code>0)return code;
    if(code==-4) {
        code=c->portraitCodes[w->resourceId];
        if((uint32_t)code+4u>3u)return code;
        if(code!=-3)return -1;
    } else if(code==-2) {
        const int32_t script=c->scripts[(uint8_t)*c->selectedScenario].walkerType;
        return script==68?210:script==69?209:script==70?208:-1;
    } else if(code!=-3)return -1;
    const uint32_t group=BuildingGroupIndex(c->buildings,building);
    return group<=4u?(int32_t)(230u+group):-1;
}

static uint32_t TerminatedBytes(const char *p)
{ uint32_t size=0;do{++size;}while(p[size-1u]!=0);return size; }
static void CopyWords(char *target,const char *source,uint32_t bytes)
{
    uint32_t i;
    for(i=0;i<(bytes&~3u);i+=4u)memcpy(target+i,source+i,4);
    for(;i<bytes;++i)target[i]=source[i];
}

/* Whole61-instruction native539A70. The first live volume read precedes
 * the name's BYTE tail, just as539AD4 precedes539ADF. */
int32_t InfoVoiceStreamPlay(const InfoVoiceStreamContext *c,
    const char *name)
{
    if(*c->enabled==0||*c->voiceEnabled==0)return 0;
    uint32_t size=TerminatedBytes(c->prefix);
    CopyWords(c->filenameScratch,c->prefix,size);
    size=TerminatedBytes(name);
    char *target=c->filenameScratch+TerminatedBytes(c->filenameScratch)-1u;
    CopyWords(target,name,size&~3u);
    const int32_t firstVolume=*c->volume;
    for(uint32_t i=size&~3u;i<size;++i)target[i]=name[i];
    DigitalSoundStreamSetVolume(c->device,1,firstVolume,c->operations);
    DigitalSoundSetSpeechVolume(c->device,*c->volume,c->operations);
    return DigitalSoundStreamPlay(c->device,c->filenameScratch,1,1,c->operations);
}

/* Whole44-instruction native53BFE0. Recovered direct callers discard EAX. */
void InfoWalkerVoiceVariant(const InfoWalkerVoiceContext *c,
    int32_t kind,int32_t variant)
{
    if(kind<=0||variant<0)return;
    char name[32]={0};
    const char *source=kind==108?c->specialVoiceNames[(uint32_t)variant]:
        c->voiceNames[(uint32_t)variant-20u+(uint32_t)kind*20u];
    CopyWords(name,source,TerminatedBytes(source));
    (void)InfoVoiceStreamPlay(c->stream,name);
}

/* Whole130-instruction native53D0B0; its direct UI callers discard EAX.
 * walkerPortrait is the actual EADCE0 image/speech-kind DWORD overlay. */
void InfoWalkerSelectionVoice(
    const InfoWalkerSelectionVoiceContext *c)
{
    BuildingInfoLiveState *state=c->ui->window;
    const int32_t actor=state->walkerIds[state->selectedWalkerIndex];
    if(actor<=0)return;
    const InfoWalkerPortraitCodeContext *p=c->portrait;
    uint32_t kind=p->walkers[actor].type,image;
    int32_t cue=-1;
    switch(kind) {
    case Hyena:cue=0;break;case Lion:cue=1;break;case Scorpion:cue=2;break;
    case Asp:cue=3;break;case Ostrich:cue=4;break;case Antelope:cue=5;break;
    case Hippo:cue=6;break;case Crocodile:cue=7;break;case Birds:cue=8;break;
    default:break;
    }
    if(cue>=0)WalkerSoundPlay(c->sound,actor,cue,0);
    kind=p->walkers[actor].type;image=(uint32_t)p->portraitCodes[kind];
    state->walkerPortrait=SignedBits(image);
    if(image==UINT32_C(0xfffffffe)) {
        const int32_t script=p->scripts[(uint8_t)*p->selectedScenario].walkerType;
        if(script==Birds)image=210;else if(script==Ostrich)image=209;else if(script==Antelope)image=208;
    } else {
        if(image==UINT32_C(0xfffffffd)) {
            kind=BuildingGroupIndex(p->buildings,p->walkers[actor].buildingId);
            image=kind<=4u?230u+kind:(uint32_t)state->walkerPortrait;
        }
        if(image==UINT32_C(0xfffffffc)) {
            kind=p->walkers[actor].resourceId;image=(uint32_t)p->portraitCodes[kind];
            state->walkerPortrait=SignedBits(image);
            if(image==UINT32_C(0xfffffffd)) {
                kind=BuildingGroupIndex(p->buildings,p->walkers[actor].buildingId);
                image=kind<=4u?230u+kind:(uint32_t)state->walkerPortrait;
            }
        }
        if(image==UINT32_MAX)return;
    }
    image-=201u;state->walkerPortrait=SignedBits(image);
    if(SignedBits(image)<0)return;
    const int32_t voice=((const int8_t *)(const void *)&p->walkers[actor])[0x7d];
    state->walkerPhrase=voice;
    InfoWalkerVoiceVariant(c->voice,SignedBits(image),voice);
}
