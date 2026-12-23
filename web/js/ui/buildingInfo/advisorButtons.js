/**
 * The advisor buttons of the building info window (InfoAdvisorButtons, BuildingInfoDrawAdvisorButtons and
 * SidebarTooltipsLive): which advisors a building relates to, drawn as 27 pixel buttons right of the help button.
 * A button shows when the building relates to the advisor and the scenario's menu flag of the advisor is set; its
 * hover tooltip is the image focus id 40 + advisor (BuildingInfo tooltip rule, hoverRules.js), its click opens the advisor.
 */
import { BuildingType, ResourceId } from "../../sim/buildMenu.js";
import { isPendingRequest } from "../../sim/requests.js";
import { burialRequired } from "../../sim/burialGoods.js";
import { monumentResourceRequired, workCampRequired } from "../../sim/monumentDemand.js";
import { FARM_TYPES } from "./buildingKinds.js";
import { imageButton } from "../uiTextures.js";
import { place } from "../dom.js";

const B = BuildingType;

/** Number of advisor slots (the menu flags and the button records). */
export const ADVISOR_SLOTS = 15;
/** Advisor slots the table writes (native advisor ids). */
const Slot = Object.freeze({
  Labor: 1, Military: 2, Navy: 3, Political: 4, Ratings: 5, Trade: 6, Population: 7, Health: 8, Education: 9,
  Entertainment: 10, Religion: 11, Finance: 12, Summary: 13, Monuments: 14,
});
/** Image group of the advisor buttons and the image offset of each slot (BuildingInfoProgramData tutorial records). */
const BUTTON_GROUP = 375;
const BUTTON_OFFSETS = Object.freeze([0, 0, 3, 3, 6, 9, 12, 15, 18, 21, 24, 27, 30, 33, 36]);
/** Left of the first button inside the window and the step between buttons. */
const FIRST_LEFT = 40;
const STEP = 27;
const SIZE = 27;
/** First image focus id of the buttons' hover tooltips. */
const TIP_IMAGE_FIRST = 40;
/** Pending requests inspected for a granary or storage yard (the native loop stops at five). */
const REQUEST_LIMIT = 5;

/** Option category of a house's problem building (BuildingAdvisorOptionCategory), by the building type it names. */
const OPTION_CATEGORY = new Map([
  [B.Bandstand, 13], [B.TemplePtah, 13],
  ...[B.Booth, B.SenetHouse, B.Monuments, B.Library, B.FortGround, B.PoliceStation, B.TriumphalArch].map((t) => [t, 8]),
  ...[B.Pavilion, B.Conservatory, B.DanceSchool, B.JugglerSchool, B.BullfightSchool, B.Plaza].map((t) => [t, 10]),
  ...[B.Gardens, B.FortCharioteers, B.SmallStatue, B.Dentist, B.Fort, B.MudTower].map((t) => [t, 6]),
  ...[B.FortArchers, B.FortInfantry, B.Apothecary].map((t) => [t, 9]),
  ...[B.DistributionCenter, B.ScribalSchool, B.WaterCrossings].map((t) => [t, 11]),
]);
/** Smallest building type kind from which a house's problem maps to the military slot instead of a category. */
const HOUSE_KIND_OFFSET = 30;
const HOUSE_KIND_FIRST_OTHER = 68;
const HOUSE_OTHER_SLOT = 6;

