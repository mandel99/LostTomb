/**
 * The debug view of the city: the value of one map grid on every tile and the city, evolution, building and walker
 * panels, drawn over the finished map frame.
 *
 * Original owners: game/ui/CityDebugGrid.c (CityDebugDrawGridValue), game/rendering/CityObjectLayers.c (CityDrawGridValues),
 * game/ui/DebugInfo.c (the four panels) and game/platform/WindowsDebugPanels.c (the panel switches, and zero for the cells the
 * host does not keep).
 *
 * The four panel switches are the cells that open the grid values, as in the original program; the C host keeps
 * two copies of them. Values that the original only counts in its development build are the zeros of the C host.
 */
import { locateTagImage } from "../core/startup.js";
import { GameFont, glyphOf, textGlyph } from "../ui/gameFont.js";
import { BuildingState, WalkerState } from "../sim/cityState.js";
import { BuildingType } from "../sim/buildMenu.js";
import { calculateHousePopulationTypes } from "../sim/calendarSteps.js";

/** What the debug grid writes on every tile (DebugGridIds.h). */
export const DebugGridMode = Object.freeze({
  none: 0, terrain: 1, bitfields: 2, images: 3, edges: 4, canals: 5, random: 6, walkers: 7, sprites: 8, landCitizen: 9,
  routingDistance: 10, farmWaterAccess: 11, housesCovered: 12, distanceFromEntry: 13, damageRisk: 14, housePopulation: 15,
  desirability: 16, elevation: 17, water: 18, landNoncitizen: 19, buildingDamage: 20, walkersOnTile: 21, oldTypes: 22,
  soldierStrength: 23, walls: 24, roadNetwork: 25, roadSegment: 26, serviceVisits: 27,
});
/** Highest mode; the key steps from none to it. */
export const DEBUG_GRID_LAST = 27;

/** Text colours in RGB565: white labels, green values and red warnings. */
const Colour = Object.freeze({ label: 65535, value: 16122, warning: 63488 });
/** Place of a grid value on its tile. */
const GRID_VALUE_DX = 24;
const GRID_VALUE_DY = 10;
/** Bits of the first service in the service visit word. */
const SERVICE_VISIT_SHIFT = 3;
const SERVICE_VISIT_MASK = 7;
/** Height of the interface area; the panels hang from twice its top edge. */
const DESIGN_HEIGHT = 480;
/** Panel places and sizes in blocks of 16 pixels. */
const PANEL_WIDTH = 192;
const PANEL_WIDTH_BLOCKS = 12;
const PANEL_HEIGHT_BLOCKS = 15;
const BUILDING_PANEL_HEIGHT_BLOCKS = 19;
const PANEL_Y = 220;
const BUILDING_PANEL_Y = 156;
const BLOCK = 16;
/** First panel picture: style 1 of the label panels (PanelBlocksDraw), nine pictures after the six in front of style 0. */
const PANEL_TAG = 284;
const PANEL_FIRST_PICTURE = 15;
/** Text group with the names of the grid modes. */
const GRID_MODE_GROUP = 16;
/** Glyphs are raised three pixels over the pen row (BitmapFontDrawGlyph). */
const GLYPH_RAISE = 3;
/** Draw type of glyphs that take the text colour. */
const SOLID_TYPE = 20;
/** Fonts of the view with the space, the gap and the accent baseline of BitmapTextDrawNative. */
const FONTS = Object.freeze({
  [GameFont.Small]: { space: 4, gap: 1 },
  [GameFont.Black]: { space: 6, gap: 0 },
});
/** Characters the view writes. */
const CHARACTERS = Array.from({ length: 95 }, (_, index) => String.fromCharCode(32 + index)).join("");
/** Walker slots that the docker count reads. */
const WALKER_SLOTS = 2000;
const DOCKER_TYPE = 38;
/** Entries of the route walker id table (native ChunkRouteWalkerIds). */
const ROUTE_SLOTS = 1000;

/**
 * Counts the free route slots (native MessageCountEmptySlots): the entries 1 to 999 of the route walker id table that
 * hold no walker.
 * @param {ArrayLike<number>} [routeOwners] walker id per route slot
 * @returns {number} the free slots
 */
