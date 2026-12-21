// Tests for the ambient track request (js/ui/ambientSound.js): the track of the locust sound and the city volume.
import { test } from "node:test";
import assert from "node:assert/strict";
import { ambientTrackFor, ambientVolume } from "../js/ui/ambientSound.js";
import { LOCUST_SOUND } from "../js/sim/locusts.js";

test("the ambient channel plays the track of the locust sound request and nothing otherwise", () => {
  assert.equal(ambientTrackFor({ locustSound: { ...LOCUST_SOUND } }), LOCUST_SOUND.track);
  assert.equal(ambientTrackFor({ locustSound: null }), null);
  assert.equal(ambientTrackFor({}), null);
});

test("the ambient volume follows the city sound volume from 0 to 100", () => {
  assert.equal(ambientVolume({ soundCityVolume: 50 }), 0.5);
  assert.equal(ambientVolume({ soundCityVolume: 250 }), 1);
  assert.equal(ambientVolume({ soundCityVolume: -5 }), 0);
  assert.equal(ambientVolume({}), 1);
});
