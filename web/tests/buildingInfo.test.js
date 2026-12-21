/** Tests of the building info window: kind dispatch, window heights and the pure helpers of its pages. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { BuildingKind, buildingKind, windowHeightBlocks } from "../js/ui/buildingInfo/buildingKinds.js";
import { amountText, employmentEntry, Employment } from "../js/ui/buildingInfo/buildingInfoPage.js";
import { crimeEntry, HouseText } from "../js/ui/buildingInfo/pages/housePage.js";
import { storedRows, storageHeightBlocks, STORAGE_ROWS_MAX } from "../js/ui/buildingInfo/pages/storagePage.js";
import { INDUSTRY_SPECS } from "../js/ui/buildingInfo/pages/industryPage.js";
import { SERVICE_SPECS } from "../js/ui/buildingInfo/pages/servicePage.js";

/** Fake context: each text group entry reads back as "group/entry". */
const context = { texts: { get: (group, entry) => `${group}/${entry}` } };

test("building types dispatch to their info page kind", () => {
  assert.equal(buildingKind(BuildingType.HouseCrudeHut), BuildingKind.House);
  assert.equal(buildingKind(BuildingType.HousePalatialEstate), BuildingKind.House);
  assert.equal(buildingKind(BuildingType.Library), BuildingKind.Service);
  assert.equal(buildingKind(BuildingType.Brewery), BuildingKind.Industry);
  assert.equal(buildingKind(BuildingType.BarleyFarm), BuildingKind.Industry);
  assert.equal(buildingKind(BuildingType.Granary), BuildingKind.Storage);
  assert.equal(buildingKind(BuildingType.StorageYard), BuildingKind.Storage);
  assert.equal(buildingKind(BuildingType.FigFarm), BuildingKind.Monument);
  assert.equal(buildingKind(BuildingType.MudTower), BuildingKind.Monument);
  assert.equal(buildingKind(BuildingType.Road), BuildingKind.Generic);
});

test("window heights follow the height classes, farms are the tallest", () => {
  assert.equal(windowHeightBlocks(BuildingType.HouseCrudeHut), 22);
  assert.equal(windowHeightBlocks(BuildingType.ShrineRa), 16);
  assert.equal(windowHeightBlocks(BuildingType.Booth), 18);
  assert.equal(windowHeightBlocks(BuildingType.Bandstand), 19);
  assert.equal(windowHeightBlocks(BuildingType.Well), 14);
  assert.equal(windowHeightBlocks(BuildingType.BarleyFarm), 24);
});

test("building type constants used by the page sets are defined", () => {
  for (const [name, value] of [...Object.entries(BuildingType)]) {
    assert.notEqual(value, undefined, name);
  }
});

test("house crime entry is the first threshold reached, else thieves", () => {
  assert.equal(crimeEntry(50, [40, 20]), HouseText.NoCrime);
  assert.equal(crimeEntry(30, [40, 20]), HouseText.NoCrime + 1);
  assert.equal(crimeEntry(5, [40, 20]), HouseText.Thieves);
  assert.equal(crimeEntry(5), HouseText.Thieves);
});

test("amount text uses the plural entry except for one", () => {
  assert.equal(amountText(context, 1), " 1 8/10");
  assert.equal(amountText(context, 5), " 5 8/11");
  assert.equal(amountText(context, -3), "-3 8/11");
});

test("employment message follows the native order of checks", () => {
  const full = { numWorkers: 4, housesCovered: 50 };
  assert.equal(employmentEntry(full, 4, 100, false), Employment.EmployeesNeeded);
  assert.equal(employmentEntry({ numWorkers: 4, housesCovered: 10 }, 4, 100, false), Employment.PoorAccess);
  assert.equal(employmentEntry({ numWorkers: 0, housesCovered: 50 }, 4, 0, false), Employment.NoPeopleCity);
  assert.equal(employmentEntry({ numWorkers: 0, housesCovered: 0 }, 4, 100, false), Employment.NoWorkersNearby);
  assert.equal(employmentEntry({ numWorkers: 0, housesCovered: 10 }, 4, 100, false), Employment.PoorAccess);
  assert.equal(employmentEntry({ numWorkers: 0, housesCovered: 50 }, 4, 100, true), Employment.LaborShiftAllocated);
  assert.equal(employmentEntry({ numWorkers: 0, housesCovered: 50 }, 4, 100, false), Employment.LaborShift);
});

test("storage rows list the stored resources, capped at the row limit", () => {
  const stored = Array.from({ length: 36 }, (_, i) => (i % 2 === 0 ? 100 : 0));
  const rows = storedRows({ granaryResourceStored: stored });
  assert.equal(rows.length, STORAGE_ROWS_MAX);
  assert.deepEqual(rows[0], { resource: 0, amount: 100 });
  assert.equal(storedRows({}).length, 0);
  assert.equal(storageHeightBlocks(0), 7);
  assert.equal(storageHeightBlocks(3), 11);
});

test("industry and service specs reference defined resources and types", () => {
  for (const [type, spec] of INDUSTRY_SPECS) {
    assert.notEqual(type, undefined);
    for (const key of ["resource", "raw", "secondary", "halt"]) {
      if (spec[key] !== undefined && spec[key] !== null) assert.notEqual(spec[key], undefined, `${key} of ${type}`);
    }
  }
  assert.equal(INDUSTRY_SPECS.get(BuildingType.Brewery).resource, ResourceId.Beer);
  assert.equal(INDUSTRY_SPECS.get(BuildingType.Brewery).raw, ResourceId.Barley);
  assert.equal(SERVICE_SPECS.get(BuildingType.Library).group, 87);
});