export function freeRouteSlots(routeOwners) {
  let free = 0;
  for (let slot = 1; slot < ROUTE_SLOTS; slot += 1) if ((routeOwners?.[slot] ?? 0) === 0) free += 1;
  return free;
}

/** Rows of the city panel: the first player row, the step to the next player and the last allowed row. */
const CITY_FIRST_ROW = 94;
/** Building types whose stored amount is shown as raw materials. */
const RAW_MATERIAL_TYPES = new Set(["SenetHouse", "Mortuary", "ScribalSchool", "Library", "Shipwright", "Jeweler", "CarpentersGuild",
  "BricklayersGuild", "VillagePalaceUp", "TownPalaceUp", "CityPalace", "CattleRanch", "PapyrusMaker", "Brickworks", "ChariotMaker",
  "Zoo", "ArtisansGuild", "LampMaker", "PaintMaker"].map((name) => BuildingType[name]));

/**
 * Value of a grid mode on one tile (CityDebugDrawGridValue).
 * @param {Object} state city state with grids, buildings and walkers
 * @param {number} mode DebugGridMode value
 * @param {number} tile grid offset
 * @returns {number|null} the value, or null for a mode outside the table
 */
export function debugGridValue(state, mode, tile) {
  const grids = state.grids;
  const building = grids.buildingIds[tile];
  const at = (grid) => grid?.[tile] ?? 0;
  const field = (name) => state.buildings[building]?.[name] ?? 0;
  const heads = grids.tileChain?.gridHeads ?? grids.walkerIds;
  switch (mode) {
    // The original writes the building id in mode 0.
    case DebugGridMode.none: return building;
    case DebugGridMode.terrain: return at(grids.terrain);
    case DebugGridMode.bitfields: return at(grids.footprints);
    case DebugGridMode.images: return at(grids.images);
    case DebugGridMode.edges: return at(grids.edges);
    case DebugGridMode.canals: return at(grids.canalWater);
    case DebugGridMode.random: return at(grids.random);
    case DebugGridMode.walkers: return at(heads);
    case DebugGridMode.sprites: return at(grids.tileDirection);
    case DebugGridMode.landCitizen: return at(grids.citizenRouting);
    case DebugGridMode.routingDistance: return at(grids.routingDistance);
    case DebugGridMode.farmWaterAccess: return field("farmWaterAccess");
    case DebugGridMode.housesCovered: return field("housesCovered");
    case DebugGridMode.distanceFromEntry: return field("distanceFromEntry");
    case DebugGridMode.damageRisk: return field("damageRisk");
    case DebugGridMode.housePopulation: return field("housePopulation");
    case DebugGridMode.desirability: return at(state.desirabilityGrid ?? grids.desirability);
    case DebugGridMode.elevation: return at(grids.elevation);
    case DebugGridMode.water: return at(grids.floodDepth);
    case DebugGridMode.landNoncitizen: return at(grids.noncitizenRouting);
    case DebugGridMode.buildingDamage: return at(grids.heat);
    case DebugGridMode.walkersOnTile: {
      let count = 0;
      for (let id = at(heads); id !== 0 && count < WALKER_SLOTS; id = state.walkers[id]?.nextWalkerIdOnSameTile ?? 0) count += 1;
      return count;
    }
    case DebugGridMode.oldTypes: return state.rubbleTypes?.get(tile) ?? at(grids.oldTypes);
    case DebugGridMode.soldierStrength: return at(state.soldierStrength);
    case DebugGridMode.walls: return at(grids.wallRouting);
    case DebugGridMode.roadNetwork: return at(grids.roadNetwork);
    case DebugGridMode.roadSegment: return at(grids.roadSegment);
    case DebugGridMode.serviceVisits: return (at(grids.serviceVisits) >>> SERVICE_VISIT_SHIFT) & SERVICE_VISIT_MASK;
    default: return null;
  }
}

/** Font writer of the debug view on a canvas: the glyphs of the small and the normal font, tinted on demand. */
class DebugText {
  #fonts = new Map();
  #tinted = new Map();
  /** Pen advance since the last reset (the native text cursor). */
  cursor = 0;

