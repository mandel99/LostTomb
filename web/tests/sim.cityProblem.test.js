import { test } from "node:test";
import assert from "node:assert/strict";
import { createMessageQueue, MessageSubtype, publish } from "../js/sim/cityMessages.js";
import { sidebarProblem } from "../js/sim/cityProblem.js";

/** City with two disaster messages at tiles 500 and 700 and one old one. */
function city() {
  const queue = createMessageQueue({ subtypeOf: (type) => (type === 5 ? MessageSubtype.Disaster : MessageSubtype.General) });
  const add = (index, sequence, year, tile) => Object.assign(queue.records[index], { type: 5, sequence, year, parameter2: tile });
  add(0, 1, 10, 500);
  add(1, 2, 10, 700);
  add(2, 3, 5, 900);
  return { year: 10, cityMessages: queue, formations: [] };
}

test("clicks cycle through the problems of the last two years, newest first", () => {
  const state = city();
  assert.equal(sidebarProblem(state, 10000), 700);
  assert.equal(sidebarProblem(state, 11000), 500);
  assert.equal(sidebarProblem(state, 12000), 700);
});

test("a click after three seconds starts at the first problem again", () => {
  const state = city();
  sidebarProblem(state, 10000);
  assert.equal(sidebarProblem(state, 14000), 700);
});

test("no problem gives no tile", () => {
  const state = { year: 1, cityMessages: createMessageQueue(), formations: [] };
  assert.equal(sidebarProblem(state, 10000), -1);
});

test("a filed disaster lights the button with a count of 1; a search replaces it with the number of trouble spots", () => {
  const state = city();
  state.month = 0;
  assert.equal(state.cityMessages.problemCount, 0);
  publish(state, 5, { argument1: 800 });
  assert.equal(state.cityMessages.problemCount, 1);
  // The search counts the three problems of the last two years (the old one is left out).
  sidebarProblem(state, 10000);
  assert.equal(state.cityMessages.problemCount, 3);
});

test("a search that finds no trouble spot puts the count back to 0", () => {
  const state = { year: 1, cityMessages: createMessageQueue(), formations: [] };
  state.cityMessages.problemCount = 1;
  assert.equal(sidebarProblem(state, 10000), -1);
  assert.equal(state.cityMessages.problemCount, 0);
});
