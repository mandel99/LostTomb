/**
 * Sprite libraries of the monuments that a loaded city shows (native ConstructionLoad: the sphinx and obelisk cases of
 * BuildingConstructionAddToMap run for every saved building and load the stage libraries into their slots).
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { loadSphinxStageLibraries } from "./sphinxWork.js";
import { obeliskUpdateImage } from "./obeliskWork.js";
import { isTempleComplexType, loadTempleComplexLibrary } from "./templeComplexPlacement.js";
import { loadSpriteLibrarySlot } from "./spriteSlots.js";
import { PyramidStyle } from "./pyramidPlacement.js";
import { monumentDefinitionOf } from "./monumentMenu.js";
import { mausoleumSizeOfGoals } from "./mausoleumProgress.js";

/** Library slots of the monument sprite libraries (native slot numbers of SceneLoadMonumentLibraries). */
const SLOT = Object.freeze({
  pyramid: 17, caesareum: 18, lightHouse: 19, libraryA: 20, libraryB: 21, libraryC: 22, libraryExtra: 23,
  mausoleumCarryover: 24, tombThut: 25, abuSimbel: 26, tombTut: 27, tombSeti: 28, tombRam: 29,
});

/** Slot of the extra monument library and the first of the three slots that the goal obelisks take. */
const EXTRA_SLOT = 9;
const OBELISK_FIRST_SLOT = 5;
/** Kind of the monument definitions that are not pyramids (MonumentKindMonument). */
const KIND_MONUMENT = 2;
/** Monument subkinds that have an extra library (game/monuments/Definitions.h). */
const ExtraKind = Object.freeze({ sphinx: 1, obelisk: 2, sunTemple: 3, mausoleum: 4 });
/** Extra libraries of the mausoleum by size. */
const MAUSOLEUM_EXTRA = Object.freeze(["MAUSOLEUM0_EXTRA", "MAUSOLEUM1_EXTRA", "MAUSOLEUM2_EXTRA"]);
/** Goals that choose the extra library, and goals that can load an obelisk library. */
const EXTRA_GOALS = 2;
const OBELISK_GOALS = 3;

/** Monument era (native animationSet) values the scene loader tells apart. */
const ERA_SECOND = 2;
const ERA_FOURTH = 4;
/** Missions whose royal tomb libraries use the finished variants (native missionId 39 to 41, 40 and 41, 41). */
const FIN_THUT_FIRST = 39;
const FIN_TUT_FIRST = 40;
const FIN_SETI_MISSION = 41;

/** Pyramid library of each pyramid style (native switch of SceneLoadMonumentLibraries; other styles load PYRAMID). */
const PYRAMID_LIBRARY = new Map([
  [PyramidStyle.bent, "BENT_PYRAMID"], [PyramidStyle.mudbrick, "MUDBRICK_PYRAMID"],
  [PyramidStyle.stepped, "STEPPED_PYRAMID"], [PyramidStyle.mastaba, "MASTABA"],
]);

/** Scenario title whose extra library is always the mausoleum. */
const MAUSOLEUM_TITLE = "The Glory of Ptolemy";

/**
 * Extra monument library of the scenario goals (native SceneLoadExtraLibrary with ScenarioGetExtraScriptMonument): the
 * first of the two goals that is a sphinx, obelisk, sun temple or mausoleum picks it; without one it is the sphinx.
 * The floor and foundation pictures of the mausoleum are in this library.
 * A scenario with the forced title takes the mausoleum whatever its goals are.
 * @param {ArrayLike<number>} goalDefinitionIds goal definition ids of the scenario
 * @param {string} [title] scenario title of the metadata
 * @returns {string} library name
 */