  /**
   * Loads the glyphs of the two fonts.
   * @param {Object} context game context with the sprites and the image tags
   * @returns {Promise<void>} resolves when the glyphs are ready
   */
  async load(context) {
    for (const tag of [GameFont.Small, GameFont.Black]) {
      const first = locateTagImage(context.imageTags, tag);
      if (!first) continue;
      const library = await context.sprites.library(first.library);
      const glyphs = new Map();
      for (const character of CHARACTERS) {
        const glyph = glyphOf(character);
        if (glyph === 0) continue;
        const index = first.imageIndex + glyph - 1;
        const picture = await context.sprites.decode(first.library, index).catch(() => null);
        if (picture) glyphs.set(character, { picture, solid: library.images[index]?.type === SOLID_TYPE });
      }
      this.#fonts.set(tag, glyphs);
    }
  }

  /**
   * Canvas of a glyph in a colour.
   * @param {number} tag font tag
   * @param {string} character glyph character
   * @param {number} colour RGB565 colour
   * @returns {OffscreenCanvas|null} the glyph, or null when the font has none
   */
  #glyph(tag, character, colour) {
    const source = this.#fonts.get(tag)?.get(character);
    if (!source) return null;
    const key = `${tag}:${colour}:${character}`;
    if (!this.#tinted.has(key)) {
      const image = textGlyph(source.picture, colour, source.solid);
      const canvas = new OffscreenCanvas(image.width, image.height);
      canvas.getContext("2d").putImageData(new ImageData(image.data, image.width, image.height), 0, 0);
      this.#tinted.set(key, canvas);
    }
    return this.#tinted.get(key);
  }

  /**
   * Writes a text and advances the cursor, with one space at the end of the text (BitmapTextDrawNative).
   * @param {CanvasRenderingContext2D} ctx target
   * @param {string} text the text
   * @param {number} x pen x
   * @param {number} y pen row
   * @param {number} tag font tag
   * @param {number} colour RGB565 colour
   * @returns {void}
   */
  draw(ctx, text, x, y, tag, colour) {
    const { space, gap } = FONTS[tag];
    let pen = x;
    for (const character of text) {
      const glyph = character === "_" || character === "#" ? null : this.#glyph(tag, character, colour);
      if (glyph) ctx.drawImage(glyph, pen, y - GLYPH_RAISE);
      pen += glyph ? glyph.width + gap : space;
    }
    this.cursor += pen - x + space;
  }

  /**
   * Writes a text centred in a width. The native width counts the glyphs and the gaps like the draw does.
   * @param {CanvasRenderingContext2D} ctx target
   * @param {string} text the text
   * @param {number} x left edge
   * @param {number} y pen row
   * @param {number} width width to centre in
   * @param {number} tag font tag
   * @param {number} colour RGB565 colour
   * @returns {void}
   */
  centre(ctx, text, x, y, width, tag, colour) {
    const { space, gap } = FONTS[tag];
    let measured = 0;
    for (const character of text) {
      const glyph = this.#glyph(tag, character, colour);
      measured += glyph ? glyph.width + gap : space;
    }
    const offset = Math.max(0, Math.trunc((width - measured) / 2));
    this.cursor = offset;
    this.draw(ctx, text, x + offset, y, tag, colour);
  }
}

/**
 * Creates the debug pass of a city view.
 * @param {Object} context game context with sprites, image tags and texts
 * @param {Object} state city state
 * @param {{session: Object, overlay: () => number, pointer: () => {x: number, y: number, moved: boolean}, bound: () => boolean}} source
 *   the cheat session with the panel switches and the grid mode, the current overlay, and the pointer in map canvas pixels
 * @returns {Promise<(ctx: CanvasRenderingContext2D, renderer: Object) => void>} the pass that draws over a finished frame
 */
