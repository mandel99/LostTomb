/**
 * Ambient sound of the city (native WindowsSimulationAmbient.c, AmbientSelectLive.c and the ambient scores of CityGround.c).
 * The tiles around the middle of the view vote for a track, which fades in; scrolling the view fades it out. The locust, frog
 * and hailstorm events ask for their own track in `state.locustSound` (track path, stream and loop, null when silent;
 * locusts.js, godCurses.js) and hold the ambience until their countdown ends.
 */
import { AmbientLoop } from "../assets/media.js";
import { cellTile, cornerCell } from "../render/cameraBounds.js";
import { BuildingType } from "../sim/buildMenu.js";

/** Settings default: the city sound is on at full volume when the settings do not say otherwise. */
const DEFAULT_CITY_VOLUME = 100;
/** Volume change of one frame while the ambience fades in or out (native fade step, volume 0 to 100). */
const FADE_STEP = 5;
const FULL_VOLUME = 100;
/** Folder of the ambience tracks. */
const AMBIENT_FOLDER = "audio/ambient/";
/** Tiles counted on each side of the middle cell of the view. */
const SCORE_REACH = 2;
/** The ground pass starts this far outside the view and covers this much more than it (CityGround.c). */
const PASS_ROWS_ABOVE = 8;
const PASS_COLUMNS_LEFT = 4;
const PASS_EXTRA_ROWS = 14;
const PASS_EXTRA_COLUMNS = 6;
/** Type of a building record that is empty: it votes for nothing. */
const NO_TYPE = -1;
/** A camera on a whole cell may come out a hair below it in floating point. */
const CELL_TOLERANCE = 1e-6;
/** Bit of the edges grid that marks the tile a picture is drawn from. */
const DRAWN_TILE = 64;

/** Kinds of surroundings that vote for a track (native ambientScores index). */
export const AmbientKind = Object.freeze({
  none: -1, housing: 1, industry: 2, farm: 3, monument: 4, desert: 6, meadow: 7, floodplain: 8, rock: 9, water: 10, vegetation: 11,
});
const AMBIENT_KIND_COUNT = 12;

/** Track of each kind; the housing track follows the population. */
const KIND_TRACKS = Object.freeze({
  [AmbientKind.industry]: "industrial.mp3",
  [AmbientKind.farm]: "meadow.mp3",
  // The native compares a monument value that never changes, so the unfinished-monument track is never chosen.
  [AmbientKind.monument]: "monument_f.mp3",
  [AmbientKind.desert]: "desert.mp3",
  [AmbientKind.meadow]: "meadow.mp3",
  [AmbientKind.floodplain]: "floodplain.mp3",
  [AmbientKind.rock]: "rock.mp3",
  [AmbientKind.water]: "water.mp3",
  [AmbientKind.vegetation]: "vegetation.mp3",
});
/** Housing track up to (not including) each population, and the track of a larger city. */
const HOUSING_TRACKS = Object.freeze([[500, "housing1.mp3"], [2000, "housing2.mp3"], [5000, "housing3.mp3"], [8000, "housing4.mp3"]]);
const LARGE_CITY_TRACK = "housing5.mp3";

/** Terrain bits the ambience and the tile sounds look at (TerrainFlags.h). */
export const AmbientTerrain = Object.freeze({
  tree: 1, rock: 2, water: 4, shrub: 16, groundwater: 128, meadow: 2048, floodplain: 1 << 16, marshland: 1 << 18, outsideMap: 1 << 19,
});

const B = BuildingType;
/** Building types that vote for housing, besides the houses (SoundCityBuildingAmbientCategory). */
const HOUSING_TYPES = new Set([
  B.MudWall, B.Bandstand, B.Booth, B.SenetHouse, B.Pavilion, B.Conservatory, B.DanceSchool, B.JugglerSchool, B.BullfightSchool,
  B.Plaza, B.Gardens, B.FortCharioteers, B.SmallStatue, B.MediumStatue, B.LargeStatue, B.FortArchers, B.FortInfantry,
  B.Mortuary, B.Dentist, B.ScribalSchool, B.Library, B.PoliceStation, B.MudGatehouse, B.MudTower, B.Bazaar, B.PersonalMansion,
  B.FamilyMansion, B.DynastyMansion, B.ArchitectPost, B.WaterLift, B.Well, B.MilitaryAcademy, B.Recruiter, B.Irrigation,
  B.ShrineOsiris, B.ShrineRa, B.ShrinePtah, B.ShrineSeth, B.ShrineBast, B.ShrineGod5, B.TempleGod5, B.TempleGod6, B.TempleGod7,
  B.TempleGod8, B.TempleGod9, B.TempleComplexGod5, B.TempleComplexGod6, B.TempleComplexGod7, B.TempleComplexGod8,
  B.TempleComplexGod9, B.Firehouse, B.BrickWall, B.Wall, B.BrickGatehouse, B.Gatehouse, B.BrickTower, B.Tower, B.Courthouse,
  B.Physician, B.Zoo,
]);
/** Building types that vote for industry. */
const INDUSTRY_TYPES = new Set([
  B.Granary, B.StorageYard, B.StorageRoom, B.Shipwright, B.Dock, B.FishingWharf, B.StoneQuarry, B.LimestoneQuarry,
  B.WoodCutter, B.ClayPit, B.Brewery, B.Weaver, B.Weaponsmith, B.Jeweler, B.Potter, B.HuntingLodge, B.FerryLanding, B.GoldMine,
  B.GemstoneMine, B.CarpentersGuild, B.BricklayersGuild, B.StonemasonsGuild, B.TransportWharf, B.WarshipWharf, B.Brickworks,
  B.ChariotMaker, B.CopperMine, B.SandstoneQuarry, B.ArtisansGuild,
]);
/** Building types that vote for a monument. */
const MONUMENT_TYPES = new Set([B.Pyramid, B.Sphinx]);

