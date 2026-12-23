// Tests for the new-items animation of the sidebar build buttons (js/ui/city/cityChrome.js stepButtonAnimation,
// native ImageButtonsDraw).
import { test } from "node:test";
import assert from "node:assert/strict";
import { stepButtonAnimation } from "../js/ui/city/cityChrome.js";

test("a new-items animation shows the pointer picture for 16 frames, then the button's own for 16, and repeats", () => {
  let animation = 1;
  const variants = [];
  for (let frame = 0; frame < 48; frame++) {
    const next = stepButtonAnimation(animation);
    variants.push(next.variant);
    animation = next.animation;
  }
  assert.deepEqual(variants.slice(0, 16), new Array(16).fill(2));
  assert.deepEqual(variants.slice(16, 32), new Array(16).fill(1));
  assert.deepEqual(variants.slice(32, 48), new Array(16).fill(2));
  // The byte never returns to zero by itself: only a click ends the animation.
  assert.notEqual(animation, 0);
});
