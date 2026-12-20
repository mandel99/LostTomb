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
const f = (r, k) => r[k] ?? 0;
const i8 = (v) => ((v & 255) << 24) >> 24;
const gr = (n, s) => (n ? Math.max(1, Math.floor(n * 0 + n)) : 0);
function firstFail(ctx, r, level) {
  const m = ctx.models[level]; if (!m) return "nomodel";
  if (!r.waterAccessState) {
    if ((m.water ?? 0) >= 2) return "water";
    if ((m.water ?? 0) === 1 && !r.hasWellAccess) return "water";
  }
  if (f(r, "houseEntertainment") < (m.entertainment ?? 0)) return "entertainment";
  if (i8(f(r, "houseEducationLevel")) < (m.education ?? 0)) return "education";
  if (f(r, "houseGodCount") < (m.religion ?? 0)) return "religion";
  if (f(r, "houseDentistAccess") < (m.dentist ?? 0)) return "dentist";
  if (f(r, "houseCourthouseAccess") < (m.courthouse ?? 0)) return "courthouse";
  if (i8(f(r, "houseHealthLevel")) < (m.health ?? 0)) return "health";
  if (f(r, "houseFoodVariety") < (m.foodTypes ?? 0)) return "food";
  if (f(r, "housePottery") < (m.pottery ?? 0) && (m.pottery ?? 0) > 0) return "pottery";
  if (m.beer && f(r, "houseBeer") <= 0) return "beer";
  if ((m.linen ?? 0) > 0 && f(r, "houseLinen") < (m.linen ?? 0)) return "linen";
  if ((m.jewelry ?? 0) > 0 && f(r, "houseJewelry") < (m.jewelry ?? 0)) return "jewelry";
  return "ok";
}
const ctx = { models: state.houseModels ?? [], luxuryKinds: state.city?.luxuryKindsAvailable ?? 0 };
const TT=[60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75]; const tmp=()=>state.buildings.map((b,i)=>b&&b.state===1&&TT.includes(b.buildingType)?[i,b.buildingType,b.walkerId,b.prevPartBuildingId,b.walkerSpawnDelay,b.numWorkers,b.x,b.y].join(":"):null).filter(Boolean); const houses = () => state.buildings.filter(b => b && b.state === 1 && b.houseSize);
let lastDay = -1, devolves = {}, tot = {};
const sample = (day) => {
  const hs = houses(); const hist = {};
  for (const h of hs) { const k = firstFail(ctx, h, h.subtype); hist[k] = (hist[k] ?? 0) + 1; }
  const wc = state.walkers.filter(w=>w && w.state===1 && w.type===87).length; const svc = hs.map(h=>h.houseWaterService??0); const gods = hs.map(h=>h.houseGodCount??0); console.log("  carriers", wc, "svc", svc.join(","), "gods", gods.join(","), "priests", state.walkers.filter(w=>w&&w.state===1&&w.type===27).length);
  console.log("  temples", tmp().join(" "), "priests", JSON.stringify(state.walkers.filter(w=>w&&w.state===1&&w.type===27).map(w=>[w.id,w.buildingId,w.x,w.y,w.roamLength,w.direction,w.actionState])));
  const subs = {}; for (const h of hs) subs[h.subtype] = (subs[h.subtype] ?? 0) + 1;
  console.log(`day ${day} pop ${state.city.population} houses ${hs.length} subs ${JSON.stringify(subs)} firstFail ${JSON.stringify(hist)}`);
};
let prevSub = new Map();
for (let t = 0; t < 4_000_000; t++) {
  const d = state.totalDays;
  if (d !== lastDay) {
    if (lastDay >= 0 && (d % 100 === 0)) sample(d);
    lastDay = d;
    for (const h of houses()) prevSub.set(h, h.subtype);
  }
  if (d >= 730) break;
  const before = new Map(); for (const h of houses()) before.set(h, { s: h.subtype, why: firstFail(ctx, h, h.subtype) });
  tick.advanceTick(state);
  for (const [h, b] of before) if (h.subtype < b.s && h.state === 1) { devolves[b.why] = (devolves[b.why] ?? 0) + 1; }
}
sample(state.totalDays);
console.log("devolve causes (first failing at pre-tick):", JSON.stringify(devolves));