/**
 * Kind of surroundings a building votes for (SoundCityBuildingAmbientCategory in the ground pass; farms and tax collectors
 * have a category of their own that the ground pass does not count).
 * @param {number} type building type
 * @returns {number} an AmbientKind, or AmbientKind.none
 */
export function buildingAmbientKind(type) {
  if ((type >= B.HouseCrudeHut && type <= B.HousePalatialEstate) || HOUSING_TYPES.has(type)) return AmbientKind.housing;
  if (INDUSTRY_TYPES.has(type)) return AmbientKind.industry;
  return MONUMENT_TYPES.has(type) ? AmbientKind.monument : AmbientKind.none;
}

/**
 * Kind of surroundings a tile without a building votes for (ProfileTerrain).
 * @param {number} terrain terrain flags of the tile
 * @returns {number} an AmbientKind
 */
export function terrainAmbientKind(terrain) {
  const T = AmbientTerrain;
  if ((terrain & T.water) !== 0 && (terrain & T.outsideMap) === 0) return AmbientKind.water;
  if (terrain & T.rock) return AmbientKind.rock;
  if (terrain & T.meadow) return AmbientKind.meadow;
  if (terrain & (T.floodplain | T.marshland)) return AmbientKind.floodplain;
  if (terrain & (T.tree | T.shrub)) return AmbientKind.vegetation;
  return terrain & T.groundwater ? AmbientKind.meadow : AmbientKind.desert;
}

/**
 * Votes of the tiles around the middle cell of the view (the central tiles of the native ground pass).
 * @param {{building: number, terrain: number}[]} tiles drawn tiles: type of the building on it (0 for none) and terrain flags
 * @returns {number[]} votes per AmbientKind
 */
export function ambientScores(tiles) {
  const scores = new Array(AMBIENT_KIND_COUNT).fill(0);
  for (const { building, terrain } of tiles) {
    const kind = building !== 0 ? buildingAmbientKind(building) : terrainAmbientKind(terrain);
    if (kind !== AmbientKind.none) scores[kind] += 1;
  }
  return scores;
}

/**
 * Kind with the most votes, the first one of equals (AmbientSelectLive).
 * @param {number[]} scores votes per AmbientKind
 * @returns {number} the kind, or AmbientKind.none without votes
 */
export function leadingKind(scores) {
  let best = 0;
  let kind = AmbientKind.none;
  scores.forEach((score, index) => {
    if (score > best) {
      best = score;
      kind = index;
    }
  });
  return kind;
}

/**
 * Track of a kind of surroundings.
 * @param {number} kind an AmbientKind
 * @param {number} population population of the city, which chooses the housing track
 * @returns {?string} path of the track, or null when the kind has none
 */
export function kindTrack(kind, population) {
  const file = kind === AmbientKind.housing
    ? (HOUSING_TRACKS.find(([limit]) => population < limit)?.[1] ?? LARGE_CITY_TRACK) : KIND_TRACKS[kind];
  return file ? AMBIENT_FOLDER + file : null;
}

/**
 * Tiles in the cells around the middle of the view, as the native ground pass counts them: the pass starts eight rows above
 * and four columns left of the view and covers fourteen rows and six columns more than it.
 * @param {Object} map the city renderer
 * @param {Object[]} buildings building records by id
 * @returns {{building: number, terrain: number}[]} the drawn tiles there
 */
