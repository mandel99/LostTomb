import { test } from "node:test";
import assert from "node:assert/strict";
import { dragPosition, panelDrag } from "../js/ui/scrollbar.js";

/** Drag area of the family and file lists (PlayerSelectionDragScrollbar, LoadDialogDragScrollbar). */
const LIST_DRAG = { left: 464, right: 496, top: 145, bottom: 300, origin: 145, range: 130 };

test("a held press on the list track sets the row in whole percents", () => {
  assert.equal(dragPosition(LIST_DRAG, 470, 145, 20).row, 0);
  // 65 of 130 pixels are 50 percent of the 20 hidden rows.
  assert.equal(dragPosition(LIST_DRAG, 470, 210, 20).row, 10);
  // 64 pixels are 49 percent, cut to row 9.
  assert.equal(dragPosition(LIST_DRAG, 470, 209, 20).row, 9);
  assert.equal(dragPosition(LIST_DRAG, 496, 300, 20).row, 20);
});

test("a press outside the track or on a list that fits does nothing", () => {
  assert.equal(dragPosition(LIST_DRAG, 463, 200, 20), null);
  assert.equal(dragPosition(LIST_DRAG, 497, 200, 20), null);
  assert.equal(dragPosition(LIST_DRAG, 470, 144, 20), null);
  assert.equal(dragPosition(LIST_DRAG, 470, 301, 20), null);
  assert.equal(dragPosition(LIST_DRAG, 470, 200, 0), null);
});

test("the text panels measure from 11 pixels below their top (RichTextHandleScrollbar)", () => {
  const drag = panelDrag(432, 102, 13);
  assert.deepEqual([drag.left, drag.right, drag.top, drag.bottom, drag.range], [433, 473, 128, 284, 156]);
  // The first pixel of the track is already 15 of 156 pixels down: 9 percent.
  assert.deepEqual(dragPosition(drag, 440, 128, 100), { row: 9, position: 15 });
  assert.deepEqual(dragPosition(drag, 440, 284, 100), { row: 100, position: 156 });
});
