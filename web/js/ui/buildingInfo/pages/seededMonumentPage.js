/**
 * Abu Simbel and Caesareum info pages (native game/ui/BuildingInfoMonumentsLive.c: InfoMonumentsDrawAbuSimbel and
 * InfoMonumentsDrawCaesareum, MonumentGuildText, MonumentDrawPanelTitle). The page shows the guild line (missing
 * guild, guild not coming), the stage line of Abu Simbel and the completion percent of both monuments.
 *
 * Not ported here: the Caesareum stage text (MonumentCaesareumStageText), the work camp line, and the needed-material
 * lines of the Caesareum, whose native report reads the stage and material counts of the scripted monument.
 */
import { expandMonumentText, monumentTokenValues } from "../monumentTokens.js";
import { BuildingType } from "../../../sim/buildMenu.js";
import { BuildingState, WalkerState } from "../../../sim/cityState.js";
import { SeededWalkerType, seededHasFreeSpot, seededProgressPercent, seededStageOf } from "../../../sim/seededMonumentWork.js";
import { BLOCK, WIDTH_BLOCKS, frameTitle, gameText, multiline } from "../buildingInfoPage.js";

/** Text group 178 entries and help ids of the two pages (native MonumentText* values and the help ids 492 and 482). */
export const SEEDED_PAGE = Object.freeze({
  group: 178,
  title: 12,
  percent: 61,
  blocked: 149,
  noStonemasons: 14,
  noCarpenters: 16,
  stonemasonsNotComing: 18,
  carpentersNotComing: 20,
  abuWorking: 141,
  abuWalkers: 142,
  abuHelp: 492,
  caesareumHelp: 482,
});

/** Stage from which Abu Simbel's walkers work the monument (native AbuSimbelWalkersStage). */
const ABU_WALKERS_STAGE = 56;
/** Top of the text lines of the seeded pages and the line height (native MonumentTextY and MonumentLineHeight). */
const TEXT_TOP = 60;
const LINE_HEIGHT = 24;
/** Width of the text lines: the window's blocks less the margins. */
const TEXT_WIDTH = (WIDTH_BLOCKS - 4) * BLOCK;

/**
 * Whether an in-use building of a guild type exists (native MonumentBuilt).
 * @param {Array<Object>} buildings building records
 * @param {number} type guild BuildingType value
 * @returns {boolean} true when one is in use
 */
function guildBuilt(buildings, type) {
  return buildings.some((b) => b && b.state === BuildingState.InUse && b.buildingType === type);
}

/**
 * Whether the city has an active building of the type (native MonumentWorking: the active building count of the type is not zero).
 * @param {number[]} active active building count by building type (state.activeBuildings)
 * @param {number} type guild BuildingType value
 * @returns {boolean} true when the active count of the type is not zero
 */
function guildWorking(active, type) {
  return (active?.[type] ?? 0) !== 0;
}

/**
 * Text of the guild line (native MonumentGuildText): a missing guild, or a guild that does not send its walker.
 * @param {Array<Object>} buildings building records
 * @param {{stonemasonsWanted: boolean, carpentersWanted: boolean, stonemasons: number, carpenters: number}} need needs
 * @param {number[]} active active building count by building type (state.activeBuildings)
 * @returns {number} the text entry, or 0 when the guild line has nothing to say
 */
export function guildLineEntry(buildings, need, active) {
  if (need.stonemasonsWanted) {
    if (!guildBuilt(buildings, BuildingType.StonemasonsGuild)) return SEEDED_PAGE.noStonemasons;
    if (!guildWorking(active, BuildingType.StonemasonsGuild) && need.stonemasons === 0) return SEEDED_PAGE.stonemasonsNotComing;
  }
  if (need.carpentersWanted) {
    if (!guildBuilt(buildings, BuildingType.CarpentersGuild)) return SEEDED_PAGE.noCarpenters;
    if (!guildWorking(active, BuildingType.CarpentersGuild) && need.carpenters === 0) return SEEDED_PAGE.carpentersNotComing;
  }
  return 0;
}

/**
 * Info page of Abu Simbel or Caesareum: the guild line, the Abu Simbel stage line and the completion percent.
 * @param {object} context game context
 * @param {object} view window view (state, buildingId, heightBlocks, building, type)
 * @returns {object[]} nodes
 */
export function seededMonumentPage(context, view) {
  const buildings = view.state?.buildings ?? [];
  const root = view.buildingId - (buildings[view.buildingId]?.subtype ?? 0);
  const rootRecord = buildings[root];
  const abu = rootRecord?.buildingType === BuildingType.AbuSimbel;
  const bindings = abu ? view.state?.monumentAnimation?.abuSimbel : view.state?.monumentAnimation?.caesareum;
  const walkers = (view.state?.walkers ?? []).filter((w) => w && w.state === WalkerState.Alive && w.seededRoot === root);
  const count = (type) => walkers.filter((w) => w.type === type).length;
  const need = {
    stonemasonsWanted: seededHasFreeSpot(buildings, root, bindings ?? [], SeededWalkerType.stoneMason),
    carpentersWanted: seededHasFreeSpot(buildings, root, bindings ?? [], SeededWalkerType.carpenter),
    stonemasons: count(SeededWalkerType.stoneMason),
    carpenters: count(SeededWalkerType.carpenter),
  };
  view.helpId = abu ? SEEDED_PAGE.abuHelp : SEEDED_PAGE.caesareumHelp;
  const nodes = frameTitle(context, view.heightBlocks, SEEDED_PAGE.group, SEEDED_PAGE.title);
  let mainEntry = rootRecord ? guildLineEntry(buildings, need, view.state?.activeBuildings) : SEEDED_PAGE.blocked;
  if (!mainEntry && abu) {
    mainEntry = seededStageOf(rootRecord) < ABU_WALKERS_STAGE ? SEEDED_PAGE.abuWorking : SEEDED_PAGE.abuWalkers;
  }
  if (mainEntry) nodes.push(multiline(32, TEXT_TOP, TEXT_WIDTH, [gameText(context, SEEDED_PAGE.group, mainEntry)]));
  const percent = rootRecord ? seededProgressPercent(rootRecord) : 0;
  if (percent < 100) {
    // The percent text carries the [monument_name] and [percent_complete] tokens (native MonumentDrawExpanded).
    const values = monumentTokenValues(context, view.state ?? {}, {
      buildingId: view.buildingId, buildingType: rootRecord?.buildingType ?? 0, resources: { first: 0, second: 0 },
      caesareum: { percent }, abuSimbelPercent: percent,
    });
    nodes.push(multiline(32, TEXT_TOP + LINE_HEIGHT, TEXT_WIDTH, [expandMonumentText(context, SEEDED_PAGE.percent, values)]));
  }
  return nodes;
}
