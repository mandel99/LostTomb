#include "ui/BuildingInfoDrawBindings.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerTypeIds.h"
#include "ui/BuildingInfoLive.h"
#include <stddef.h>
#include "building/BuildMenuIds.h"

/* Binder metadata from the already reconstructed4F8E60 catalogue. This does
 * not introduce another Native owner. A zero is the actual default branch;
 * a one requires a renderer and must never be treated as a default/no-op. */
static const uint8_t nativeCatalogPresent[237]={
    [WaterLiftTool]=1,[WaterLift]=1,[HouseCrudeHut]=1,[HouseSturdyHut]=1,[HouseMeagerShanty]=1,[HouseCommonShanty]=1,[HouseRoughCottage]=1,[HouseOrdinaryCottage]=1,[HouseModestHomestead]=1,[HouseSpaciousHomestead]=1,
    [HouseModestApartment]=1,[HouseSpaciousApartment]=1,[HouseCommonResidence]=1,[HouseSpaciousResidence]=1,[HouseElegantResidence]=1,[HouseFancyResidence]=1,[HouseCommonManor]=1,[HouseSpaciousManor]=1,[HouseElegantManor]=1,[HouseStatelyManor]=1,
    [HouseModestEstate]=1,[HousePalatialEstate]=1,[Bandstand]=1,[Booth]=1,[SenetHouse]=1,[Pavilion]=1,[Conservatory]=1,[DanceSchool]=1,[JugglerSchool]=1,[BullfightSchool]=1,
    [SmallStatue]=1,[MediumStatue]=1,[LargeStatue]=1,[Apothecary]=1,[Mortuary]=1,[Dentist]=1,[ScribalSchool]=1,[Library]=1,[PoliceStation]=1,[TriumphalArch]=1,
    [Fort]=1,[MudGatehouse]=1,[MudGatehouseUp]=1,[MudTower]=1,[Shipwright]=1,[Dock]=1,[DockUp]=1,[FishingWharf]=1,[PersonalMansion]=1,[FamilyMansion]=1,
    [DynastyMansion]=1,[MissionPost]=1,[ArchitectPost]=1,[VillagePalace]=1,[TownPalace]=1,[VillagePalaceUp]=1,[TownPalaceUp]=1,[CityPalace]=1,[TaxCollector]=1,[TaxCollectorUp]=1,
    [NativeHut]=1,[NativeMeeting]=1,[Well]=1,[NativeCrops]=1,[MilitaryAcademy]=1,[MilitaryAcademy2]=1,[MilitaryAcademy3]=1,[Recruiter]=1,[Oracle]=1,[BurningRuin]=1,
    [BarleyFarm]=1,[FlaxFarm]=1,[GrainFarm]=1,[LettuceFarm]=1,[PomegranatesFarm]=1,[ChickpeasFarm]=1,[StoneQuarry]=1,[WoodCutter]=1,[ClayPit]=1,
    [Brewery]=1,[Weaver]=1,[Weaponsmith]=1,[Jeweler]=1,[Potter]=1,[HuntingLodge]=1,[FerryLanding]=1,[Roadblock]=1,[GoldMine]=1,
    [GemstoneMine]=1,[Firehouse]=1,[BrickGatehouse]=1,[BrickGatehouseUp]=1,[Gatehouse]=1,[GatehouseUp]=1,[BrickTower]=1,[Tower]=1,[CarpentersGuild]=1,
    [BricklayersGuild]=1,[StonemasonsGuild]=1,[WaterSupply]=1,[TransportWharf]=1,[WarshipWharf]=1,[Pyramid]=1,[Courthouse]=1,[CattleRanch]=1,[ReedGatherer]=1,
    [FigFarm]=1,[WorkCamp]=1,[PapyrusMaker]=1,[Brickworks]=1,[ChariotMaker]=1,[Physician]=1,[SmallObelisk]=1,[LargeObelisk]=1,[FestivalSquare]=1,
    [Sphinx]=1,[SunTemple]=1,[CopperMine]=1,[Mausoleum]=1,[HennaFarm]=1,[AlexandriaLibrary]=1,[Zoo]=1,[Caesareum]=1,[Lighthouse]=1,
    [SmallRoyalTomb]=1,[MediumRoyalTomb]=1,[LargeRoyalTomb]=1,[GrandRoyalTomb]=1,[AbuSimbel]=1,[ArtisansGuild]=1,[LampMaker]=1,[PaintMaker]=1
};
static int StorageType(int32_t type)
{ return type==Bazaar||type==Granary||type==StorageYard||type==BazaarUp||type==GranaryUp||type==StorageYardUp; }
static int TempleType(int32_t type)
{ return (type>=TempleOsiris&&type<=TempleComplexBast)||(type>=ShrineOsiris&&type<=ShrineBast); }
static int QuarryType(int32_t type)
{ return type==LimestoneQuarry||type==GraniteQuarry||type==SandstoneQuarry; }
/* Exact4F93B0 selector/4F920C targets and their proved tail blocks. */
static int IndustryType(int32_t type)
{
    switch(type) {
    case WaterLiftTool:case WaterLift:case Well:case BarleyFarm:case FlaxFarm:case GrainFarm:case LettuceFarm:case StoneQuarry:case LimestoneQuarry:
    case ClayPit:case Brewery:case Weaver:case Weaponsmith:case HuntingLodge:case GoldMine:case GemstoneMine:case CarpentersGuild:
    case BricklayersGuild:case StonemasonsGuild:case WaterSupply:case CattleRanch:case ReedGatherer:case WorkCamp:case GraniteQuarry:case CopperMine:
    case SandstoneQuarry:case HennaFarm:case ArtisansGuild:return 1;
    default:return 0;
    }
}
static int IndustryFarm(int32_t type)
{ return type==BarleyFarm||type==FlaxFarm||type==GrainFarm||type==LettuceFarm||type==HennaFarm; }

static int ServicesType(int32_t type)
{
    if(TempleType(type))return 1;
    switch(type) {
    case Bandstand:case Booth:case SenetHouse:case Pavilion:case Conservatory:case DanceSchool:case JugglerSchool:case Apothecary:case Mortuary:case Dentist:case ScribalSchool:case Library:case PoliceStation:case PersonalMansion:case FamilyMansion:case DynastyMansion:case MissionPost:case ArchitectPost:case VillagePalace:case TownPalace:case TaxCollector:case TaxCollectorUp:case NativeHut:case NativeMeeting:case NativeCrops:case Oracle:case Firehouse:case Courthouse:case VillagePalaceUp:case TownPalaceUp:case CityPalace:case Physician:case FestivalSquare:case Zoo:return 1;
    default:return 0;
    }
}

static int MonumentsType(int32_t type)
{
    switch(type){
    case BullfightSchool:case Fort:case MudGatehouse:case MudTower:case Shipwright:case Dock:case FishingWharf:case MilitaryAcademy:case Recruiter:case PomegranatesFarm:case ChickpeasFarm:case WoodCutter:case Jeweler:case Potter:case FerryLanding:case Roadblock:case BrickGatehouse:case Gatehouse:case BrickTower:case Tower:case TransportWharf:case WarshipWharf:case Pyramid:case MilitaryAcademy2:case MilitaryAcademy3:case DockUp:case FigFarm:case MudGatehouseUp:case BrickGatehouseUp:case GatehouseUp:case PapyrusMaker:case Brickworks:case ChariotMaker:case SmallObelisk:case LargeObelisk:case Sphinx:case SunTemple:case Mausoleum:case AlexandriaLibrary:case Caesareum:case Lighthouse:case SmallRoyalTomb:case AbuSimbel:case LampMaker:case PaintMaker:case MediumRoyalTomb:case LargeRoyalTomb:case GrandRoyalTomb:return 1;
    default:return 0;
    }
}