/** Building types of each table row of InfoAdvisorButtons: [types, slots set before Workers, whether Workers applies]. */
const TYPE_ROWS = [
  [[B.Bandstand, B.Booth, B.SenetHouse, B.Pavilion, B.Conservatory, B.DanceSchool, B.JugglerSchool, B.BullfightSchool, B.Zoo], [Slot.Entertainment], true],
  [[B.Plaza, B.Gardens, B.SmallStatue, B.MediumStatue, B.LargeStatue, B.SmallBridge, B.LargeBridge, B.FerryLanding, B.Roadblock], [Slot.Summary], false],
  [[B.FortCharioteers, B.FortArchers, B.FortInfantry, B.Wall], [Slot.Military], false],
  [[B.Apothecary, B.Mortuary, B.Dentist, B.WaterSupply, B.Physician], [Slot.Health], true],
  [[B.ScribalSchool, B.Library], [Slot.Education], true],
  [[B.PoliceStation, B.ArchitectPost, B.Firehouse, B.Courthouse], [Slot.Summary], true],
  [[B.Bazaar, B.FishingWharf, B.BazaarUp, B.CattleRanch], [Slot.Population], true],
  [[B.Shipwright, B.TransportWharf, B.WarshipWharf], [Slot.Navy], true],
  [[B.PersonalMansion, B.FamilyMansion, B.DynastyMansion], [Slot.Political], true],
  [[B.TaxCollector, B.TaxCollectorUp, B.GoldMine, B.VillagePalaceUp, B.TownPalaceUp, B.CityPalace], [Slot.Finance, Slot.Ratings], true],
  [[B.WaterLift], [], true],
  [[B.Well], [Slot.Health], false],
  [[B.Weaponsmith, B.ChariotMaker], [Slot.Military, Slot.Trade], true],
  [[B.HuntingLodge], [Slot.Population], true],
  [[B.CarpentersGuild, B.BricklayersGuild, B.StonemasonsGuild], [Slot.Monuments], true],
  [[B.Pyramid, B.SmallObelisk, B.LargeObelisk, B.Sphinx, B.SunTemple, B.Mausoleum], [Slot.Monuments], false],
  [[B.PapyrusMaker], [Slot.Trade, Slot.Education], true],
  [[B.Brickworks, B.WorkCamp, B.StoneQuarry, B.LimestoneQuarry, B.WoodCutter, B.GraniteQuarry, B.SandstoneQuarry], [], true],
  [[B.MilitaryAcademy, B.Recruiter, B.Gatehouse, B.Tower, B.GatehouseUp], [Slot.Military], true],
  [[B.Dock, B.ClayPit, B.Brewery, B.Weaver, B.Jeweler, B.Potter, B.GemstoneMine, B.DockUp, B.ReedGatherer], [Slot.Trade], true],
];

/** Types whose row also tests the monuments' need of the goods they supply (the Supply call of InfoAdvisorButtons). */
const SUPPLY_TYPES = new Set([
  B.Dock, B.ClayPit, B.Brewery, B.Weaver, B.Jeweler, B.Potter, B.GemstoneMine, B.DockUp, B.ReedGatherer,
  B.MilitaryAcademy, B.Recruiter, B.Gatehouse, B.Tower, B.GatehouseUp, B.StoneQuarry, B.LimestoneQuarry, B.WoodCutter,
  B.GraniteQuarry, B.SandstoneQuarry, B.Weaponsmith, B.ChariotMaker, B.HuntingLodge, B.PapyrusMaker,
]);
/** Resources that count as monument material for the Supply test (native Material). */
const R = ResourceId;
const MATERIALS = new Set([R.Grain, R.GameMeat, R.Weapons, R.Pottery, R.Beer, R.Linen, R.Gems, R.LuxuryGoods, R.Wood, R.Papyrus,
  R.PlainStone, R.Limestone, R.Granite, R.Chariots, R.Sandstone]);
/** Resource each quarry type needs the monuments to ask for (native StoneQuarry, LimestoneQuarry ... cases). */
const QUARRY_RESOURCE = new Map([
  [B.StoneQuarry, R.PlainStone], [B.LimestoneQuarry, R.Limestone], [B.WoodCutter, R.Wood], [B.GraniteQuarry, R.Granite],
  [B.SandstoneQuarry, R.Sandstone],
]);

/**
 * Advisor slots a building relates to (InfoAdvisorButtons), including the monuments slot that the monuments' needs
 * set (Supply, the quarries, the brickworks, the work camp and the guilds).
 * @param {{building: object, type: number, state: object, laborers: number, buildingId: number}} view window view
 * @returns {boolean[]} one flag per advisor slot
 */
