# LostTomb Web – porting rules

Goal: a playable LostTomb in the browser. It keeps the game logic of the C
reconstruction (`game/`) but does not copy it 1:1 (no memory emulation,
offsets or Win32).

## Principles

- Plain ES modules, no external libraries, no bundler.
- UI = HTML/CSS (`index.html`, `css/`, `js/ui/`); game map = `<canvas>` (`js/render/`).
- The browser reads the original game files from a folder the player picks
  (File System Access API, Chrome/Edge). They never go into git.
- Every function has a short JSDoc comment above it (1–2 sentences on what it does).
- Functions camelCase, classes PascalCase, constants UPPER_SNAKE. No unnamed
  hex numbers: use a named constant or an enum object (`BuildingType.Firehouse`).
- **No native addresses anywhere** – not in code, comments, documentation or
  `porting-map.csv`. Refer to the C function name and file instead.
  Write format data constants in decimal or as a named constant; use hex only
  for bit masks or colours where it makes sense (`UNCOMPRESSED_FLAG`).
- Modern JS: `const`/`let`, classes with `#private` fields, `async`/`await`,
  destructuring, `?.`/`??`, `for…of`, template strings, no `var` and no
  callback pyramids.
- The simulation (`js/sim/`) never touches the DOM or the canvas: it takes
  `state` and returns or changes `state`, so it can be tested in Node (`npm test`).
- No global variables; shared state goes through `context` / `state`.

## Responsive UI (not hitboxes)

- Only the **logic** is taken from the C UI code: which actions a window offers,
  when a button is enabled, which text or value it shows. Pixel coordinates,
  button rectangles, manual hit tests and fixed 640×480/1024×768 layouts are not.
- Controls are semantic HTML (`<button>`, `<input type=range>`, `<select>`,
  `<dialog>`, lists); the browser handles clicks, focus and the keyboard.
- Layout uses CSS grid/flex and sizes use `clamp()`/`rem`; it must work from a
  narrow window to a widescreen monitor (`@media` for narrow screens).
- The map canvas follows the size of its element (`ResizeObserver`) and renders
  sharply at `devicePixelRatio`. Hit testing stays only on the map (tile under the cursor).
- Original graphics (frames, icons) may be used for the look, not for the layout.

## Structure

| Folder | Contents | C source |
|---|---|---|
| `js/core/` | game state, loop, event bus, startup | `game/core`, `game/runtime` |
| `js/platform/` | game folder, saving | `game/platform` |
| `js/assets/` | readers for `.sg3/.555`, `.eng`, `.map`, `.sav`, `.pak`, text files | `game/assets` |
| `js/render/` | map canvas, sprites | `game/rendering` |
| `js/ui/` | HTML screens and panels | `game/ui` |
| `js/sim/` | simulation: campaign, settings, buildings, walkers, economy, … | `game/scenario`, `building`, `walker`, `city`, `commerce`, … |

## Translation workflow (batch)

1. The root agent picks a connected group of C functions (10–30) and a target JS module.
2. The translator (Haiku) gets a brief from the template below and writes JS + a test.
3. `npm test` must pass; the root agent reviews and records rows in
   `porting-map.csv` (C name → JS file/function, status).

## Translator brief template

```
Translate these C functions into the JS module web/js/<path>.js: <names> from <C files>.
Rules: web/PORTING.md. Read only the listed function bodies (rg -n, bounded excerpts).
Keep the logic, not the memory layout: structs -> objects, arrays -> arrays/TypedArray,
globals -> fields on `state`. Every function: 1-2 sentence JSDoc. No external libraries.
UI: port only actions/states, not coordinates and hit tests; layout = HTML + CSS grid/flex.
Add a test in web/tests/<module>.test.js. Run `npm test` in web/.
Return: changed files, function count, test result, open questions (max 10 lines).
```

Status: `porting-map.csv` (`CName,CSource,JsFile,JsName,Status,Note`; Status =
`todo|ported|tested|skipped`).