enum BuildingInfoDrawTypeSupportContext BuildingInfoDrawTypeSupport(int32_t type)
{
    if((uint32_t)type>=BuildingTypeCount)return InfoDrawOutsideTypeCatalog;
    if((type>=HouseCrudeHut&&type<=HousePalatialEstate)||(type>=SmallStatue&&type<=LargeStatue)||type==TriumphalArch||type==BurningRuin||StorageType(type)||IndustryType(type)||ServicesType(type)||MonumentsType(type))
        return InfoDrawConnectedType;
    if(nativeCatalogPresent[type]||TempleType(type)||QuarryType(type))
        return InfoDrawMissingTypeProvider;
    return InfoDrawNativeDefault;
}

static const StorageInfoDrawContext *Drawing(void *data)
{ return ((BuildingInfoDrawBindings *)data)->providers.storage; }
/* LiveOperations' text consumers use exactly these five actual font IDs. */
static const BitmapFont *Font(const StorageInfoDrawContext *d,int32_t id)
{
    if(id==*d->ui->fontBlack)return d->fontBlack;
    if(id==*d->ui->fontGreen)return d->fontGreen;
    if(id==*d->ui->fontWhite)return d->fontWhite;
    if(id==*d->ui->fontRed)return d->fontRed;
    if(id==*d->ui->fontTitle)return d->fontTitle;
    return NULL; /* outside the supported parent font domain */
}
static void Border(void *p,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,
    int32_t flags,int32_t ox,int32_t oy)
{ InfoLayoutDrawBorder(Drawing(p)->layout,style,x,y,w,h,flags,ox,oy); }
static void Text(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t id,int32_t color,int32_t ox,int32_t oy)
{
    const StorageInfoDrawContext *d=Drawing(p);
    UiTextDrawLanguage(d->text,Font(d,id),group,entry,x,y,id,(uint16_t)color,ox,oy);
}
static void Centered(void *p,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t w,int32_t id,int32_t color,int32_t ox,int32_t oy)
{
    const StorageInfoDrawContext *d=Drawing(p);
    UiTextDrawCenteredLanguage(d->text,Font(d,id),group,entry,x,y,w,id,(uint16_t)color,ox,oy);
}
static void Outer(void *p,int32_t x,int32_t y,int32_t w,int32_t h)
{ PanelFrameDrawNative(Drawing(p)->layout->outerPanel,x,y,w,h); }
static void Inner(void *p,int32_t x,int32_t y,int32_t w,int32_t h,int32_t ox,int32_t oy)
{ InfoLayoutDrawInnerPanel(Drawing(p)->layout,x,y,w,h,ox,oy); }
static void Image(void *p,int32_t id,int32_t x,int32_t y)
{ (void)ImageDraw(Drawing(p)->layout->innerPanel->drawing,id,x,y); }
static void Arrows(void *p,int32_t x,int32_t y,SquareButtonRecord *rows,int32_t n)
{
    BuildingInfoDrawBindings *b=p;
    InfoSquareButtonsDraw(b->providers.squareButtons,x,y,rows,n);
}
static void Buttons(void *p,int32_t x,int32_t y,ImageButtonRecord *rows,int32_t n)
{
    BuildingInfoDrawBindings *b=p;
    ImageButtonDrawState state=*b->providers.imageButtons;
    state.drawSprite=Image;state.userData=b;
    ImageButtonsDraw(x,y,rows,n,&state);
}
static void City(void *p)
{ CityRenderCurrentView(((BuildingInfoDrawBindings *)p)->providers.city); }
static void Sample(void *p,int32_t file,int32_t volume,int32_t pan,int32_t owner,int32_t loops)
{
    const DigitalSoundDeviceContext *s=((BuildingInfoDrawBindings *)p)->providers.sampleSound;
    const DigitalSoundRequest request={owner,file,volume,pan,loops};
    (void)DigitalSoundPlaySample(s->state,s->operations,&request);
}
static void NoInfo(void *p)
{ InfoDrawNoInfo(((BuildingInfoDrawBindings *)p)->providers.content); }
static void Terrain(void *p)
{ InfoDrawTerrain(((BuildingInfoDrawBindings *)p)->providers.terrain); }
static void House(void *p)
{ InfoDrawHouse(((BuildingInfoDrawBindings *)p)->providers.house); }
static void Statue(void *p)
{ InfoDrawStatue(((BuildingInfoDrawBindings *)p)->providers.content); }
static void Arch(void *p)
{ InfoDrawTriumphalArch(((BuildingInfoDrawBindings *)p)->providers.content); }
static void Burning(void *p)
{ InfoDrawBurningRuin(((BuildingInfoDrawBindings *)p)->providers.content); }
static void DrawBazaar(void *p) { InfoDrawBazaar(Drawing(p)); }
static void DrawGranary(void *p) { InfoDrawGranary(Drawing(p)); }
static void Storage(void *p) { InfoDrawStorageYard(Drawing(p)); }
static void Legion(void *p,int32_t formation)
{
    BuildingInfoDrawBindings *b=p;
    b->arithmetic=UnitPanelDrawLegion(b->providers.units,formation);
}
static void DrawTransport(void *p,int32_t formation)
{
    BuildingInfoDrawBindings *b=p;(void)formation;
    b->arithmetic=UnitPanelDrawTransport(b->providers.units);
}
static void DrawWarship(void *p,int32_t formation)
{
    BuildingInfoDrawBindings *b=p;(void)formation;
    b->arithmetic=UnitPanelDrawWarship(b->providers.units);
}
static void LegionForeground(void *p,int32_t formation)
{ UnitPanelDrawLegionForeground(((BuildingInfoDrawBindings *)p)->providers.units,formation); }

