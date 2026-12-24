/** Tests of what the finance and education pages draw. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { installDomStub, stubContext, drawnTexts } from "./domStub.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { financePage } from "../js/ui/advisors/pages/financePage.js";
import { educationPage } from "../js/ui/advisors/pages/educationPage.js";

installDomStub();

/** Draws a page and lists its texts. */
async function texts(page, state) {
  return drawnTexts((await Promise.all((await page(stubContext(), { state })).flat(Infinity))).flat(Infinity)).map((entry) => entry.text.trim());
}

test("the finance page names a debt and lowers the interest rate only for a complex of Ra", async () => {
  const state = { buildings: [null, { buildingType: BuildingType.TempleComplexRa }, { buildingType: BuildingType.TempleComplexBast }],
    scenario: { debtInterestRate: 9 }, city: { treasury: -40, taxRate: 12, templeComplexPlaced: 1, templeComplexBuildingId: 1 } };
  const ra = await texts(financePage, state);
  assert.ok(ra.includes("60/3") && ra.includes("40") && ra.includes("4%"));
  state.city.templeComplexBuildingId = 2;
  assert.equal((await texts(financePage, state)).includes("4%"), false);
});

test("the education page counts the working schools and their coverage", async () => {
  const activeBuildings = [];
  activeBuildings[BuildingType.ScribalSchool] = 2;
  const serviceCoverage = [0, 0, 0, 0, 0, 100, 0];
  const drawn = await texts(educationPage, { city: {}, activeBuildings, serviceCoverage });
  assert.ok(drawn.includes("600") && drawn.includes("57/18"));
});

test("the finance page has the two tax arrows, the left one lowering the rate", async () => {
  const steps = [];
  const nodes = (await Promise.all(await financePage(stubContext(), { state: { city: { taxRate: 9 } }, financeActions: { changeTax: (step) => steps.push(step) } }))).flat(Infinity);
  const arrows = nodes.filter((node) => /tax rate$/.test(node?.getAttribute?.("aria-label") ?? node?.attributes?.["aria-label"] ?? ""));
  assert.equal(arrows.length, 2);
  for (const arrow of arrows) arrow.click();
  assert.deepEqual(steps, [-1, 1]);
});