export function relatedAdvisors(view) {
  const out = new Array(ADVISOR_SLOTS).fill(false);
  const { building, type } = view;
  const workers = () => { if ((building.numWorkers ?? 0) < view.laborers) out[Slot.Labor] = true; };
  for (const [types, slots, withWorkers] of TYPE_ROWS) {
    if (!types.includes(type)) continue;
    slots.forEach((slot) => { out[slot] = true; });
    if (withWorkers) workers();
  }
  const house = type >= B.HouseCrudeHut && type <= B.HousePalatialEstate;
  if ((SUPPLY_TYPES.has(type) || house) && MATERIALS.has(building.resourceId) && burialRequired(view.state, building.resourceId) !== 0) out[Slot.Monuments] = true;
  if (QUARRY_RESOURCE.has(type) && monumentResourceRequired(view.state, QUARRY_RESOURCE.get(type))) out[Slot.Monuments] = true;
  if (type === B.Brickworks && monumentResourceRequired(view.state, R.Bricks)) out[Slot.Monuments] = true;
  if (type === B.WorkCamp && workCampRequired(view.state)) out[Slot.Monuments] = true;
  if (type === B.Granary || type === B.StorageYard) {
    workers();
    out[type === B.Granary ? Slot.Population : Slot.Trade] = true;
    let seen = 0;
    for (const event of view.state.scenarioEvents ?? []) {
      if (!isPendingRequest(event)) continue;
      if (seen >= REQUEST_LIMIT) break;
      const resource = event.itemRuntimeValue;
      if (type === B.Granary ? resource > ResourceId.ResourceNone && resource <= ResourceId.GameMeat : resource < ResourceId.ResourceStorableEnd) {
        out[Slot.Political] = true;
        break;
      }
      seen++;
    }
  }
  if (house) {
    let kind = building.houseEvolveText ?? 0;
    if (kind < HOUSE_KIND_OFFSET) kind += HOUSE_KIND_OFFSET;
    const slot = kind >= HOUSE_KIND_FIRST_OTHER ? HOUSE_OTHER_SLOT : OPTION_CATEGORY.get(kind) ?? 0;
    if (slot !== 0) out[slot] = true;
    out[Slot.Population] = true;
  }
  if (FARM_TYPES.has(type)) {
    out[Slot.Population] = true;
    workers();
  }
  if (type >= B.ShrineOsiris && type <= B.ShrineGod9) out[Slot.Religion] = true;
  if ((type >= B.TempleOsiris && type <= B.TempleComplexBast) || type === B.FestivalSquare) {
    out[Slot.Religion] = true;
    workers();
  }
  return out;
}

/**
 * Builds the advisor buttons of a building window (BuildingInfoDrawAdvisorButtons): one per related advisor whose
 * menu flag is set, 27 pixels apart from 40 pixels in.
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} rowTop top of the bottom buttons row in window pixels
 * @param {(advisor: number) => void} onPick runs with the advisor slot when a button is clicked
 * @returns {Promise<HTMLElement[]>} the placed buttons
 */
export async function advisorButtonNodes(context, view, rowTop, onPick) {
  if (!view.building || view.buildingId < 0) return [];
  const related = relatedAdvisors(view);
  const flags = view.state.menuFlags;
  const nodes = [];
  let left = FIRST_LEFT;
  for (let slot = 0; slot < ADVISOR_SLOTS; slot++) {
    if (!related[slot] || (flags && flags[slot] === 0)) continue;
    nodes.push(await advisorButton(context, slot, left, rowTop, onPick));
    left += STEP;
  }
  return nodes;
}

/**
 * One advisor button at a place of the window.
 * @param {object} context render context
 * @param {number} slot advisor slot
 * @param {number} left left in window pixels
 * @param {number} top top in window pixels
 * @param {(advisor: number) => void} onPick runs with the advisor slot when the button is clicked
 * @returns {Promise<HTMLElement>} the placed button
 */
async function advisorButton(context, slot, left, top, onPick) {
  const button = await imageButton(context, { tag: BUTTON_GROUP, offset: BUTTON_OFFSETS[slot] }, `Advisor ${slot}`, () => onPick(slot));
  button.dataset.tipImage = String(TIP_IMAGE_FIRST + slot);
  button.style.justifyContent = "flex-start";
  return place(button, left, top, SIZE, SIZE);
}

/**
 * The advisor button of the walker shown (InfoDrawWalker and WalkerListInput): the advisor its phrase points to, when the
 * scenario has it.
 * @param {object} context render context
 * @param {object} view window view (state, openAdvisor)
 * @param {{phraseGroup?: number}} walker the walker shown
 * @param {number} rowTop top of the button row in window pixels
 * @returns {Promise<HTMLElement[]>} the placed button, or none
 */
export async function walkerAdvisorNodes(context, view, walker, rowTop) {
  const slot = walker.phraseGroup ?? 0;
  const flags = view.state?.menuFlags;
  if (slot === 0 || slot >= ADVISOR_SLOTS || (flags && flags[slot] === 0)) return [];
  return [await advisorButton(context, slot, FIRST_LEFT, rowTop, (advisor) => view.openAdvisor?.(advisor))];
}