static const InfoIndustryLiveContext *Industry(void *p)
{ return ((BuildingInfoDrawBindings *)p)->providers.industry; }
static void IndustryWaterLift(void *p) { InfoIndustryDrawWaterLift(Industry(p)); }
static void IndustryWaterSupply(void *p) { InfoIndustryDrawWaterSupply(Industry(p)); }
static void IndustryWell(void *p) { InfoIndustryDrawWell(Industry(p)); }
static void IndustryWorkCamp(void *p) { InfoIndustryDrawWorkCamp(Industry(p)); }
static void IndustryBarley(void *p) { InfoIndustryDrawBarleyFarm(Industry(p)); }
static void IndustryFlax(void *p) { InfoIndustryDrawFlaxFarm(Industry(p)); }
static void IndustryGrain(void *p) { InfoIndustryDrawGrainFarm(Industry(p)); }
static void IndustryLettuce(void *p) { InfoIndustryDrawLettuceFarm(Industry(p)); }
static void IndustryHenna(void *p) { InfoIndustryDrawHennaFarm(Industry(p)); }
static void IndustryReeds(void *p) { InfoIndustryDrawReedGatherer(Industry(p)); }
static void IndustryCattle(void *p) { InfoIndustryDrawCattleRanch(Industry(p)); }
static void IndustryStone(void *p) { InfoIndustryDrawStoneQuarry(Industry(p)); }
static void IndustryGold(void *p) { InfoIndustryDrawGoldMine(Industry(p)); }
static void IndustryCopper(void *p) { InfoIndustryDrawCopperMine(Industry(p)); }
static void IndustryGems(void *p) { InfoIndustryDrawGemstoneMine(Industry(p)); }
static void IndustryClay(void *p) { InfoIndustryDrawClayPit(Industry(p)); }
static void IndustryBrewery(void *p) { InfoIndustryDrawBrewery(Industry(p)); }
static void IndustryWeaver(void *p) { InfoIndustryDrawWeaver(Industry(p)); }
static void IndustryWeapons(void *p) { InfoIndustryDrawWeaponsmith(Industry(p)); }
static void IndustryCarpenters(void *p) { InfoIndustryDrawCarpentersGuild(Industry(p)); }
static void IndustryBricklayers(void *p) { InfoIndustryDrawBricklayersGuild(Industry(p)); }
static void IndustryStonemasons(void *p) { InfoIndustryDrawStonemasonsGuild(Industry(p)); }
static void IndustryArtisans(void *p) { InfoIndustryDrawArtisansGuild(Industry(p)); }
static void IndustryHunting(void *p) { InfoIndustryDrawHuntingLodge(Industry(p)); }
static void IndustryQuarry(void *p,int32_t resource)
{ InfoIndustryDrawQuarry(Industry(p),resource); }

static const InfoServicesLiveContext *Services(void *p)
{ return ((BuildingInfoDrawBindings *)p)->providers.services; }
static void ServicesBandstand(void *p)
{ InfoServicesDrawBandstand(Services(p)); }
static void ServicesBooth(void *p)
{ InfoServicesDrawBooth(Services(p)); }
static void ServicesSenetHouse(void *p)
{ InfoServicesDrawSenetHouse(Services(p)); }
static void ServicesPavilion(void *p)
{ InfoServicesDrawPavilion(Services(p)); }
static void ServicesConservatory(void *p)
{ InfoServicesDrawConservatory(Services(p)); }
static void ServicesDanceSchool(void *p)
{ InfoServicesDrawDanceSchool(Services(p)); }
static void ServicesJugglerSchool(void *p)
{ InfoServicesDrawJugglerSchool(Services(p)); }
static void ServicesApothecary(void *p)
{ InfoServicesDrawApothecary(Services(p)); }
static void ServicesMortuary(void *p)
{ InfoServicesDrawMortuary(Services(p)); }
static void ServicesDentist(void *p)
{ InfoServicesDrawDentist(Services(p)); }
static void ServicesScribalSchool(void *p)
{ InfoServicesDrawScribalSchool(Services(p)); }
static void ServicesLibrary(void *p)
{ InfoServicesDrawLibrary(Services(p)); }
static void ServicesPoliceStation(void *p)
{ InfoServicesDrawPoliceStation(Services(p)); }
static void ServicesMansion(void *p)
{ InfoServicesDrawMansion(Services(p)); }
static void ServicesMissionPost(void *p)
{ InfoServicesDrawMissionPost(Services(p)); }
static void ServicesArchitectPost(void *p)
{ InfoServicesDrawArchitectPost(Services(p)); }
static void ServicesPalace(void *p)
{ InfoServicesDrawPalace(Services(p)); }
static void ServicesTaxCollector(void *p)
{ InfoServicesDrawTaxCollector(Services(p)); }
static void ServicesNativeHut(void *p)
{ InfoServicesDrawNativeHut(Services(p)); }
static void ServicesNativeMeeting(void *p)
{ InfoServicesDrawNativeMeeting(Services(p)); }
static void ServicesNativeCrops(void *p)
{ InfoServicesDrawNativeCrops(Services(p)); }
static void ServicesOracle(void *p)
{ InfoServicesDrawOracle(Services(p)); }
static void ServicesFirehouse(void *p)
{ InfoServicesDrawFirehouse(Services(p)); }
static void ServicesCourthouse(void *p)
{ InfoServicesDrawCourthouse(Services(p)); }
static void ServicesPhysician(void *p)
{ InfoServicesDrawPhysician(Services(p)); }
static void ServicesFestivalSquare(void *p)
{ InfoServicesDrawFestivalSquare(Services(p)); }
static void ServicesZoo(void *p)
{ InfoServicesDrawZoo(Services(p)); }
static void ServicesTemple(void *p,int32_t god)
{ InfoServicesDrawTemple(Services(p),god); }
static void ServicesMansionForeground(void *p)
{ InfoServicesDrawMansionForeground(Services(p)); }

static const InfoMonumentsLiveContext *MonumentsContext(void *p)
{return ((BuildingInfoDrawBindings *)p)->providers.monuments;}
static void MonumentsBullfightSchool(void *p)
{InfoMonumentsDrawBullfightSchool(MonumentsContext(p));}
static void MonumentsFort(void *p)
{InfoMonumentsDrawFort(MonumentsContext(p));}
static void MonumentsMudGatehouse(void *p)
{InfoMonumentsDrawMudGatehouse(MonumentsContext(p));}
static void MonumentsMudTower(void *p)
{InfoMonumentsDrawMudTower(MonumentsContext(p));}
static void MonumentsShipwright(void *p)
{InfoMonumentsDrawShipwright(MonumentsContext(p));}
static void MonumentsDock(void *p)
{InfoMonumentsDrawDock(MonumentsContext(p));}
static void MonumentsFishingWharf(void *p)
{InfoMonumentsDrawFishingWharf(MonumentsContext(p));}
static void MonumentsMilitaryAcademy(void *p)
{InfoMonumentsDrawMilitaryAcademy(MonumentsContext(p));}
static void MonumentsRecruiter(void *p)
{InfoMonumentsDrawRecruiter(MonumentsContext(p));}
static void MonumentsPomegranateFarm(void *p)
{InfoMonumentsDrawPomegranateFarm(MonumentsContext(p));}
static void MonumentsChickpeaFarm(void *p)
{InfoMonumentsDrawChickpeaFarm(MonumentsContext(p));}
static void MonumentsWoodCutter(void *p)
{InfoMonumentsDrawWoodCutter(MonumentsContext(p));}
static void MonumentsJeweler(void *p)
{InfoMonumentsDrawJeweler(MonumentsContext(p));}
static void MonumentsPotter(void *p)
{InfoMonumentsDrawPotter(MonumentsContext(p));}
static void MonumentsFerry(void *p)
{InfoMonumentsDrawFerry(MonumentsContext(p));}
static void MonumentsRoadblock(void *p)
{InfoMonumentsDrawRoadblock(MonumentsContext(p));}
static void MonumentsBrickGatehouse(void *p)
{InfoMonumentsDrawBrickGatehouse(MonumentsContext(p));}
static void MonumentsClayGatehouse(void *p)
{InfoMonumentsDrawClayGatehouse(MonumentsContext(p));}
static void MonumentsBrickTower(void *p)
{InfoMonumentsDrawBrickTower(MonumentsContext(p));}
static void MonumentsClayTower(void *p)
{InfoMonumentsDrawClayTower(MonumentsContext(p));}
static void MonumentsTransportWharf(void *p)
{InfoMonumentsDrawTransportWharf(MonumentsContext(p));}
static void MonumentsWarshipWharf(void *p)
{InfoMonumentsDrawWarshipWharf(MonumentsContext(p));}
static void MonumentsPyramid(void *p)
{InfoMonumentsDrawPyramid(MonumentsContext(p));}
static void MonumentsFigFarm(void *p)
{InfoMonumentsDrawFigFarm(MonumentsContext(p));}
static void MonumentsPapyrusMaker(void *p)
{InfoMonumentsDrawPapyrusMaker(MonumentsContext(p));}
static void MonumentsBrickworks(void *p)
{InfoMonumentsDrawBrickworks(MonumentsContext(p));}
static void MonumentsChariotMaker(void *p)
{InfoMonumentsDrawChariotMaker(MonumentsContext(p));}
static void MonumentsObelisk(void *p)
{InfoMonumentsDrawObelisk(MonumentsContext(p));}
static void MonumentsSphinx(void *p)
{InfoMonumentsDrawSphinx(MonumentsContext(p));}
static void MonumentsSunTemple(void *p)
{InfoMonumentsDrawSunTemple(MonumentsContext(p));}
static void MonumentsMausoleum(void *p)
{InfoMonumentsDrawMausoleum(MonumentsContext(p));}
static void MonumentsGreatLibrary(void *p)
{InfoMonumentsDrawGreatLibrary(MonumentsContext(p));}
static void MonumentsCaesareum(void *p)
{InfoMonumentsDrawCaesareum(MonumentsContext(p));}
static void MonumentsLighthouse(void *p)
{InfoMonumentsDrawLighthouse(MonumentsContext(p));}
static void MonumentsRoyalTomb(void *p)
{InfoMonumentsDrawRoyalTomb(MonumentsContext(p));}
static void MonumentsAbuSimbel(void *p)
{InfoMonumentsDrawAbuSimbel(MonumentsContext(p));}
static void MonumentsLampMaker(void *p)
{InfoMonumentsDrawLampMaker(MonumentsContext(p));}
static void MonumentsPaintMaker(void *p)
{InfoMonumentsDrawPaintMaker(MonumentsContext(p));}

