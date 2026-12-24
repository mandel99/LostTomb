/** Tests of the high score list. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { scoreRowShift } from "../js/ui/screens/highScoresScreen.js";

test("the list scroll skips mission slots, not scores", () => {
  const scores = [{ slot: 0 }, { slot: 3 }, { slot: 4 }];
  assert.equal(scoreRowShift(scores, 0), 0);
  assert.equal(scoreRowShift(scores, 1), 0, "the first score is gone, the others move up");
  assert.equal(scoreRowShift(scores, 2), 1, "an empty slot leaves the scores in their place");
  assert.equal(scoreRowShift(scores, 4), 2);
});