export async function createDebugPass(context, state, source) {
  const text = new DebugText();
  await text.load(context);
  const blocks = await loadPanelBlocks(context);
  /** Building tile under the pointer and the watched walker, kept between frames as in the original. */
  let watched = 0;

  /**
   * Draws a panel of label blocks (PanelBlocksDraw).
   * @param {CanvasRenderingContext2D} ctx target
   * @param {number} y top edge
   * @param {number} rows height in blocks
   * @returns {void}
   */
  const panel = (ctx, y, rows) => {
    const part = (index, count) => (index === 0 ? 0 : index < count - 1 ? 1 : 2);
    for (let row = 0; row < rows; row += 1) {
      for (let column = 0; column < PANEL_WIDTH_BLOCKS; column += 1) {
        const block = blocks[part(row, rows) * 3 + part(column, PANEL_WIDTH_BLOCKS)];
        if (block) ctx.drawImage(block, column * BLOCK, y + row * BLOCK);
      }
    }
  };

  /**
   * Writes a number with a blank before it and a label after it (UiTextDrawNumber with the prefix '@').
   * @param {CanvasRenderingContext2D} ctx target
   * @param {number} value the number
   * @param {string} label text after the number
   * @param {number} x pen x
   * @param {number} y pen row
   * @param {number} [colour] RGB565 colour
   * @param {string} [prefix] character before the number
   * @returns {void}
   */
  const number = (ctx, value, label, x, y, colour = Colour.value, prefix = "@") => {
    text.draw(ctx, `${prefix}${value}${label}`, x, y, GameFont.Small, colour);
  };

  /** Grid offset under the pointer, 0 off the map. */
  const pointedTile = (renderer) => {
    const { x, y } = source.pointer();
    const tile = renderer.tileAt(x, y);
    return tile ? renderer.gridIndexOf(tile.x, tile.y) : 0;
  };

  /**
   * The city panel (DebugCityDraw): the population lines of the active player and the state counters, without a frame.
   * @param {CanvasRenderingContext2D} ctx target
   * @returns {void}
   */
  const drawCity = (ctx) => {
    const city = state.city;
    // The web city holds the one player of the game; the original steps over the inactive rows of the others.
    if (city.playerActive === 0) return;
    const y = CITY_FIRST_ROW;
    const label = (words, row, colour = Colour.label) => text.draw(ctx, words, text.cursor + 8, row, GameFont.Small, colour);
    const value = (amount, suffix, row, colour = Colour.label, gap = 8) => number(ctx, amount, suffix, text.cursor + gap, row, colour);
    text.cursor = 0;
    label("Pop is ", y - 14);
    value(city.population ?? 0, " ", y - 14);
    label("  tot cap  ", y - 14);
    value(city.totalCapacity ?? 0, " ", y - 14);
    label("  spare cap  ", y - 14);
    value(city.roomInHouses ?? 0, " ", y - 14);
    text.cursor = 0;
    label("  births  ", y);
    value(city.birthsThisYear ?? 0, " ", y);
    label("  deaths  ", y);
    value(city.deathsThisYear ?? 0, " ", y);
    const housed = calculateHousePopulationTypes(state, state.highestBuildingId ?? state.buildings.length - 1);
    const housedColour = housed === city.population ? Colour.label : Colour.warning;
    label("  in houses ", y, housedColour);
    value(housed, " ", y, housedColour);
    text.cursor = 0;
    label("nof_docks=  ", y + 14);
    value(0, "   ", y + 14);
    label("docks_list=  ", y + 14);
    for (let slot = 0; slot < 10; slot += 1) value(city.dockBuildingIds?.[slot] ?? 0, ",  ", y + 14, Colour.label, 4);
    text.cursor = 0;
    label("wine sources =  ", y + 28);
    value(city.luxuryKindsAvailable ?? 0, "   ", y + 28);
    const pointer = source.pointer();
    // Each row: the first value at x 8 and an optional second one 108 pixels after the pen.
    const rows = [
      [42, state.cityOrientation ?? 0, " MAP ROTATION"],
      [56, source.overlay(), " map_style"],
      [70, city.nativesRestless ?? 0, " natives_are_restless", city.walkerGenerationSpawnGate ?? 0, " mission_in_place"],
      [84, 0, " was_in_int", 0, " was_in_set"],
      [98, 0, " alert_messages", 0, " last_alert_message_shown"],
      [112, 0, "Auto removed man mades tiles"],
      [126, 0, " test_value1a", 0, " test_value2a"],
      [140, 0, " test_value3a", 0, " test_value4a"],
      [154, pointer.x, " mouse_x", pointer.y, " mouse_y"],
      [168, pointer.moved ? 1 : 0, " mouse_movement", 0, " side_panel_x1"],
      [182, 0, " building_in_progress"],
    ];
    for (const [dy, first, firstLabel, second, secondLabel] of rows) {
      text.cursor = 0;
      number(ctx, first, firstLabel, 8, y + dy, Colour.label);
      if (secondLabel) number(ctx, second, secondLabel, text.cursor + 108, y + dy, Colour.label);
    }
  };

  /**
   * The evolution panel (DebugEvolutionDraw).
   * @param {CanvasRenderingContext2D} ctx target
   * @param {number} top twice the top edge of the interface area
   * @returns {void}
   */
  const drawEvolution = (ctx, top) => {
    panel(ctx, top + PANEL_Y, PANEL_HEIGHT_BLOCKS);
    text.centre(ctx, "Evolve info (F3)", 0, top + 226, PANEL_WIDTH, GameFont.Black, Colour.label);
    const lines = [
      [8, 246, state.tick ?? 0, " = tick"], [110, 246, state.day ?? 0, " = week"],
      [8, 260, state.month ?? 0, " = month"], [110, 260, state.year ?? 0, " = year"],
      [8, 274, state.highestBuildingId ?? 0, " = last building"], [110, 274, state.highestBuildingEver ?? 0, " = ever"],
      [8, 288, -1, " = no of connects"], [8, 316, 0, " = total connections"], [8, 330, 0, " = evolve error"],
      [8, 344, state.routeSearchCount ?? 0, " = routings"], [8, 358, state.weightedRouteCount ?? 0, " = barb"],
    ];
    for (const [x, y, value, label] of lines) number(ctx, value, label, x, top + y);
  };

  /**
   * The walker panel (DebugWalkerDraw): the walker under the pointer stays watched until the pointer leaves the map.
   * @param {CanvasRenderingContext2D} ctx target
   * @param {Object} renderer city renderer
   * @param {number} top twice the top edge of the interface area
   * @returns {void}
   */
  const drawWalker = (ctx, renderer, top) => {
    panel(ctx, top + PANEL_Y, PANEL_HEIGHT_BLOCKS);
    const tile = pointedTile(renderer);
    const heads = state.grids.tileChain?.gridHeads ?? state.grids.walkerIds;
    if (tile === 0) watched = 0;
    else if ((heads?.[tile] ?? 0) !== 0) watched = heads[tile];
    text.centre(ctx, "Figure info (F1)", 0, top + 226, PANEL_WIDTH, GameFont.Black, Colour.label);
    if (watched === 0) {
      text.centre(ctx, "Not watching a figure", 0, top + 244, PANEL_WIDTH, GameFont.Black, Colour.label);
      number(ctx, 0, " Figs", 8, top + 268);
      number(ctx, 0, " = ever", 110, top + 268);
      number(ctx, freeRouteSlots(state.routeOwners), " free route slots", 8, top + 280);
      return;
    }
    const walker = state.walkers[watched] ?? {};
    number(ctx, watched, " = figure no", 8, top + 244, walker.state !== WalkerState.Alive ? Colour.warning : Colour.value);
    number(ctx, walker.owner ?? 0, " = ruler", 110, top + 244);
    /** Two values side by side, the second after the pen of the first. */
    const pair = (x, y, first, firstLabel, second, secondLabel) => {
      text.cursor = 0;
      number(ctx, first ?? 0, firstLabel, x, top + y);
      number(ctx, second ?? 0, secondLabel, text.cursor + x, top + y);
    };
    pair(8, 268, walker.crossCountryX, ",", walker.crossCountryY, "x,y");
    pair(100, 268, walker.x, ",", walker.y, " map x,y");
    pair(8, 292, (walker.crossCountryX ?? 0) & 15, ",", (walker.crossCountryY ?? 0) & 15, "x,y bits");
    pair(8, 304, walker.buildingId, " = agent_for ", walker.targetBuildingId, " = immigrant_to ");
    pair(8, 316, walker.displacedPeople, " = people ", walker.isGhost, " = ghost ");
    const dockers = state.walkers.filter((other) => other && other.state === WalkerState.Alive && other.type === DOCKER_TYPE).length;
    number(ctx, dockers, " = dockers ", 8, top + 328);
  };

  /**
   * The building panel (DebugBuildingDraw).
   * @param {CanvasRenderingContext2D} ctx target
   * @param {Object} renderer city renderer
   * @param {number} top twice the top edge of the interface area
   * @returns {void}
   */
  const drawBuilding = (ctx, renderer, top) => {
    const y = top + BUILDING_PANEL_Y;
    panel(ctx, y, BUILDING_PANEL_HEIGHT_BLOCKS);
    const tile = pointedTile(renderer);
    const id = tile === 0 ? 0 : state.grids.buildingIds[tile];
    const put = (value, label, x, dy, colour) => number(ctx, value ?? 0, label, x, y + dy, colour);
    text.centre(ctx, "Building info (F4)", 0, y + 6, PANEL_WIDTH, GameFont.Black, Colour.label);
    if (id === 0) {
      text.centre(ctx, "Not over a building", 0, y + 120, PANEL_WIDTH, GameFont.Small, Colour.value);
      put(tile, " = over ptr", 8, 140, Colour.label);
      text.centre(ctx, context.texts.get(GRID_MODE_GROUP, source.session.debugGrid), 8, y + 160, PANEL_WIDTH, GameFont.Small, Colour.label);
      put(0, " = undo_ready", 8, 180, Colour.label);
      put(0, " = undo_valid", 8, 200, Colour.label);
      put(0, " = undo_buildings", 8, 220, Colour.label);
      put(state.buildings[0]?.state ?? 0, " = alive", 8, 240, Colour.label);
      put(0, " = alive", 100, 240, Colour.label);
      text.cursor = 0;
      for (let direction = 0; direction < 8; direction += 1) put(0, ",", text.cursor + 8, 260);
      put(state.redrawRequested ? 1 : 0, " = redraw", 100, 280, Colour.label);
      return;
    }
    const b = state.buildings[id];
    put(id, " = building no", 8, 24, b.state !== BuildingState.InUse ? Colour.warning : Colour.value);
    put(b.buildingType, " = type", 8, 60);
    put(b.subtype, " = sub_type", 100, 60);
    drawStock(ctx, b, y + 72);
    put(b.housePopulation, " = pop", 8, 84);
    put(b.storedAmount, " = goods", 100, 84);
    put(b.housesCovered, " = acc", 8, 96);
    put(b.laborShare, " = rel", 100, 96);
    put(b.immigrantWalkerId, " = immigrant", 8, 108);
    if (b.walkerId2) put(b.walkerId2, " = SUB agent", 100, 108);
    else if (b.walkerId) put(b.walkerId, " = agent", 100, 108);
    put(b.distanceFromEntry, " = rome", 8, 120);
    put(b.roadNetworkId, " = roadnet", 100, 120);
    put(b.housePopulationRoom, " = spare room", 8, 132);
    put(b.damageRisk, " = damage", 100, 132);
    if (b.waterAccessState) put(b.waterAccessState, " = water sup", 8, 144);
    else if (b.hasWellAccess) put(b.hasWellAccess, " = well sup", 8, 144);
    else put(0, " = no water", 8, 144);
    put(b.waterDependency, " = water dep", 100, 144);
    put(b.accessFailureTicks, " = no contact with rome", 8, 156);
    put(b.numWorkers, " = employees", 100, 168);
    put(b.taxCollectorService, " = tax cvr", 8, 180);
    put(b.houseHighestPopulation, " = max pop", 100, 180);
    const isHouse = Boolean(b.houseSize);
    if (isHouse) {
      const services = [[b.houseBoothAccess, "th", 8], [b.houseBandstandAccess, ",", 50], [b.housePavilionAccess, " ", 100],
        [b.houseSenetAccess, "hi", 150], [b.houseZooAccess, "hi", 200]];
      for (const [value, label, x] of services) put(value, label, x, 192);
      const levels = [[b.houseEntertainment, " en", 8], [b.houseEducationLevel, " ed", 50], [b.houseHealthLevel, " he", 100], [b.houseGodCount, " re", 150]];
      for (const [value, label, x] of levels) put(value, label, x, 240);
      const model = state.houseModels?.[b.subtype] ?? {};
      const needs = [[model.entertainment, 8], [model.education, 50], [model.religion, 100], [model.health, 150]];
      for (const [value, x] of needs) number(ctx, value ?? 0, ")", x, y + 252, Colour.value, "(");
    } else {
      put(b.activeShowCount, " shows", 8, 192);
      text.cursor = 0;
      put(b.jugglerShowDays, ", ", 108, 192);
      put(b.musicianShowDays, "  ", text.cursor + 108, 192);
      put(b.dancerShowDays, "  ", text.cursor + 108, 192);
    }
    put(tile, " = over ptr", 8, 204, Colour.label);
    const inventory = isHouse ? b.houseInventory
      : b.buildingType === BuildingType.Bazaar || b.buildingType === BuildingType.BazaarUp ? b.resourceStock : null;
    if (inventory) {
      text.cursor = 0;
      put(inventory[0], " ,", 8, 220);
      put(inventory[9], " ,", text.cursor + 8, 220);
      put(inventory[11], " ,", text.cursor + 8, 220);
      put(inventory[10], " ,", text.cursor + 8, 220);
      put(inventory[8], " goods", text.cursor + 8, 220);
    }
  };

  /**
   * The stock line of the building panel: the links of a water lift, the food of a granary or the raw materials.
   * @param {CanvasRenderingContext2D} ctx target
   * @param {Object} b building record
   * @param {number} y pen row
   * @returns {void}
   */
  const drawStock = (ctx, b, y) => {
    const type = b.buildingType;
    const line = (label, values, step) => {
      text.cursor = 0;
      text.draw(ctx, label, 8, y, GameFont.Small, Colour.value);
      for (const value of values) {
        number(ctx, value ?? 0, " ", text.cursor + 8, y);
        text.cursor -= step;
      }
    };
    // The links of a lift share their words with the bazaar supplies.
    if (type === BuildingType.WaterLift) line("aqua links", [0, 1, 2, 3].map((slot) => b.bazaarSupply?.[slot]), 0);
    else if (type === BuildingType.Granary || type === BuildingType.GranaryUp) {
      line("food", [0, 1, 2, 3, 4, 5, 6].map((slot) => b.granaryResourceStored?.[slot]), 4);
    } else if ((type >= BuildingType.Brewery && type <= BuildingType.Potter) || RAW_MATERIAL_TYPES.has(type)) {
      line("raw_materials", [b.storedAmount], 0);
    }
  };

  /**
   * Writes the grid values on the tiles in view (CityDrawGridValues).
   * @param {CanvasRenderingContext2D} ctx target
   * @param {Object} renderer city renderer
   * @returns {void}
   */
  const drawGrid = (ctx, renderer) => {
    renderer.visitVisibleTiles((tile, x, y) => {
      const value = debugGridValue(state, source.session.debugGrid, tile);
      if (!value) return;
      number(ctx, Math.abs(value | 0), " ", x + GRID_VALUE_DX, y + GRID_VALUE_DY, (value | 0) < 0 ? Colour.warning : Colour.label, " ");
    });
  };

  return (ctx, renderer) => {
    const { panels } = source.session;
    if (panels.building || panels.evolution || panels.walker) drawGrid(ctx, renderer);
    // The panels belong to the city window itself.
    if (!source.bound()) return;
    const top = Math.trunc((renderer.screenHeight() - DESIGN_HEIGHT) / 2) * 2;
    if (panels.city) drawCity(ctx);
    if (panels.evolution) drawEvolution(ctx, top);
    if (panels.building) drawBuilding(ctx, renderer, top);
    if (panels.walker) drawWalker(ctx, renderer, top);
  };
}

/**
 * Loads the nine pictures of the panel blocks.
 * @param {Object} context game context with the sprites and the image tags
 * @returns {Promise<Array<ImageBitmap|null>>} the blocks, row by row
 */
async function loadPanelBlocks(context) {
  const first = locateTagImage(context.imageTags, PANEL_TAG);
  if (!first) return [];
  return Promise.all(Array.from({ length: 9 }, async (_, index) => {
    const image = await context.sprites.decode(first.library, first.imageIndex + PANEL_FIRST_PICTURE + index).catch(() => null);
    return image ? createImageBitmap(new ImageData(image.data, image.width, image.height)) : null;
  }));
}