static void (*const connectedCatalog[237])(void *)={
    [37]=MonumentsBullfightSchool,
    [57]=MonumentsFort,
    [58]=MonumentsMudGatehouse,
    [59]=MonumentsMudTower,
    [74]=MonumentsShipwright,
    [75]=MonumentsDock,
    [76]=MonumentsFishingWharf,
    [94]=MonumentsMilitaryAcademy,
    [95]=MonumentsRecruiter,
    [104]=MonumentsPomegranateFarm,
    [105]=MonumentsChickpeaFarm,
    [108]=MonumentsWoodCutter,
    [113]=MonumentsJeweler,
    [114]=MonumentsPotter,
    [136]=MonumentsFerry,
    [138]=MonumentsRoadblock,
    [170]=MonumentsBrickGatehouse,
    [171]=MonumentsClayGatehouse,
    [172]=MonumentsBrickTower,
    [173]=MonumentsClayTower,
    [181]=MonumentsTransportWharf,
    [182]=MonumentsWarshipWharf,
    [183]=MonumentsPyramid,
    [185]=MonumentsMilitaryAcademy,
    [186]=MonumentsMilitaryAcademy,
    [192]=MonumentsDock,
    [196]=MonumentsFigFarm,
    [200]=MonumentsMudGatehouse,
    [201]=MonumentsBrickGatehouse,
    [202]=MonumentsClayGatehouse,
    [203]=MonumentsPapyrusMaker,
    [204]=MonumentsBrickworks,
    [205]=MonumentsChariotMaker,
    [207]=MonumentsObelisk,
    [208]=MonumentsObelisk,
    [210]=MonumentsSphinx,
    [213]=MonumentsSunTemple,
    [222]=MonumentsMausoleum,
    [225]=MonumentsGreatLibrary,
    [227]=MonumentsCaesareum,
    [228]=MonumentsLighthouse,
    [229]=MonumentsRoyalTomb,
    [230]=MonumentsAbuSimbel,
    [232]=MonumentsLampMaker,
    [233]=MonumentsPaintMaker,
    [234]=MonumentsRoyalTomb,
    [235]=MonumentsRoyalTomb,
    [236]=MonumentsRoyalTomb,

    [30]=ServicesBandstand,
    [31]=ServicesBooth,
    [32]=ServicesSenetHouse,
    [33]=ServicesPavilion,
    [34]=ServicesConservatory,
    [35]=ServicesDanceSchool,
    [36]=ServicesJugglerSchool,
    [46]=ServicesApothecary,
    [47]=ServicesMortuary,
    [49]=ServicesDentist,
    [51]=ServicesScribalSchool,
    [53]=ServicesLibrary,
    [55]=ServicesPoliceStation,
    [77]=ServicesMansion,
    [78]=ServicesMansion,
    [79]=ServicesMansion,
    [80]=ServicesMissionPost,
    [81]=ServicesArchitectPost,
    [84]=ServicesPalace,
    [85]=ServicesPalace,
    [86]=ServicesTaxCollector,
    [87]=ServicesTaxCollector,
    [88]=ServicesNativeHut,
    [89]=ServicesNativeMeeting,
    [93]=ServicesNativeCrops,
    [98]=ServicesOracle,
    [167]=ServicesFirehouse,
    [184]=ServicesCourthouse,
    [187]=ServicesPalace,
    [188]=ServicesPalace,
    [189]=ServicesPalace,
    [206]=ServicesPhysician,
    [209]=ServicesFestivalSquare,
    [226]=ServicesZoo,

    [10]=House,[11]=House,[12]=House,[13]=House,[14]=House,[15]=House,[16]=House,
    [17]=House,[18]=House,[19]=House,[20]=House,[21]=House,[22]=House,[23]=House,
    [24]=House,[25]=House,[26]=House,[27]=House,[28]=House,[29]=House,
    [41]=Statue,[42]=Statue,[43]=Statue,[56]=Arch,[99]=Burning,
    [7]=IndustryWaterLift,[90]=IndustryWaterLift,[92]=IndustryWell,
    [100]=IndustryBarley,[101]=IndustryFlax,[102]=IndustryGrain,[103]=IndustryLettuce,
    [106]=IndustryStone,[109]=IndustryClay,[110]=IndustryBrewery,[111]=IndustryWeaver,
    [112]=IndustryWeapons,[115]=IndustryHunting,[161]=IndustryGold,[162]=IndustryGems,
    [177]=IndustryCarpenters,[178]=IndustryBricklayers,[179]=IndustryStonemasons,
    [180]=IndustryWaterSupply,[194]=IndustryCattle,[195]=IndustryReeds,[199]=IndustryWorkCamp,
    [217]=IndustryCopper,[224]=IndustryHenna,[231]=IndustryArtisans
};

