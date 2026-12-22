/**
 * Reader of the mouse cursors stored as resources in Pharaoh.exe (native ApplicationWindowCreate loads them with
 * LoadCursorA, game/runtime/ApplicationWindow.c). The executable is a portable executable file: its resource section
 * holds the cursor groups (resource type 12) that name the cursor images (resource type 1). Each image starts with its
 * hot spot and is a two-colour bitmap of twice the cursor height: the colour rows, then the transparency mask rows.
 */

/** Resource types of a cursor image and of a cursor group (RT_CURSOR, RT_GROUP_CURSOR). */
const RESOURCE_CURSOR = 1;
const RESOURCE_CURSOR_GROUP = 12;
/** Byte positions of the executable headers. */
const DOS_HEADER_PE_POSITION = 60;
const FILE_HEADER_SIZE = 24;
const SECTION_HEADER_SIZE = 40;
const RESOURCE_DIRECTORY_INDEX = 2;
const DATA_DIRECTORY_POSITION = 96;
const DATA_DIRECTORY_SIZE = 8;
/** Resource directory layout: the header size and the entry size; the high bit marks a subdirectory. */
const DIRECTORY_HEADER_SIZE = 16;
const DIRECTORY_ENTRY_SIZE = 8;
const SUBDIRECTORY_BIT = 2 ** 31;
/** Cursor group layout: the header size and the size of one entry. */
const GROUP_HEADER_SIZE = 6;
const GROUP_ENTRY_SIZE = 14;
const GROUP_ENTRY_ID_POSITION = 12;
/** Size of the hot spot words before the bitmap of a cursor image. */
const HOT_SPOT_SIZE = 4;

/**
 * Lists the entries of one resource directory.
 * @param {DataView} view view of the executable
 * @param {number} base file position of the resource section
 * @param {number} directory position of the directory inside the section
 * @returns {Array<{id: number, target: number}>} entry ids with their raw target words
 */
function directoryEntries(view, base, directory) {
  const named = view.getUint16(base + directory + 12, true);
  const numbered = view.getUint16(base + directory + 14, true);
  const entries = [];
  for (let i = 0; i < named + numbered; i += 1) {
    const at = base + directory + DIRECTORY_HEADER_SIZE + i * DIRECTORY_ENTRY_SIZE;
    entries.push({ id: view.getUint32(at, true), target: view.getUint32(at + 4, true) });
  }
  return entries;
}

/**
 * Follows the first language entry down to the data entry of a resource.
 * @param {DataView} view view of the executable
 * @param {number} base file position of the resource section
 * @param {number} target raw target word of a name entry
 * @param {(address: number) => number} filePosition maps a virtual address to a file position
 * @returns {{position: number, size: number}} file position and size of the resource data
 */
function resourceData(view, base, target, filePosition) {
  let entry = target;
  while (entry >= SUBDIRECTORY_BIT) entry = directoryEntries(view, base, entry - SUBDIRECTORY_BIT)[0].target;
  return { position: filePosition(view.getUint32(base + entry, true)), size: view.getUint32(base + entry + 4, true) };
}

/**
 * Decodes a two-colour cursor bitmap into RGBA pixels. A mask bit of 1 with a colour bit of 0 is transparent; the
 * other pixels take the palette colour of their colour bit (the cursors of the game have no inverting pixels).
 * @param {DataView} view view of the executable
 * @param {number} position file position of the bitmap header
 * @returns {{width: number, height: number, pixels: Uint8ClampedArray}} the cursor picture, top row first
 */
function decodeBitmap(view, position) {
  const headerSize = view.getUint32(position, true);
  const width = view.getInt32(position + 4, true);
  const height = view.getInt32(position + 8, true) / 2;
  const palette = position + headerSize;
  const colours = [0, 1].map((index) => [2, 1, 0].map((channel) => view.getUint8(palette + index * 4 + channel)));
  const stride = Math.ceil(width / 32) * 4;
  const colourRows = palette + 2 * 4;
  const maskRows = colourRows + stride * height;
  const pixels = new Uint8ClampedArray(width * height * 4);
  for (let row = 0; row < height; row += 1) {
    const source = height - 1 - row;
    for (let column = 0; column < width; column += 1) {
      const shift = 7 - (column % 8);
      const byte = Math.floor(column / 8);
      const colour = (view.getUint8(colourRows + source * stride + byte) >> shift) & 1;
      const mask = (view.getUint8(maskRows + source * stride + byte) >> shift) & 1;
      if (mask === 1 && colour === 0) continue;
      const at = (row * width + column) * 4;
      pixels.set([...colours[colour], 255], at);
    }
  }
  return { width, height, pixels };
}

/**
 * Reads the cursor groups of the executable.
 * @param {ArrayBuffer} buffer bytes of Pharaoh.exe
 * @returns {Map<number, {hotX: number, hotY: number, width: number, height: number, pixels: Uint8ClampedArray}>}
 *   the first image of each cursor group by group resource id
 */
export function readExeCursors(buffer) {
  const view = new DataView(buffer);
  const header = view.getUint32(DOS_HEADER_PE_POSITION, true);
  const sectionCount = view.getUint16(header + 6, true);
  const optionalSize = view.getUint16(header + 20, true);
  const optional = header + FILE_HEADER_SIZE;
  const resourceAddress = view.getUint32(optional + DATA_DIRECTORY_POSITION + RESOURCE_DIRECTORY_INDEX * DATA_DIRECTORY_SIZE, true);
  const sections = [];
  for (let i = 0; i < sectionCount; i += 1) {
    const at = optional + optionalSize + i * SECTION_HEADER_SIZE;
    sections.push({
      virtualSize: view.getUint32(at + 8, true), address: view.getUint32(at + 12, true),
      rawSize: view.getUint32(at + 16, true), rawPosition: view.getUint32(at + 20, true),
    });
  }
  const filePosition = (address) => {
    const section = sections.find((s) => address >= s.address && address < s.address + Math.max(s.virtualSize, s.rawSize));
    return section ? address - section.address + section.rawPosition : -1;
  };
  const cursors = new Map();
  const base = filePosition(resourceAddress);
  if (!resourceAddress || base < 0) return cursors;
  const images = new Map();
  const groups = new Map();
  for (const type of directoryEntries(view, base, 0)) {
    if (type.id !== RESOURCE_CURSOR && type.id !== RESOURCE_CURSOR_GROUP) continue;
    const into = type.id === RESOURCE_CURSOR ? images : groups;
    for (const name of directoryEntries(view, base, type.target - SUBDIRECTORY_BIT)) {
      into.set(name.id, resourceData(view, base, name.target, filePosition));
    }
  }
  for (const [id, group] of groups) {
    if (view.getUint16(group.position + 4, true) === 0) continue;
    const imageId = view.getUint16(group.position + GROUP_HEADER_SIZE + GROUP_ENTRY_ID_POSITION, true);
    const image = images.get(imageId);
    if (!image) continue;
    cursors.set(id, {
      hotX: view.getUint16(image.position, true),
      hotY: view.getUint16(image.position + 2, true),
      ...decodeBitmap(view, image.position + HOT_SPOT_SIZE),
    });
  }
  return cursors;
}