function extraLibraryOfGoals(goalDefinitionIds, title) {
  let kind = ExtraKind.sphinx;
  if (title === MAUSOLEUM_TITLE) kind = ExtraKind.mausoleum;
  else for (let slot = 0; slot < EXTRA_GOALS; slot++) {
    const id = goalDefinitionIds[slot] ?? 0;
    const definition = id === 0 ? null : monumentDefinitionOf(id);
    if (definition?.kind === KIND_MONUMENT && definition.subkind <= ExtraKind.mausoleum) {
      kind = definition.subkind;
      break;
    }
  }
  if (kind === ExtraKind.obelisk) return "OBELISK_EXTRA";
  if (kind === ExtraKind.sunTemple) return "SUN_TEMPLE_EXTRA";
  if (kind !== ExtraKind.mausoleum) return "SPHINX_EXTRA";
  return MAUSOLEUM_EXTRA[mausoleumSizeOfGoals(goalDefinitionIds)];
}

/**
 * First stage library of the obelisk that a goal slot asks for (native ScenarioMonumentSlotObeliskType with the names of
 * SceneLoadObeliskLibrary).
 * @param {ArrayLike<number>|undefined} goalDefinitionIds goal definition ids of the scenario
 * @param {number} slot goal slot, 0 to 2
 * @returns {string|null} library name, or null when the goal is no obelisk
 */
function goalObeliskLibrary(goalDefinitionIds, slot) {
  const definition = monumentDefinitionOf(goalDefinitionIds?.[slot] ?? 0);
  if (definition.kind !== KIND_MONUMENT || definition.subkind !== ExtraKind.obelisk) return null;
  return definition.size === 0 ? "Obelisk3x3a" : "Obelisk5x5a";
}

/**
 * Loads the first stage of the obelisk of a goal slot again (native SceneLoadObeliskLibrary), as after an obelisk is
 * removed; nothing without a view of the city.
 * @param {Object} state city state with goalDefinitionIds and spriteSlotContext
 * @param {number} slot goal slot, 0 to 2
 * @returns {void}
 */
export function reloadObeliskLibrary(state, slot) {
  const name = goalObeliskLibrary(state.goalDefinitionIds, slot);
  if (name !== null && state.spriteSlotContext) loadSpriteLibrarySlot(state.spriteSlotContext, OBELISK_FIRST_SLOT + slot, name);
}

/**
 * Lists the sprite libraries that the goals of a scenario load after the era set (native SceneLoadExtraLibrary, then
 * SceneLoadObeliskLibraries): the extra library, and the first stage of the obelisk of each goal slot.
 * @param {ArrayLike<number>} goalDefinitionIds goal definition ids of the scenario
 * @param {string} [title] scenario title of the metadata
 * @returns {Array<[number, string]>} slot and library name pairs
 */
export function goalMonumentLibraries(goalDefinitionIds, title) {
  const list = [[EXTRA_SLOT, extraLibraryOfGoals(goalDefinitionIds, title)]];
  for (let slot = 0; slot < OBELISK_GOALS; slot++) {
    const name = goalObeliskLibrary(goalDefinitionIds, slot);
    if (name !== null) list.push([OBELISK_FIRST_SLOT + slot, name]);
  }
  return list;
}

/**
 * Lists the monument sprite libraries of a scene in load order (native SceneLoadMonumentLibraries): the era byte of the
 * scenario picks the set. Era one (and zero) loads the pyramid library of the goal style; era two the royal tomb
 * libraries of the mission; era four Abu Simbel; any other era the full library set.
 * @param {{monumentEra: number, missionId: number, pyramidStyle: number}} scene era byte, mission number and pyramid style
 * @returns {Array<[number, string]>} slot and library name pairs
 */