void BuildingInfoDrawBindingsInitialize(BuildingInfoDrawBindings *b,
    const BuildingInfoDrawProviders *providers)
{
    b->providers=*providers;b->arithmetic=PercentageScaleValue;
    b->operations=(BuildingInfoLiveOperations){0};
    BuildingInfoLiveOperations *o=&b->operations;o->userData=b;
    if(providers->storage) {
        o->border=Border;o->text=Text;o->centered=Centered;o->outerPanel=Outer;
        o->innerPanel=Inner;o->image=Image;o->bazaar=DrawBazaar;o->granary=DrawGranary;o->storageYard=Storage;
    }
    if(providers->squareButtons)o->arrowDraw=Arrows;
    if(providers->imageButtons)o->imageDraw=Buttons;
    if(providers->city)o->cityBackground=City;
    if(providers->sampleSound)o->playSample=Sample;
    if(providers->content)o->noInfo=NoInfo;
    if(providers->terrain)o->terrain=Terrain;
    if(providers->units) {
        o->legion=Legion;o->transport=DrawTransport;o->warship=DrawWarship;o->legionForeground=LegionForeground;
    }
    if(providers->industry)o->quarry=IndustryQuarry;
    if(providers->services){o->temple=ServicesTemple;o->mansionForeground=ServicesMansionForeground;}
    o->buildingBackground=connectedCatalog;
    if(providers->ui)providers->ui->operations=o;
}

