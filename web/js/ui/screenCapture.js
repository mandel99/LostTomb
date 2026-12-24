/**
 * Screenshots of the city window (Alt+1 and Alt+2): the whole screen as the 16-bit bitmap file that the original writes,
 * offered as a download with the original's file name.
 *
 * Original owner: WindowsStartupHostCaptureFrame in game/platform/WindowsStartupHost.c, which copies the back buffer. The page
 * has no back buffer, so the picture is composed again from the page at one pixel per game pixel.
 */

/** File names of the two keys. */
export const SCREENSHOT_FILES = Object.freeze({ Digit1: "shot1.bmp", Digit2: "shot2.bmp" });

/** Layout of the file: file header, picture header and the three colour masks. */
const FILE_HEADER_BYTES = 14;
const PICTURE_HEADER_BYTES = 40;
const MASK_BYTES = 12;
const FILE_TYPE = 19778;
const COMPRESSION_BITFIELDS = 3;
const BITS_PER_PIXEL = 16;
/** Colour masks of the RGB565 screen: red, green and blue. */
const MASKS = Object.freeze([63488, 2016, 31]);

/**
 * Writes a picture as the bitmap file of the original: RGB565 with colour masks, the bottom row first and rows padded to
 * four bytes.
 * @param {number} width picture width
 * @param {number} height picture height
 * @param {ArrayLike<number>} rgba pixels, four bytes each, the top row first
 * @returns {Uint8Array} the file
 */
export function encodeScreenshot(width, height, rgba) {
  const pixelsAt = FILE_HEADER_BYTES + PICTURE_HEADER_BYTES + MASK_BYTES;
  const rowBytes = (width * 2 + 3) & ~3;
  const file = new Uint8Array(pixelsAt + rowBytes * height);
  const view = new DataView(file.buffer);
  view.setUint16(0, FILE_TYPE, true);
  view.setUint32(2, file.length, true);
  view.setUint32(10, pixelsAt, true);
  view.setUint32(14, PICTURE_HEADER_BYTES, true);
  view.setInt32(18, width, true);
  view.setInt32(22, height, true);
  view.setUint16(26, 1, true);
  view.setUint16(28, BITS_PER_PIXEL, true);
  view.setUint32(30, COMPRESSION_BITFIELDS, true);
  view.setUint32(34, rowBytes * height, true);
  MASKS.forEach((mask, index) => view.setUint32(54 + index * 4, mask, true));
  for (let y = 0; y < height; y += 1) {
    const row = pixelsAt + (height - 1 - y) * rowBytes;
    for (let x = 0; x < width; x += 1) {
      const at = (y * width + x) * 4;
      view.setUint16(row + x * 2, ((rgba[at] >> 3) << 11) | ((rgba[at + 1] >> 2) << 5) | (rgba[at + 2] >> 3), true);
    }
  }
  return file;
}

/**
 * Reads a picture address as a data address, which a picture inside a picture needs.
 * @param {string} url address of the picture
 * @returns {Promise<string>} the data address, or the empty string when it cannot be read
 */
async function dataUrl(url) {
  try {
    const blob = await (await fetch(url)).blob();
    return await new Promise((resolve, reject) => {
      const reader = new FileReader();
      reader.onload = () => resolve(reader.result);
      reader.onerror = () => reject(reader.error);
      reader.readAsDataURL(blob);
    });
  } catch {
    return "";
  }
}

/** Picture addresses made by the page, and those of picture files in the style rules. */
const PAGE_PICTURES = /blob:[^"')\s&]+/g;
const STYLE_PICTURES = /blob:[^"')\s&]+|url\(\s*["']?(?!data:|blob:|#)([^"')]+)["']?\s*\)/g;

/**
 * Puts the data addresses of all pictures into a text of markup or styles.
 * @param {string} text markup or styles
 * @param {RegExp} pattern PAGE_PICTURES for markup, STYLE_PICTURES for styles
 * @param {string} base address that relative picture addresses start from
 * @returns {Promise<string>} the text without outside pictures
 */
async function inlinePictures(text, pattern, base) {
  const found = new Map();
  for (const match of text.matchAll(pattern)) found.set(match[0], match[1] ? new URL(match[1], base).href : match[0]);
  const replaced = new Map(await Promise.all([...found].map(async ([source, url]) => [source, await dataUrl(url)])));
  return text.replace(pattern, (source, relative) => (typeof relative === "string" ? `url("${replaced.get(source)}")` : replaced.get(source) ?? ""));
}

/**
 * Composes the page at one pixel per game pixel.
 * @param {number} scale CSS pixels of one game pixel of the city
 * @returns {Promise<ImageData>} the picture
 */
async function composePage(scale) {
  const width = Math.round(innerWidth / scale);
  const height = Math.round(innerHeight / scale);
  const page = document.body.cloneNode(true);
  const sources = document.body.querySelectorAll("canvas");
  // A copied canvas is empty: its picture takes its place, with the attributes that the styles look for.
  [...page.querySelectorAll("canvas")].forEach((copy, index) => {
    const image = document.createElement("img");
    for (const { name, value } of copy.attributes) if (name !== "width" && name !== "height") image.setAttribute(name, value);
    image.setAttribute("src", sources[index].toDataURL());
    copy.replaceWith(image);
  });
  for (const node of page.querySelectorAll("script, dialog, .screen[hidden]")) node.remove();
  const styles = [...document.styleSheets].map((sheet) => [...sheet.cssRules].map((rule) => rule.cssText).join("\n")).join("\n");
  const root = document.documentElement;
  const holder = document.createElement("div");
  holder.setAttribute("class", `${root.className} ${document.body.className}`);
  holder.setAttribute("style", `${root.getAttribute("style") ?? ""};position:relative;overflow:hidden;width:${width}px;height:${height}px;`
    + "--city-px:1;--over-city-px:1;--device-px:1px");
  holder.append(...page.childNodes);
  const css = await inlinePictures(styles.replaceAll(":root", ".capture-root"), STYLE_PICTURES, document.baseURI);
  holder.classList.add("capture-root");
  const style = document.createElement("style");
  // The rules of the page element and the body belong to the holder here.
  style.textContent = css.replace(/(^|[\s,}])(html|body)(?=[\s,{:.])/g, "$1.capture-root");
  const markup = await inlinePictures(new XMLSerializer().serializeToString(holder), PAGE_PICTURES, document.baseURI);
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${width}" height="${height}"><foreignObject width="100%" height="100%">`
    + `<div xmlns="http://www.w3.org/1999/xhtml">${new XMLSerializer().serializeToString(style)}${markup}</div></foreignObject></svg>`;
  const picture = new Image();
  picture.src = `data:image/svg+xml;charset=utf-8,${encodeURIComponent(svg)}`;
  await picture.decode();
  const canvas = new OffscreenCanvas(width, height);
  const graphics = canvas.getContext("2d");
  graphics.fillStyle = "black";
  graphics.fillRect(0, 0, width, height);
  graphics.drawImage(picture, 0, 0);
  return graphics.getImageData(0, 0, width, height);
}

/**
 * Takes a screenshot and offers it as a download.
 * @param {string} name file name
 * @param {number} scale CSS pixels of one game pixel of the city
 * @returns {Promise<void>} resolves when the download was offered
 */
export async function takeScreenshot(name, scale) {
  const { width, height, data } = await composePage(scale);
  const url = URL.createObjectURL(new Blob([encodeScreenshot(width, height, data)], { type: "image/bmp" }));
  const link = document.createElement("a");
  link.href = url;
  link.download = name;
  link.click();
  setTimeout(() => URL.revokeObjectURL(url), 60000);
}
