// Tests for the venue construction preview (js/render/venueGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawVenueGhost, venueGhostPlan } from "../js/render/venueGhost.js";
import { VenueKind, VenueImageGroup, venueSiteValid } from "../js/sim/venues.js";

const CELLS = 228 * 228;
const ROAD = 64;

/** Builds a city whose roads form a plus at map tile (20, 20). */
function makeCity() {
  const terrain = new Uint32Array(CELLS);
  for (let i = 5; i < 40; i += 1) {
    terrain[20 * 228 + i] = ROAD;
    terrain[i * 228 + 20] = ROAD;
  }
  const grids = { terrain, images: new Uint32Array(CELLS), buildingIds: new Uint16Array(CELLS), footprints: new Uint8Array(CELLS), edges: new Uint8Array(CELLS) };
  return { grids, buildings: [{ state: 0 }], mapOrigin: 0, gridStart: 0, city: {}, walkers: [null] };
}

/** Renderer stub that records the pictures with the tile they were drawn on. */
function stubRenderer() {
  const draws = [];
  let tile = null;
  return {
    draws, viewTurn: 0, tint: 0,
    tileCentre(x, y) { tile = { x, y }; return { sx: 0, sy: 0 }; },
    groupRuntimeId: (group) => group * 1000,
    drawFootprintImage(image) { draws.push({ image, tile, tint: this.tint }); },
  };
}

const ctx = { fillStyle: "", beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { ctx.fills++; }, fills: 0 };

test("a booth on a crossing draws its booth and the stage ground in the valid colour", () => {
  const state = makeCity();
  let site = null;
  for (let y = 19; y <= 20 && !site; y += 1) {
    for (let x = 19; x <= 20; x += 1) if (venueSiteValid(state.grids, state, VenueKind.booth, x, y)) { site = { x, y }; break; }
  }
  const plan = venueGhostPlan(state, VenueKind.booth, site.x, site.y);
  assert.equal(plan.blocked, false);
  const renderer = stubRenderer();
  drawVenueGhost(ctx, renderer, state, site, VenueKind.booth);
  assert.equal(renderer.draws.length, 4);
  assert.ok(renderer.draws.every((d) => d.tint === 8163));
  const booth = renderer.draws.filter((d) => d.image === VenueImageGroup.booth * 1000);
  assert.equal(booth.length, 1);
  assert.deepEqual(booth[0].tile, { x: plan.booth.x, y: plan.booth.y });
  assert.equal(renderer.tint, 0);
});

test("a site off the roads shows a red mask on every tile", () => {
  const state = makeCity();
  const renderer = stubRenderer();
  ctx.fills = 0;
  drawVenueGhost(ctx, renderer, state, { x: 60, y: 60 }, VenueKind.pavilion);
  assert.equal(renderer.draws.length, 0);
  assert.equal(ctx.fills, 16);
});