static enum BuildingInfoDrawSupport Common(const BuildingInfoDrawBindings *b)
{
    if(!b||!b->providers.ui||!b->providers.ui->window||!b->providers.storage)
        return InfoDrawMissingContext;
    if(b->arithmetic!=PercentageScaleValue)return InfoDrawDivideFault;
    const BuildingInfoDrawProviders *p=&b->providers;
    const BuildingInfoLiveContext *u=p->ui;
    const StorageInfoDrawContext *d=p->storage;
    if(u->operations!=&b->operations||d->ui!=u)return InfoDrawStateMismatch;
    const BuildingInfoLiveOperations *o=&b->operations;
    if(!o->border||!o->text||!o->centered||!o->outerPanel||!o->innerPanel||
       !o->image||!o->arrowDraw||!o->imageDraw)return InfoDrawMissingContext;
    if(!u->buildings||!u->walkers||!d->layout||!d->text||!d->text->drawing||!d->wrapped||
       !d->wrapped->drawing||!d->layout->innerPanel||!d->layout->outerPanel||
       !d->layout->border||!d->layout->layout||!d->layout->highlight||!d->layout->windowId||
       !d->layout->innerPanel->drawing||!p->squareButtons||!p->imageButtons||
       !u->fontBlack||!u->fontGreen||!u->fontWhite||!u->fontRed||!u->fontTitle||
       !d->fontBlack||!d->fontGreen||!d->fontWhite||!d->fontRed||!d->fontTitle)
        return InfoDrawMissingContext;
    if(!d->fontBlack->drawGlyph||!d->fontGreen->drawGlyph||!d->fontWhite->drawGlyph||
       !d->fontRed->drawGlyph||!d->fontTitle->drawGlyph)return InfoDrawMissingContext;
    const ImageDrawContext *images=d->layout->innerPanel->drawing;
    if(!images->clip||!images->state||!images->surfacePixels||!d->text->selection||
       !d->text->glyphMap||!d->text->numberText||!d->text->currentText||!d->text->centerOffset||
       !d->text->resetFlag||!d->wrapped->selection||!d->wrapped->currentText||
       !d->wrapped->drawing->wordMetrics||!d->wrapped->drawing->lineBuffer||
       !d->wrapped->drawing->maximumWidth||!p->squareButtons->currentImage||
       !p->squareButtons->drawX||!p->squareButtons->drawY||!p->squareButtons->uiRedraw||
       !p->imageButtons->spriteGroupBases||
       !p->imageButtons->drawX||!p->imageButtons->drawY||!p->imageButtons->activeSpriteImage||
       !p->imageButtons->uiRedraw||!p->imageButtons->windowRedrawRequested||!p->imageButtons->forceRefresh)
        return InfoDrawMissingContext;
    if(d->layout->outerPanel->drawing!=images||d->layout->border->drawing!=images||
       p->squareButtons->drawing!=images||
       d->text->layout!=d->layout->layout||d->text->highlight!=d->layout->highlight||
       d->text->windowId!=d->layout->windowId||d->text->windowSevenLayoutBase!=d->layout->windowSevenLayoutBase||
       u->textWidth!=d->text->drawing->cursorX||d->wrapped->drawing->drawState!=d->text->drawing||
       p->imageButtons->drawX!=&images->clip->drawX||p->imageButtons->drawY!=&images->clip->drawY)
        return InfoDrawStateMismatch;
    return InfoDrawReady;
}
static int CityReady(const CityRenderContext *c)
{
    return CityRenderBoundForCurrentMode(c)!=0;
}
static enum BuildingInfoDrawSupport ContentReady(const BuildingInfoDrawBindings *b)
{
    const InfoContentDrawContext *c=b->providers.content;
    if(!c)return InfoDrawMissingContext;
    return c->drawing==b->providers.storage?InfoDrawReady:InfoDrawStateMismatch;
}
static enum BuildingInfoDrawSupport WalkersReady(const BuildingInfoDrawBindings *b)
{
    enum BuildingInfoDrawSupport s=ContentReady(b);if(s!=InfoDrawReady)return s;
    const BuildingInfoDrawProviders *p=&b->providers;
    const InfoWalkerContentContext *w=p->walkers;
    const InfoPreviewContext *v=p->content->previews;
    if(!w||!v||!w->portraitCodes||!w->portraitScripts||!w->portraitImages||!w->fontName||
       !w->fontNameId||!w->supply||!w->traders||!w->classicalNames||!w->imageButtons||
       !v->view||!v->view->state||!v->view->projection||!v->render||!v->surfacePitch||
       !v->previewBase||!v->previewOffsets)return InfoDrawMissingContext;
    if(!w->portraitCodes->portraitCodes||!w->portraitCodes->selectedScenario||
       !w->supply->cities||!w->supply->routeLimits||!w->supply->players||!w->supply->currentPlayer||
       !v->gridOrigin||!v->panelPositionMode||!v->projectedX||!v->projectedY||!v->images||
       !v->imageCount||!v->menuBarImages||!v->captureX||!v->captureY||!v->drawX||
       !v->drawY||!v->drawWidth||!v->drawHeight)return InfoDrawMissingContext;
    const ImageDrawContext *images=p->storage->layout->innerPanel->drawing;
    if(w->content!=p->content||v->ui!=p->ui||v->render!=p->city||v->view->state!=p->city->view||
       v->surfacePixels!=images->surfacePixels||*v->surfacePitch!=images->pitchBytes||
       w->portraitCodes->walkers!=p->ui->walkers||w->portraitCodes->buildings!=p->ui->buildings||
       w->portraitCodes->scripts!=w->portraitScripts||w->imageButtons!=p->imageButtons)
        return InfoDrawStateMismatch;
    return InfoDrawReady;
}
static enum BuildingInfoDrawSupport UnitReady(const BuildingInfoDrawBindings *b)
{
    const BuildingInfoDrawProviders *p=&b->providers;
    const UnitPanelLiveContext *u=p->units;
    if(!u||!u->pixels||!u->images||!u->pixelFormat||!u->pixelReadScratch||!u->formations)
        return InfoDrawMissingContext;
    if(!u->normal.id||!u->title.id||!u->heading.id||!u->description.id||
       !u->focusPrimary||!u->focusSecondary||!u->transportButtonBase||!u->warshipButtonBase||
       !u->experienceIconBase||!u->legionBadgeBase||!u->legionTypeBase||!u->legionMoraleBase||
       !u->legionExperienceBase||!u->charioteerButtonBase||!u->archerButtonBase||
       !u->infantryButtonBase||!u->mapOrientation||!u->activeRecruiterCount)
        return InfoDrawMissingContext;
    const StorageInfoDrawContext *d=p->storage;
    if(u->window!=p->ui->window||u->buildings!=p->ui->buildings||u->walkers!=p->ui->walkers||
       u->formations!=p->ui->formations||u->layout!=d->layout||u->text!=d->text||u->wrapped!=d->wrapped||
       u->textWidth!=p->ui->textWidth||u->images!=d->layout->innerPanel->drawing||
       (const void *)u->pixels->rgb565Pixels!=u->images->surfacePixels||
       u->pixels->rgb565PitchBytes!=u->images->pitchBytes||u->normal.font!=d->fontBlack||
       u->title.font!=d->fontTitle||u->heading.font!=d->fontWhite||u->description.font!=d->fontGreen||
       u->normal.id!=p->ui->fontBlack||u->title.id!=p->ui->fontTitle||
       u->heading.id!=p->ui->fontWhite||u->description.id!=p->ui->fontGreen)
        return InfoDrawStateMismatch;
    return InfoDrawReady;
}
static int IndustryPercentage(int32_t type)
{
    return IndustryFarm(type)||QuarryType(type)||type==StoneQuarry||type==ClayPit||type==Brewery||
        type==Weaver||type==Weaponsmith||type==GoldMine||type==GemstoneMine||type==CarpentersGuild||type==CattleRanch||type==CopperMine;
}
static int IndustryMothball(int32_t type)
{
    switch(type) {
    case BarleyFarm:case FlaxFarm:case GrainFarm:case LettuceFarm:case StoneQuarry:case LimestoneQuarry:case ClayPit:case Brewery:
    case Weaver:case Weaponsmith:case HuntingLodge:case GoldMine:case GemstoneMine:case CattleRanch:case ReedGatherer:case GraniteQuarry:
    case CopperMine:case SandstoneQuarry:case HennaFarm:return 1;
    default:return 0;
    }
}
static enum BuildingInfoDrawSupport IndustryEmploymentReady(const BuildingInfoDrawBindings *b)
{
    const StorageInfoDrawContext *d=b->providers.storage;
    const BuildingInfoLiveContext *u=b->providers.ui;
    const BuildingRecord *selected=&u->buildings[u->window->buildingId];
    if(!d->models||!d->contextIcons||!d->numberSuffix||!d->employeeSuffix)
        return InfoDrawMissingContext;
    if(selected->numWorkers<d->models[selected->buildingType].laborers) {
        if(!d->cityPopulation)return InfoDrawMissingContext;
        if(*d->cityPopulation>0&&selected->housesCovered>=40&&!d->labor)
            return InfoDrawMissingContext;
    }
    return InfoDrawReady;
}
static enum BuildingInfoDrawSupport IndustryReady(const BuildingInfoDrawBindings *b,int32_t type)
{
    enum BuildingInfoDrawSupport s=ContentReady(b);if(s!=InfoDrawReady)return s;
    const BuildingInfoDrawProviders *p=&b->providers;
    const InfoIndustryLiveContext *i=p->industry;
    if(!i)return InfoDrawMissingContext;
    if(i->content!=p->content)return InfoDrawStateMismatch;
    if(QuarryType(type)) {
        if(!b->operations.quarry)return InfoDrawMissingContext;
    } else if(!b->operations.buildingBackground||!b->operations.buildingBackground[type])
        return InfoDrawUnsupportedType;
    const BuildingInfoLiveContext *u=p->ui;
    const BuildingRecord *selected=&u->buildings[u->window->buildingId];
    if(type==Well) {
        const MapHouseWaterContext *water=i->houseWater;
        if(!water||!water->buildingIds||!water->resultX||!water->resultY)
            return InfoDrawMissingContext;
        return water->buildings==u->buildings?InfoDrawReady:InfoDrawStateMismatch;
    }
    if(IndustryPercentage(type)&&!i->percentSuffix)return InfoDrawMissingContext;
    if(u->window->details.roadAccess>0&&IndustryMothball(type)&&(!i->players||!i->currentPlayer))
        return InfoDrawMissingContext;
    /* The quarry adapter captures these actual calendar scalars when forming
     * its unchanged508E00 query context; it does not consume harvest rows. */
    if(QuarryType(type)&&(!i->month||!i->floodSeasonMonth))return InfoDrawMissingContext;
    if(IndustryFarm(type)) {
        const OccupancyState *o=p->content->occupancy;
        if(!o||!o->offsets||!o->terrain||!o->objects||!o->buildings||
           !i->farmProgressMax||!i->month||!i->floodSeasonMonth||!i->food)
            return InfoDrawMissingContext;
        /* The existing query writes only lastOrigin. A small descriptor
         * probe keeps that write local; its grids and objects remain borrowed.
         * Readiness must not advance the actual Native occupancy scratch. */
        OccupancyState probe=*o;
        uint32_t probeOrigin=0;
        probe.lastOrigin=&probeOrigin;
        const uint8_t active=(uint8_t)BuildingHasActiveOccupant(&probe,u->window->buildingId);
        if(!active&&!i->harvestMonths)return InfoDrawMissingContext;
        const FoodSupplyQueryContext *food=i->food;
        if(!food->mapOrigin||!food->currentTile||!food->soilValues||!food->footprints)
            return InfoDrawMissingContext;
        if(food->buildings!=u->buildings)return InfoDrawStateMismatch;
        if(selected->farmWaterAccess!=0&&
           (uint8_t)BuildingIsCropFarm(u->buildings,u->window->buildingId)&&food->occupancy!=o)
            return InfoDrawStateMismatch;
        if(active) {
            /*4FC4F0 draws its actual occupant branch instead of employment. */
            return p->storage->contextIcons?InfoDrawReady:InfoDrawMissingContext;
        }
    }
    return IndustryEmploymentReady(b);
}
static enum BuildingInfoDrawSupport ServicesReady(const BuildingInfoDrawBindings *b)
{
    const InfoServicesLiveContext *s=b->providers.services;
    const StorageInfoDrawContext *d=b->providers.storage;
    if(!s||!s->drawing||!s->players||!s->currentPlayer||!s->month||!s->religionImages||!s->spaceSuffix||!s->percentSuffix||
       !s->squareButtons||!s->taxArrows||!d->labor||!d->cityPopulation||!d->models)
        return InfoDrawMissingContext;
    if(s->drawing!=d||s->squareButtons!=b->providers.squareButtons)
        return InfoDrawStateMismatch;
    return IndustryEmploymentReady(b);
}

