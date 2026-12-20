import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSg3 } from "../js/assets/sg3.js";
import { appendRuntimeImage, appendImageTags, systemImageSkip } from "../js/core/startup.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { buildingImage, houseLevelImage, groupRuntimeId, ImageGroup } from "../js/sim/buildingImages.js";

const LIBRARY_FIRST = 5000;
const LIBRARY_COUNT = 1000;

/** A context whose tag g (1-based) is library image g-1, mapped to runtime ids from LIBRARY_FIRST. */
function syntheticContext() {
  const imageTags = Array.from({ length: LIBRARY_COUNT }, (_, index) => ({ library: "lib", imageIndex: index }));
  const runtimeImages = [{ name: "lib", first: LIBRARY_FIRST, count: LIBRARY_COUNT, last: LIBRARY_FIRST + LIBRARY_COUNT - 1, skip: 0 }];
  return { imageTags, runtimeImages };
}

/** Runtime id of a native group in the synthetic context. */
function expectedGroup(group) {
  return LIBRARY_FIRST + group - 1;
}

test("unknown building types write no image", () => {
  const context = syntheticContext();
  assert.equal(buildingImage(context, BuildingType.BuildingNone), 0);
  assert.equal(buildingImage(context, 9999), 0);
});

test("a plain building takes the first runtime image of its group", () => {
  const context = syntheticContext();
  assert.equal(buildingImage(context, BuildingType.Well), expectedGroup(ImageGroup.Well));
  assert.equal(buildingImage(context, BuildingType.TempleGod7), expectedGroup(ImageGroup.TempleOsiris));
  assert.equal(buildingImage(context, BuildingType.TownPalace), expectedGroup(ImageGroup.VillagePalace));
});

test("an unloaded group writes no image", () => {
  const context = { imageTags: [], runtimeImages: [] };
  assert.equal(buildingImage(context, BuildingType.Well), 0);
  assert.equal(groupRuntimeId(context, ImageGroup.Well), null);
});

test("a new house starts as a vacant lot", () => {
  const context = syntheticContext();
  assert.equal(buildingImage(context, BuildingType.HouseCrudeHut), expectedGroup(ImageGroup.VacantLot));
  assert.equal(buildingImage(context, BuildingType.HousePalatialEstate), expectedGroup(ImageGroup.VacantLot));
});

test("house level image adds the unmerged offset and the random variant", () => {
  const context = syntheticContext();
  const firstGroup = expectedGroup(295);
  // Type 10 (crude hut): group 295, two variants, unmerged offset 0.
  assert.equal(houseLevelImage(context, BuildingType.HouseCrudeHut, 0), firstGroup);
  assert.equal(houseLevelImage(context, BuildingType.HouseCrudeHut, 1), firstGroup + 1);
  // Type 11 (sturdy hut): group 295, unmerged offset 2.
  assert.equal(houseLevelImage(context, BuildingType.HouseSturdyHut, 0), firstGroup + 2);
  // Type 29 (palatial estate): group 304, one variant, unmerged offset 1.
  assert.equal(houseLevelImage(context, BuildingType.HousePalatialEstate, 1), expectedGroup(304) + 1);
  assert.equal(houseLevelImage(context, BuildingType.Well, 0), 0);
});

test("native hut variant follows the random byte; the native meeting is two images on", () => {
  const context = syntheticContext();
  assert.equal(buildingImage(context, BuildingType.NativeHut, { random: 0 }), expectedGroup(ImageGroup.NativeHut));
  assert.equal(buildingImage(context, BuildingType.NativeHut, { random: 1 }), expectedGroup(ImageGroup.NativeHut) + 1);
  assert.equal(buildingImage(context, BuildingType.NativeMeeting), expectedGroup(ImageGroup.NativeHut) + 2);
});

test("orientation variants: half-turn temples and causeways, valley temple unmasked", () => {
  const context = syntheticContext();
  assert.equal(buildingImage(context, BuildingType.MortuaryTemple, { orientation: 0 }), expectedGroup(ImageGroup.MortuaryTemple));
  assert.equal(buildingImage(context, BuildingType.MortuaryTemple, { orientation: 2 }), expectedGroup(ImageGroup.MortuaryTemple) + 1);
  assert.equal(buildingImage(context, BuildingType.MortuaryTemple, { orientation: 4 }), expectedGroup(ImageGroup.MortuaryTemple));
  assert.equal(buildingImage(context, BuildingType.Causeway, { orientation: 2 }), expectedGroup(ImageGroup.Causeway) + 1);
  assert.equal(buildingImage(context, BuildingType.ValleyTemple, { orientation: 6 }), expectedGroup(ImageGroup.ValleyTemple) + 3);
});

test("real game files: group tags of the loaded Pharaoh_General library resolve inside its runtime range", (t) => {
  const buffer = gameFile("Data/Pharaoh_General.sg3");
  if (buffer === null) {
    t.skip("game files are not installed");
    return;
  }
  const sg3 = parseSg3(buffer);
  const runtimeImages = [];
  appendRuntimeImage(runtimeImages, "Pharaoh_General", sg3);
  const imageTags = [];
  appendImageTags(imageTags, "Pharaoh_General", sg3, systemImageSkip(0, sg3));
  const context = { runtimeImages, imageTags };
  const entry = runtimeImages[0];
  // Groups beyond this library's tag count are not loaded here, so they write no image.
  const group = 1;
  const image = groupRuntimeId(context, group);
  assert.ok(image !== null && image >= entry.first && image <= entry.last, `image ${image} outside the library`);
  assert.equal(buildingImage(context, BuildingType.Well), 0);
});
