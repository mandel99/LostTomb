/**
 * Layout and choice of the editor's selection list (native EditorSelectListOpen, UiSelectionListLive and
 * EditorSelectListChoose).
 */

/** Rows of one column when the caller names none. */
const DEFAULT_ROWS = 26;
/** Panel width of one column in blocks and the item grid in pixels. */
const COLUMN_BLOCKS = 13;
const COLUMN_STEP = 200;
const ROW_STEP = 20;
const ITEM = Object.freeze({ left: 5, top: 14, width: 196, height: 18 });

/**
 * Columns, rows and panel size of a list.
 * @param {number} count items in the list
 * @param {number} rows rows of a column, below 1 for the default
 * @returns {{rows: number, columns: number, widthBlocks: number, heightBlocks: number}} the layout
 */
export function listLayout(count, rows) {
  const used = rows < 1 ? DEFAULT_ROWS : rows;
  const columns = Math.ceil(count / used);
  const several = used < count;
  const visible = Math.min(used, count);
  return {
    rows: used, columns, widthBlocks: several ? COLUMN_BLOCKS * columns : COLUMN_BLOCKS,
    heightBlocks: Math.trunc((visible * (several ? ROW_STEP : ROW_STEP + 1) + 24) / 16),
  };
}

/**
 * Rectangle of an item relative to the list origin.
 * @param {number} index item place in the list
 * @param {number} rows rows of a column
 * @returns {{x: number, y: number, width: number, height: number}} the rectangle
 */
export function listItemRect(index, rows) {
  return {
    x: ITEM.left + COLUMN_STEP * Math.trunc(index / rows), y: ITEM.top + ROW_STEP * (index % rows), width: ITEM.width, height: ITEM.height,
  };
}

/** The two parts of the pharaoh name list and the text of the button that opens the other part. */
const PHARAOH_PARTS = Object.freeze([{ count: 63, textBase: 0 }, { count: 62, textBase: 63 }]);

/**
 * Items of the pharaoh list (EditorOpenAlternateChoice): the later pharaohs in the alternate mode.
 * @param {boolean} alternate whether the later part is shown
 * @returns {{count: number, textBase: number}} number of names and the entry of the first
 */
export function pharaohListPart(alternate) {
  return PHARAOH_PARTS[alternate ? 1 : 0];
}