static const uint64_t monumentsRequired[237]={
    [BullfightSchool]=UINT64_C(0x1000000),
    [Fort]=UINT64_C(0x100),
    [MudGatehouse]=UINT64_C(0x100),
    [MudTower]=UINT64_C(0x100),
    [Shipwright]=UINT64_C(0x900),
    [Dock]=UINT64_C(0x100),
    [FishingWharf]=UINT64_C(0x80900),
    [MilitaryAcademy]=UINT64_C(0x100),
    [Recruiter]=UINT64_C(0x100),
    [PomegranatesFarm]=UINT64_C(0x800),
    [ChickpeasFarm]=UINT64_C(0x800),
    [WoodCutter]=UINT64_C(0x800),
    [Jeweler]=UINT64_C(0x800),
    [Potter]=UINT64_C(0x800),
    [FerryLanding]=UINT64_C(0x800100),
    [Roadblock]=UINT64_C(0x100),
    [BrickGatehouse]=UINT64_C(0x100),
    [Gatehouse]=UINT64_C(0x100),
    [BrickTower]=UINT64_C(0x100),
    [Tower]=UINT64_C(0x100),
    [TransportWharf]=UINT64_C(0x800100),
    [WarshipWharf]=UINT64_C(0x800100),
    [Pyramid]=UINT64_C(0x300702ff6),
    [MilitaryAcademy2]=UINT64_C(0x100),
    [MilitaryAcademy3]=UINT64_C(0x100),
    [DockUp]=UINT64_C(0x100),
    [FigFarm]=UINT64_C(0x800),
    [MudGatehouseUp]=UINT64_C(0x100),
    [BrickGatehouseUp]=UINT64_C(0x100),
    [GatehouseUp]=UINT64_C(0x100),
    [PapyrusMaker]=UINT64_C(0x800),
    [Brickworks]=UINT64_C(0x800),
    [ChariotMaker]=UINT64_C(0x800),
    [SmallObelisk]=UINT64_C(0x38600c184),
    [LargeObelisk]=UINT64_C(0x38600c184),
    [Sphinx]=UINT64_C(0x981029a4),
    [SunTemple]=UINT64_C(0x3601003b6),
    [Mausoleum]=UINT64_C(0x3001003b6),
    [AlexandriaLibrary]=UINT64_C(0x3001331a6),
    [Caesareum]=UINT64_C(0x3001031ae),
    [Lighthouse]=UINT64_C(0x3001431a6),
    [SmallRoyalTomb]=UINT64_C(0x1f00003186),
    [AbuSimbel]=UINT64_C(0x300003187),
    [LampMaker]=UINT64_C(0x800),
    [PaintMaker]=UINT64_C(0x800),
    [MediumRoyalTomb]=UINT64_C(0x1f00003186),
    [LargeRoyalTomb]=UINT64_C(0x1f00003186),
    [GrandRoyalTomb]=UINT64_C(0x1f00003186),
};
static enum BuildingInfoDrawSupport MonumentsReady(const BuildingInfoDrawBindings *b,int32_t type)
{
    const InfoMonumentsLiveContext *c=b->providers.monuments;
    if(!c)return InfoDrawMissingContext;
    uint64_t available=0;
    if(c->abuSimbelSpots)available|=UINT64_C(1)<<0;
    if(c->buildingCountActive)available|=UINT64_C(1)<<1;
    if(c->buildingCountTotal)available|=UINT64_C(1)<<2;
    if(c->caesareumSpots)available|=UINT64_C(1)<<3;
    if(c->complex)available|=UINT64_C(1)<<4;
    if(c->currentPlayer)available|=UINT64_C(1)<<5;
    if(c->definitions)available|=UINT64_C(1)<<6;
    if(c->drawYAccum)available|=UINT64_C(1)<<7;
    if(c->drawing)available|=UINT64_C(1)<<8;
    if(c->floodState)available|=UINT64_C(1)<<9;
    if(c->goalDefinitionIds)available|=UINT64_C(1)<<10;
    if(c->industry)available|=UINT64_C(1)<<11;
    if(c->kingdomAccess)available|=UINT64_C(1)<<12;
    if(c->landCitizen)available|=UINT64_C(1)<<13;
    if(c->largeObeliskCounts)available|=UINT64_C(1)<<14;
    if(c->largeObeliskSpots)available|=UINT64_C(1)<<15;
    if(c->libraryProgress)available|=UINT64_C(1)<<16;
    if(c->librarySpots)available|=UINT64_C(1)<<17;
    if(c->lighthouseSpots)available|=UINT64_C(1)<<18;
    if(c->mapSweepCountdown)available|=UINT64_C(1)<<19;
    if(c->players)available|=UINT64_C(1)<<20;
    if(c->pyramid)available|=UINT64_C(1)<<21;
    if(c->pyramidReport)available|=UINT64_C(1)<<22;
    if(c->roadAccess)available|=UINT64_C(1)<<23;
    if(c->services)available|=UINT64_C(1)<<24;
    if(c->smallObeliskCounts)available|=UINT64_C(1)<<25;
    if(c->smallObeliskSpots)available|=UINT64_C(1)<<26;
    if(c->sphinxAssignments)available|=UINT64_C(1)<<27;
    if(c->sphinxPercentSpots)available|=UINT64_C(1)<<28;
    if(c->sunTempleReport)available|=UINT64_C(1)<<29;
    if(c->sunTempleSpots)available|=UINT64_C(1)<<30;
    if(c->tileBuildingIds)available|=UINT64_C(1)<<31;
    if(c->tokenEntries)available|=UINT64_C(1)<<32;
    if(c->tokenOperations)available|=UINT64_C(1)<<33;
    if(c->tombReport)available|=UINT64_C(1)<<34;
    if(c->victoryRequired)available|=UINT64_C(1)<<35;
    if(c->victoryStored)available|=UINT64_C(1)<<36;
    if((available&monumentsRequired[type])!=monumentsRequired[type])return InfoDrawMissingContext;
    if(c->drawing!=b->providers.storage)return InfoDrawStateMismatch;
    if(c->industry&&(c->industry!=b->providers.industry||c->industry->content!=b->providers.content))return InfoDrawStateMismatch;
    if(c->services&&(c->services!=b->providers.services||c->services->drawing!=b->providers.storage))return InfoDrawStateMismatch;
    if(c->currentPlayer&&c->industry&&c->industry->currentPlayer!=c->currentPlayer)return InfoDrawStateMismatch;
    if(c->currentPlayer&&c->services&&c->services->currentPlayer!=c->currentPlayer)return InfoDrawStateMismatch;
    if(c->drawYAccum&&c->drawYAccum!=c->drawing->text->drawing->cursorY)return InfoDrawStateMismatch;
    return InfoDrawReady;
}