export function middleTiles(map, buildings) {
  const { terrain, buildingIds, edges } = map;
  if (!terrain || !buildingIds || !edges) return [];
  const { widthTiles, heightTiles } = map.viewport;
  const corner = cornerCell(map.camera, map.viewTurn, map.canvas.width, map.canvas.height, map.viewTop);
  const middleRow = (Math.floor(corner.row + CELL_TOLERANCE) & ~1) - PASS_ROWS_ABOVE + Math.trunc((heightTiles + PASS_EXTRA_ROWS) / 2);
  const middleColumn = Math.floor(corner.column + CELL_TOLERANCE) - PASS_COLUMNS_LEFT + Math.trunc((widthTiles + PASS_EXTRA_COLUMNS) / 2);
  const tiles = [];
  for (let row = middleRow - SCORE_REACH; row <= middleRow + SCORE_REACH; row += 1) {
    for (let column = middleColumn - SCORE_REACH; column <= middleColumn + SCORE_REACH; column += 1) {
      const index = cellTile(row, column, map.viewTurn);
      if (index < 0 || (edges[index] & DRAWN_TILE) === 0) continue;
      const id = buildingIds[index];
      tiles.push({ building: id !== 0 ? buildings?.[id]?.buildingType || NO_TYPE : 0, terrain: terrain[index] });
    }
  }
  return tiles;
}

/**
 * Volume of the ambient channel from the settings: the city sound volume from 0 to 100, as a fraction.
 * @param {{soundCityVolume?: number}} settings settings file values
 * @returns {number} volume from 0 to 1
 */
export function ambientVolume(settings) {
  return Math.min(1, Math.max(0, (settings?.soundCityVolume ?? DEFAULT_CITY_VOLUME) / 100));
}

/** Plays the ambience of the city and the event tracks that the simulation requests, one channel. */
export class AmbientSound {
  #loop;
  /** Event request the channel follows (state.locustSound), null when none. */
  #request = null;
  /** Kind of surroundings selected last (native current stream index, zero at the start). */
  #kind = 0;

  /**
   * @param {Object} gameFolder game folder that reads the sound files
   * @param {Object} [loop] the channel, for tests
   */
  constructor(gameFolder, loop = new AmbientLoop(gameFolder)) {
    this.#loop = loop;
  }

  /**
   * Runs the ambient channel for one frame (WindowsSimulationAmbientUpdate). An event track holds the channel until its
   * countdown ends; then scrolling fades the ambience out, the city, building info and message windows play it, and every
   * other window silences it.
   * @param {Object} state city state with locustSound and the event countdowns
   * @param {{soundCityEnabled?: number, soundCityVolume?: number}} settings settings file values
   * @param {{scrolling: boolean, listening: boolean, tiles: function(): Object[]}} view whether the view scrolls, whether a
   *   window with ambience is in front, and the tiles in the middle of the view
   * @returns {void}
   */
  sync(state, settings, { scrolling, listening, tiles }) {
    const enabled = settings?.soundCityEnabled !== 0;
    const request = enabled ? state.locustSound ?? null : null;
    if (request !== this.#request) {
      this.#request = request;
      if (request) {
        this.#loop.stop();
        this.#loop.volume = ambientVolume(settings);
        void this.#loop.play(request.track);
      } else this.#loop.stop();
    }
    if (!enabled) {
      if (this.#loop.playing) this.#loop.stop();
      return;
    }
    if (request || state.locustCountdown || state.hailstormCountdown || state.frogsCountdown) return;
    if (scrolling) this.#fadeDown();
    else if (listening) this.#select(leadingKind(ambientScores(tiles())), state.city?.population ?? 0, settings);
    else if (this.#loop.playing) this.#loop.stop();
  }

  /**
   * Plays the track of the leading kind (AmbientSelectLive): the same kind gets louder up to the city volume, another one
   * starts its track in silence.
   * @param {number} kind an AmbientKind
   * @param {number} population population of the city
   * @param {Object} settings settings file values
   * @returns {void}
   */
  #select(kind, population, settings) {
    const loop = this.#loop;
    if (kind === this.#kind && loop.playing) {
      const volume = Math.round(loop.volume * 100);
      if (volume < FULL_VOLUME) loop.volume = Math.min((volume + FADE_STEP) / 100, ambientVolume(settings));
      return;
    }
    this.#kind = kind;
    const track = kindTrack(kind, population);
    loop.stop();
    loop.volume = 0;
    if (track) void loop.play(track);
  }

  /**
   * One step of the fade while the view scrolls (SoundStreamFadeDown): below silence the track ends.
   * @returns {void}
   */
  #fadeDown() {
    const loop = this.#loop;
    if (!loop.playing) return;
    const volume = Math.round(loop.volume * 100) - FADE_STEP;
    if (volume >= 0) loop.volume = volume / 100;
    else loop.stop();
  }

  /**
   * Silences the channel.
   * @returns {void}
   */
  stop() {
    this.#request = null;
    this.#kind = 0;
    this.#loop.stop();
  }
}
