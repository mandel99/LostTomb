const W = "file:///C:/Users/Daniel/Documents/ChatGPT/game%20decompile%20and%20rewrite/web/";
const { gameFile } = await import(W + "tests/gameFiles.js");
const { parseSaveGame, scenarioInfo } = await import(W + "js/assets/saveFile.js");
const { parseBuildingModel, parseFigureModel } = await import(W + "js/assets/modelFiles.js");
const { parseBraceRows } = await import(W + "js/core/startup.js");
const { createCityState } = await import(W + "js/sim/cityState.js");
const tick = await import(W + "js/sim/simulationTick.js");
const { attachHostConfig } = await import(W + "js/sim/hostConfig.js");
const parsed = parseSaveGame(gameFile("Save/Khensthoth/My Egyptian City.sav"));
const info = scenarioInfo(parsed);
const models = { building: parseBuildingModel(gameFile("Pharaoh_Model_Normal.txt")), figure: parseFigureModel(gameFile("Figure_model_Normal.txt")), taxSentiment: parseBraceRows(gameFile("Tax_Sentiment_Model_Normal.txt")) };
const state = attachHostConfig(createCityState(parsed), { parsed, info, models });
const g = (n, T) => { const d = parsed.sections[n].data; return new T(d.buffer.slice(d.byteOffset, d.byteOffset + d.byteLength)); };
state.grids = { terrain: g("terrain", Uint32Array), images: g("images", Uint32Array), buildingIds: g("buildingIds", Uint16Array), footprints: g("footprints", Uint8Array), edges: g("edges", Uint8Array), random: g("random", Uint8Array) };
const occ = () => state.buildings.reduce((a, b) => a + (b && b.state === 1 && b.houseSize ? (b.housePopulation ?? 0) : 0), 0);
let last = occ();
console.log(state.buildings.filter(b=>b&&b.state===1&&b.houseSize).slice(0,8).map(b=>[b.buildingType,b.subtype,b.houseSize,b.houseIsMerged,b.housePopulation,state.houseModels[b.subtype]?.maxPeople,b.distanceFromEntry].join(",")).join(" | "));
console.log("start pop", state.city.population, "houses pop", last);
for (let t = 0; t < 51 * 60; t++) {
  const phase = state.tick;
  tick.advanceTick(state);
  const now = occ();
  if (now !== last) { console.log("tick", t, "phase?", phase, "day", state.day, "pop", last, "->", now, "city", state.city.population); last = now; }
  if (now === 0) break;
}
console.log("subtypes now", state.buildings.filter(b=>b&&b.state===1&&b.houseSize).map(b=>b.subtype).join(","));
