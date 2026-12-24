/**
 * Screen effect of the hailstorm curse over the city view (native game/runtime/GraphicsRefresh.c GraphicsRefreshScreen and
 * game/runtime/FramePixelEffectLive.c FramePixelEffectLive). While the hailstorm countdown runs every drawn frame is
 * darkened and strewn with white specks; at every full flash period the view turns grey and flickers instead.
 * The native effect works on the frame pixels beside the sidebar and below the top menu, which is the map
 * canvas here. It draws from the random generator of the city, as the native does.
 */

/** Ticks of the hailstorm countdown between two lightning flashes (native HailstormRefreshPeriod). */
export const HAIL_FLASH_PERIOD = 136;
/** Frames of one flash: the first fade step and the eight steps after it (native HailstormFadeStepCount). */
export const HAIL_FLASH_FRAMES = 9;
/** Pixels between two specks of a row, as a mask (native 127). */
const SPECK_MASK = 127;
/** Random brightness of a flash step: a value under the mask minus the bias. */
const JITTER_MASK = 15;
const JITTER_BIAS = 8;
/** Highest value of a colour channel of the native 16-bit frame. */
const CHANNEL_MAX = 31;

/**
 * Tells what the hailstorm draws over a frame.
 * @param {number} countdown state.hailstormCountdown
 * @returns {"none" | "flash" | "hail"} the effect of the frame
 */
export function hailEffectOf(countdown) {
  if (!(countdown > 0)) return "none";
  return countdown % HAIL_FLASH_PERIOD === 0 ? "flash" : "hail";
}

/**
 * Halves every pixel and puts white specks on each row at a random phase (the noise mode of the native effect).
 * @param {Uint8ClampedArray} data RGBA pixels, changed in place
 * @param {number} width pixels per row
 * @param {{advance: () => {random1_15Bit: number}}} rng random generator of the city, advanced once per row
 * @returns {void}
 */
export function applyHailNoise(data, width, rng) {
  const height = data.length / 4 / width;
  for (let y = 0, at = 0; y < height; y += 1) {
    const phase = rng.advance().random1_15Bit;
    for (let x = 0; x < width; x += 1, at += 4) {
      const speck = ((x + phase) & SPECK_MASK) === 0;
      for (let channel = at; channel < at + 3; channel += 1) data[channel] = speck ? 255 : data[channel] >> 1;
    }
  }
}

/**
 * One step of the lightning flash (the brightness mode of the native effect): every pixel becomes the grey of its red and
 * blue, with one random brightness for the whole frame. Repeated steps work on the result of the step before.
 * @param {Uint8ClampedArray} data RGBA pixels, changed in place
 * @param {{advance: () => {random1_15Bit: number}}} rng random generator of the city, advanced once
 * @returns {void}
 */
export function applyHailFlash(data, rng) {
  const brightness = (rng.advance().random1_15Bit & JITTER_MASK) - JITTER_BIAS;
  for (let at = 0; at < data.length; at += 4) {
    const level = ((data[at] >> 3) + (data[at + 2] >> 3)) >> 1;
    const grey = Math.min(CHANNEL_MAX, Math.max(0, level + brightness));
    data[at] = data[at + 1] = data[at + 2] = (grey << 3) | (grey >> 2);
  }
}

/**
 * Applies one effect step to a canvas.
 * @param {HTMLCanvasElement} canvas the map canvas
 * @param {"flash" | "hail"} effect the effect of the frame (hailEffectOf)
 * @param {{advance: () => {random1_15Bit: number}}} rng random generator of the city
 * @returns {void}
 */
export function paintHailEffect(canvas, effect, rng) {
  const context = canvas.getContext("2d");
  const image = context.getImageData(0, 0, canvas.width, canvas.height);
  if (effect === "flash") applyHailFlash(image.data, rng);
  else applyHailNoise(image.data, image.width, rng);
  context.putImageData(image, 0, 0);
}