export function sceneMonumentLibraries(scene) {
  const list = [];
  const load = (slot, name) => list.push([slot, name]);
  const shared = () => {
    load(SLOT.caesareum, "CaesareumDummy");
    load(SLOT.lightHouse, "LtHouseDummy");
    load(SLOT.libraryA, "LibMainDummy");
    load(SLOT.libraryB, "LibMainDummy");
    load(SLOT.libraryC, "LibMainDummy");
    load(SLOT.libraryExtra, "LibExtraDummy");
    load(SLOT.mausoleumCarryover, "MausCarryoverDummy");
  };
  const tombDummies = () => {
    load(SLOT.tombThut, "TombThutDummy");
    load(SLOT.tombTut, "TombTutDummy");
    load(SLOT.tombSeti, "TombSetiDummy");
    load(SLOT.tombRam, "TombRamDummy");
  };
  const era = scene.monumentEra;
  if (era <= 1) {
    load(SLOT.pyramid, PYRAMID_LIBRARY.get(scene.pyramidStyle) ?? "PYRAMID");
    shared();
    tombDummies();
    load(SLOT.abuSimbel, "AbuSimbelDummy");
  } else if (era === ERA_SECOND) {
    load(SLOT.pyramid, "PyramidDummy");
    shared();
    load(SLOT.abuSimbel, "AbuSimbelDummy");
    const mission = scene.missionId;
    load(SLOT.tombThut, mission >= FIN_THUT_FIRST && mission <= FIN_SETI_MISSION ? "TombThutFin" : "TombThut");
    load(SLOT.tombTut, mission === FIN_TUT_FIRST || mission === FIN_SETI_MISSION ? "TombTutFin" : "TombTut");
    load(SLOT.tombSeti, mission === FIN_SETI_MISSION ? "TombSetiFin" : "TombSeti");
    load(SLOT.tombRam, "TombRam");
  } else if (era === ERA_FOURTH) {
    load(SLOT.abuSimbel, "AbuSimbel");
    load(SLOT.pyramid, "PyramidDummy");
    shared();
    tombDummies();
  } else {
    load(SLOT.pyramid, "PyramidDummy");
    tombDummies();
    load(SLOT.caesareum, "Caesareum1");
    load(SLOT.lightHouse, "LtHouse1");
    load(SLOT.libraryA, "LibMaina1");
    load(SLOT.libraryB, "LibMainb1");
    load(SLOT.libraryC, "LibMainc1");
    load(SLOT.libraryExtra, "LibExtra");
    load(SLOT.mausoleumCarryover, "MausCarryover");
    load(SLOT.abuSimbel, "AbuSimbelDummy");
  }
  return list;
}

/**
 * Loads the monument sprite libraries of a scene into their slots (native SceneLoadMonumentLibraries): each slot takes the
 * group table of its new library, so the group pictures follow the new file's image layout.
 * @param {Object} context game context with runtimeImages, imageTags and the sprite cache (sprites)
 * @param {{monumentEra: number, missionId: number, pyramidStyle: number, goalDefinitionIds?: ArrayLike<number>}} scene
 *   era byte, mission number, pyramid style and goal definition ids
 * @returns {Promise<void>} resolves when every library of the scene is in its slot
 */
export async function loadSceneMonumentLibraries(context, scene) {
  for (const [slot, name] of [...sceneMonumentLibraries(scene), ...goalMonumentLibraries(scene.goalDefinitionIds ?? [], scene.title)]) {
    const entry = context.runtimeImages?.[slot];
    if (!entry || entry.count === 0 || entry.name.toLowerCase() === name.toLowerCase()) continue;
    const present = await context.gameFolder.has(`Data/${name}.sg3`);
    loadSpriteLibrarySlot(context, slot, name, present ? await context.sprites.library(name) : null);
  }
}

/**
 * Loads the stage libraries of the saved sphinx and obelisks, and the temple library of a saved complex, into their
 * picture slots.
 * @param {Object} context game context with runtimeImages and imageTags
 * @param {Object} state city state with buildings and city.sphinxStage
 * @returns {void}
 */
export function loadSavedMonumentLibraries(context, state) {
  let sphinx = false;
  for (const record of state.buildings ?? []) {
    if (!record || record.state !== BuildingState.InUse) continue;
    if (record.buildingType === BuildingType.Sphinx) sphinx = true;
    else if (record.buildingType === BuildingType.SmallObelisk || record.buildingType === BuildingType.LargeObelisk) {
      state.spriteSlotContext = context;
      obeliskUpdateImage(state, record.id);
    } else if (isTempleComplexType(record.buildingType)) {
      // Native BuildingConstructionAddToMap on load: a complex loads its god's temple library.
      loadTempleComplexLibrary(context, record.buildingType);
    }
  }
  if (sphinx) loadSphinxStageLibraries(context, state.city?.sphinxStage ?? 0);
}
