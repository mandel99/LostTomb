// Tests for the step back of the mission briefing (js/ui/screens/briefingScreen.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { briefingBackTarget } from "../js/ui/screens/briefingScreen.js";

test("the briefing steps back to the choice screen only when the previous link has choices", () => {
  const campaign = { links: [{ choiceCount: 1 }, { choiceCount: 2 }] };
  assert.equal(briefingBackTarget(campaign, { previousLink: 1 }), "mission-choice");
  assert.equal(briefingBackTarget(campaign, { previousLink: 0 }), null);
  assert.equal(briefingBackTarget(campaign, {}), "campaign-menu");
});
