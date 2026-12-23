import test from "node:test";
import assert from "node:assert/strict";
import { updateAdvisorReasons } from "../js/sim/advisorReasons.js";

test("the immigration cause follows the lowest mood cause", () => {
  const causes = [0, 1, 2, 3, 4, 5, 9].map((sentimentLowMoodCause) => {
    const city = { sentimentLowMoodCause };
    updateAdvisorReasons(city);
    return city.migrationReason;
  });
  assert.deepEqual(causes, [5, 2, 1, 3, 0, 4, 5]);
});

test("the health demand names the service most houses miss", () => {
  const demand = (counts) => {
    const city = { ...counts };
    updateAdvisorReasons(city);
    return city.healthDemand;
  };
  assert.equal(demand({}), 0);
  assert.equal(demand({ housesMissingCourthouse: 3, housesMissingAnyCourthouse: 3 }), 1);
  assert.equal(demand({ housesMissingCourthouse: 2, housesMissingAnyCourthouse: 3 }), 4);
  assert.equal(demand({ housesMissingCourthouse: 3, housesMissingDentist: 4 }), 2);
  assert.equal(demand({ housesMissingDentist: 4, housesMissingHealth: 4 }), 2);
  assert.equal(demand({ housesMissingDentist: 4, housesMissingHealth: 5 }), 3);
});

test("the education, entertainment and religion demands compare their counters", () => {
  const city = (counts) => {
    const record = { ...counts };
    updateAdvisorReasons(record);
    return [record.educationDemand, record.entertainmentDemand, record.religionDemand];
  };
  assert.deepEqual(city({}), [0, 0, 0]);
  assert.deepEqual(city({ housesMissingMoreEducation: 2, housesMissingEducation: 1, housesMissingEntertainment: 2,
    housesMissingMoreEntertainment: 1, housesMissingReligion: 1, housesMissingSecondReligion: 2 }), [1, 1, 2]);
  assert.deepEqual(city({ housesMissingMoreEducation: 1, housesMissingEducation: 2, housesMissingMoreEntertainment: 2,
    housesMissingEntertainment: 2, housesMissingReligion: 3, housesMissingThirdReligion: 3 }), [2, 2, 1]);
  assert.deepEqual(city({ housesMissingMoreEducation: 2, housesMissingEducation: 2, housesMissingThirdReligion: 1 }), [3, 0, 3]);
});