static enum BuildingInfoDrawSupport BuildingReady(const BuildingInfoDrawBindings *b,int32_t type)
{
    const enum BuildingInfoDrawTypeSupportContext typeSupport=BuildingInfoDrawTypeSupport(type);
    if(typeSupport==InfoDrawMissingTypeProvider||typeSupport==InfoDrawOutsideTypeCatalog)
        return InfoDrawUnsupportedType;
    if(typeSupport==InfoDrawNativeDefault)return InfoDrawReady;
    if(IndustryType(type))return IndustryReady(b,type);
    if(MonumentsType(type))return MonumentsReady(b,type);
    if(ServicesType(type)) {
        if(TempleType(type)&&!b->operations.temple)return InfoDrawMissingContext;
        return ServicesReady(b);
    }
    if(StorageType(type)) {
        const BuildingInfoLiveContext *u=b->providers.ui;
        const StorageInfoDrawContext *d=b->providers.storage;
        if(!u->storage||!u->focusPrimary||!u->focusSecondary||!u->displayMode||!u->foodCount||
           !u->foods||!u->resourceCount||!u->resources||!d->models||!d->labor||!d->cityPopulation||
           !d->kingdomSuppliesGrain||!d->contextIcons||!d->numberSuffix||!d->employeeSuffix)
            return InfoDrawMissingContext;
        if(!u->window->ordersShown&&
           (((type==Bazaar||type==BazaarUp)&&!b->operations.bazaar)||
            ((type==Granary||type==GranaryUp)&&!b->operations.granary)||
            ((type==StorageYard||type==StorageYardUp)&&!b->operations.storageYard)))return InfoDrawMissingContext;
        return InfoDrawReady;
    }
    if(!b->operations.buildingBackground||!b->operations.buildingBackground[type])
        return InfoDrawUnsupportedType;
    if(type==BurningRuin)return ContentReady(b);
    /* Without walkers 0x004FA3C0 returns before its captures and 0x004FA780
       draws only its inner panel and text, as on empty land (mode 1). */
    const InfoWalkerContentContext *const listed=b->providers.walkers;
    enum BuildingInfoDrawSupport s=b->providers.ui->window->walkerCount==0&&listed!=NULL&&
        listed->content==b->providers.content?ContentReady(b):WalkersReady(b);
    if(s!=InfoDrawReady)return s;
    if(type<HouseCrudeHut||type>HousePalatialEstate)return InfoDrawReady;
    const InfoHouseContentContext *h=b->providers.house;
    if(!h||!h->houses||!h->models||!h->roads||!h->trade||!h->listOr||!h->comma||!h->closeParenthesis)
        return InfoDrawMissingContext;
    if(h->walkers!=b->providers.walkers||(const void *)h->houses!=b->providers.ui->buildings)
        return InfoDrawStateMismatch;
    return InfoDrawReady;
}

enum BuildingInfoDrawSupport BuildingInfoDrawBackgroundSupport(
    const BuildingInfoDrawBindings *b)
{
    enum BuildingInfoDrawSupport s=Common(b);if(s!=InfoDrawReady)return s;
    const BuildingInfoDrawProviders *p=&b->providers;
    if(!b->operations.cityBackground||!CityReady(p->city))return InfoDrawMissingCityPass;
    const BuildingInfoLiveContext *u=p->ui;
    if(!u->soundChannels||!u->soundEnabled||!u->soundVolume)return InfoDrawMissingContext;
    const BuildingRecord *selected=&u->buildings[u->window->buildingId];
    int32_t soundType=selected->buildingType;
    if(soundType==Fort) {
        if(selected->subtype==Charioteer)soundType=FortCharioteers;
        if(selected->subtype==Archer)soundType=FortArchers;
        if(selected->subtype==Infantry)soundType=FortInfantry;
    }
    if((uint32_t)soundType>=BuildingTypeCount)return InfoDrawUnsupportedType;
    if(u->window->mode==BuildingInfoModeBuilding&&u->window->firstDraw&&*u->soundEnabled&&u->soundChannels[soundType*BuildingSoundStride]>-1&&
       (!b->operations.playSample||!p->sampleSound||!p->sampleSound->state||!p->sampleSound->operations))
        return InfoDrawMissingSampleSound;
    switch(u->window->mode) {
    case BuildingInfoModeNone:return b->operations.noInfo?ContentReady(b):InfoDrawMissingContext;
    case BuildingInfoModeTerrain: {
        if(u->window->walkerCount==0) {
            if(!b->operations.terrain||!p->terrain||!p->walkers||!p->content||!p->content->previews)
                return InfoDrawMissingContext;
            if(p->terrain->walkers!=p->walkers||p->walkers->content!=p->content||
               p->content->drawing!=p->storage||p->content->previews->ui!=u)
                return InfoDrawStateMismatch;
            /*4FA3C0 returns before capture reads.4FA780 still draws its real
             * inner panel/no-walkers text and sets selection1; do not skip it. */
            return InfoDrawReady;
        }
        s=WalkersReady(b);if(s!=InfoDrawReady)return s;
        if(!b->operations.terrain||!p->terrain||!p->terrain->selectionVoice)
            return InfoDrawMissingContext;
        const InfoWalkerSelectionVoiceContext *voice=p->terrain->selectionVoice;
        if(!voice->sound||!voice->sound->operations||!voice->sound->device||
           !voice->voice||!voice->voice->stream||!voice->voice->voiceNames||!voice->voice->specialVoiceNames||
           !voice->voice->stream->operations||!voice->voice->stream->device)
            return InfoDrawMissingContext;
        if(p->terrain->selectionVoice->ui!=p->ui||p->terrain->selectionVoice->portrait!=p->walkers->portraitCodes)
            return InfoDrawStateMismatch;
        return p->terrain->walkers==p->walkers?InfoDrawReady:InfoDrawStateMismatch;
    }
    case BuildingInfoModeBuilding:return BuildingReady(b,selected->buildingType);
    case BuildingInfoModeLegion:return b->operations.legion?UnitReady(b):InfoDrawMissingContext;
    case BuildingInfoModeWarship:return b->operations.warship?UnitReady(b):InfoDrawMissingContext;
    case BuildingInfoModeTransport:return b->operations.transport?UnitReady(b):InfoDrawMissingContext;
    default:return InfoDrawReady;
    }
}
enum BuildingInfoDrawSupport BuildingInfoDrawForegroundSupport(
    const BuildingInfoDrawBindings *b)
{
    enum BuildingInfoDrawSupport s=Common(b);if(s!=InfoDrawReady)return s;
    const BuildingInfoLiveContext *u=b->providers.ui;
    if(u->window->mode==BuildingInfoModeLegion)return b->operations.legionForeground?UnitReady(b):InfoDrawMissingContext;
    if(u->window->mode==BuildingInfoModeTerrain&&(!u->phraseCounts||!u->focusSecondary))return InfoDrawMissingContext;
    if(u->window->mode!=BuildingInfoModeBuilding)return InfoDrawReady;
    const int32_t type=u->buildings[u->window->buildingId].buildingType;
    if(type==PersonalMansion||type==FamilyMansion)
        return b->operations.mansionForeground?ServicesReady(b):InfoDrawMissingContext;
    /* 0x00504630 is the tax arrows' focus and input. */
    if(type==VillagePalaceUp||type==TownPalaceUp||type==CityPalace||type==TaxCollector||type==TaxCollectorUp)
        return b->operations.palaceForeground?ServicesReady(b):InfoDrawMissingContext;
    if(StorageType(type)&&(!u->focusPrimary||!u->displayMode||!u->resourceCount||!u->foodCount))
        return InfoDrawMissingContext;
    return InfoDrawReady;
}
BuildingInfoDrawResult BuildingInfoDrawBindingsBackground(BuildingInfoDrawBindings *b)
{
    const enum BuildingInfoDrawSupport s=BuildingInfoDrawBackgroundSupport(b);
    if(s==InfoDrawReady)BuildingInfoLiveDrawBackground(b->providers.ui);
    const PercentageScaleStatus a=b?b->arithmetic:PercentageScaleValue;
    const BuildingInfoDrawResult r={a==PercentageScaleValue?s:InfoDrawDivideFault,a};
    return r;
}
BuildingInfoDrawResult BuildingInfoDrawBindingsForeground(BuildingInfoDrawBindings *b)
{
    const enum BuildingInfoDrawSupport s=BuildingInfoDrawForegroundSupport(b);
    if(s==InfoDrawReady)BuildingInfoLiveDrawForeground(b->providers.ui);
    const PercentageScaleStatus a=b?b->arithmetic:PercentageScaleValue;
    const BuildingInfoDrawResult r={s,a};return r;
}
