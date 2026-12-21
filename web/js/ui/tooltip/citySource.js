/**
 * Connects the tooltip controller to the running city: the map canvas and renderer, the city state and the current
 * overlay. It builds the inputs of the overlay value rules for the tile under the pointer.
 */
import { followLink } from "../../sim/fire.js";
import { storageyardResourceAmount } from "../../sim/storage.js";
import { buildingProblemsText, updateBuildingProblems } from "../../sim/buildingProblems.js";
import { canProduceResource, supplyFromState } from "../../sim/resourceSupply.js";

/** House tax income in the building record is kept in hundredths: native BuildingHouseTaxIncome adds half a unit and divides by 10000. */
const TAX_HALF = 5000;
const TAX_UNIT = 10000;

/**
 * Creates the city source for the tooltip controller.
 * @param {{canvas: HTMLCanvasElement, renderer: object, state: object, overlay: () => number}} city the running city
 * @returns {object} source for `attachCity`
 */
export function createCitySource(city) {
  const { renderer, state } = city;
  return {
    canvas: city.canvas,
    renderer,
    state,
    overlay: city.overlay,
    /**
     * Inputs of the overlay value rules (TooltipHandleOverlayLive) for a tile.
     * @param {{mode: number, tile: {offset: number}, rightDown: boolean, text: Function}} extra setting, tile, button and text lookup
     * @returns {object} the rule input
     */
    overlayInput({ mode, tile, rightDown, text }) {
      const offset = tile.offset;
      const supply = supplyFromState(state);
      return {
        mode, rightDown, window: "city", suppressFlood: 0, tile: offset + 1, overlay: city.overlay(),
        rawBuildingId: renderer.buildingIds?.[offset] ?? 0, terrain: renderer.terrain?.[offset] ?? 0,
        buildings: state.buildings, followLink: (id) => followLink(state.buildings, id),
        fertility: state.grids?.fertility?.[offset] ?? 0, desirability: (state.desirabilityGrid ?? renderer.desirability)?.[offset] ?? 0,
        houseModels: state.houseModels ?? [], canProduce: (resource) => canProduceResource(supply, resource),
        canImportPotentially: supply.canImportPotentially, yardAmount: (id, resource) => storageyardResourceAmount(state, id, resource),
        houseTax: (id) => {
          const building = state.buildings[id];
          return building && building.houseSize !== 0 ? Math.trunc((building.houseTaxIncome + TAX_HALF) / TAX_UNIT) : 0;
        },
        problems: (id) => {
          // The overlay draw refreshes the flags of a building before the tooltip reads them.
          updateBuildingProblems(state, followLink(state.buildings, id));
          return buildingProblemsText(state, followLink, text, id);
        },
        text,
      };
    },
  };
}
