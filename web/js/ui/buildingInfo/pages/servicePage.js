/**
 * Service building info page (InfoServicesDraw* in BuildingInfoServicesLive.c, through Start, Service and
 * ServiceState): the title, the service state line, the workers block, and the description of the schools.
 */
import { BuildingType } from "../../../sim/buildMenu.js";
import {
  BLOCK, WIDTH_BLOCKS, frameTitle, hasRoad, noRoadNode, workersNodes, multiline, gameText,
} from "../buildingInfoPage.js";

/**
 * Text group, title entry and help id of each service (the Start and Service calls of the native draws).
 * Schools with no help id of their own (performer schools) use 0.
 */
export const SERVICE_SPECS = Object.freeze(new Map([
  [BuildingType.Bandstand, { help: 72, group: 71 }],
  [BuildingType.Booth, { help: 71, group: 72 }],
  [BuildingType.SenetHouse, { help: 74, group: 73 }],
  [BuildingType.Pavilion, { help: 73, group: 74 }],
  [BuildingType.Conservatory, { help: 0, group: 75 }],
  [BuildingType.DanceSchool, { help: 0, group: 76 }],
  [BuildingType.JugglerSchool, { help: 0, group: 77 }],
  [BuildingType.BullfightSchool, { help: 0, group: 78 }],
  [BuildingType.Apothecary, { help: 65, group: 81 }],
  [BuildingType.Mortuary, { help: 66, group: 82 }],
  [BuildingType.Physician, { help: 64, group: 83 }],
  [BuildingType.Dentist, { help: 63, group: 84 }],
  [BuildingType.ScribalSchool, { help: 68, group: 85 }],
  [BuildingType.Library, { help: 70, group: 87 }],
  [BuildingType.PoliceStation, { help: 86, group: 88 }],
  [BuildingType.Firehouse, { help: 355, group: 164 }],
  [BuildingType.ArchitectPost, { help: 81, group: 104 }],
  [BuildingType.MissionPost, { help: 8, group: 134 }],
]));

/** Entry of the working service state (Service and ServiceState: 3 when workers are present). */
const WORKING_ENTRY = 3;
const NO_WORKERS_ENTRY = 2;
/** Window y of the service state line and of the mission post text (ServiceState y+56, MissionPost y+106). */
const STATE_Y = 56;
const MISSION_Y = 106;
/** Firehouse description bottom (Description bottom 113). */
const DESCRIPTION_BOTTOM = 113;
const DESCRIPTION_ENTRY = 1;

/**
 * Renders a service building from its spec.
 * @param {object} context game context
 * @param {object} view window view (building, type, heightBlocks, laborers, cityPopulation)
 * @param {{help:number, group:number}} spec service spec
 * @returns {Promise<object[]>} nodes
 */
export async function renderService(context, view, spec) {
  const { building, heightBlocks } = view;
  view.helpId = spec.help || null;
  const nodes = frameTitle(context, heightBlocks, spec.group, 0);
  if (spec.group === SERVICE_SPECS.get(BuildingType.MissionPost).group) {
    nodes.push(multiline(32, MISSION_Y, (WIDTH_BLOCKS - 4) * BLOCK,
      [gameText(context, spec.group, DESCRIPTION_ENTRY)]));
    return nodes;
  }
  if (!hasRoad(building)) nodes.push(noRoadNode(context, STATE_Y));
  else {
    const entry = (building.numWorkers ?? 0) < 1 ? NO_WORKERS_ENTRY : WORKING_ENTRY;
    nodes.push(multiline(32, STATE_Y, (WIDTH_BLOCKS - 4) * BLOCK, [gameText(context, spec.group, entry)]));
  }
  nodes.push(...await workersNodes(context, view));
  if (spec.group === SERVICE_SPECS.get(BuildingType.Firehouse).group) {
    nodes.push(multiline(32, heightBlocks * BLOCK - DESCRIPTION_BOTTOM, (WIDTH_BLOCKS - 4) * BLOCK,
      [gameText(context, spec.group, DESCRIPTION_ENTRY)]));
  }
  return nodes;
}

/**
 * Service page entry point for a service building type.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
export async function servicePage(context, view) {
  const spec = SERVICE_SPECS.get(view.type) ?? { help: 0, group: 0 };
  return renderService(context, view, spec);
}
