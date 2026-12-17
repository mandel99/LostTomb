'use strict';

/* Diagnostic Frida agent for the pinned 32-bit Pharaoh.exe. The controller
 * verifies the on-disk executable hash before it enables these hooks. This
 * agent never patches executable code beyond Frida's transient interceptors.
 * Writable cells are deliberately limited to reversible dialog UI state. */

const pharaohModule = Process.enumerateModules().find(function (candidate) {
    return candidate.name.toLowerCase() === 'pharaoh.exe';
});
if (pharaohModule === undefined) throw new Error('Pharaoh.exe module was not found');

const preferredBase = 0x00400000;
const eventLimit = 12000;
let eventCount = 0;
let droppedEvents = 0;
const savedWrites = Object.create(null);

const cells = {
    currentWindow:       { va: 0x00e38dda, size: 1, writable: false },
    originY:             { va: 0x00e38da4, size: 4, writable: false },
    originX:             { va: 0x00e38da8, size: 4, writable: false },
    year:                { va: 0x0078d7bc, size: 4, writable: false },
    month:               { va: 0x0078d7c0, size: 4, writable: false },
    currentPlayer:       { va: 0x00eaac28, size: 4, writable: false },
    dialogLayoutId:      { va: 0x00d3b124, size: 4, writable: false },
    dialogScrollPosition:{ va: 0x00d3b130, size: 4, writable: true, min: 0, max: 999 },
    dialogLineCount:     { va: 0x00d3b138, size: 4, writable: true, min: 0, max: 999 },
    dialogVisibleLines:  { va: 0x00d3b13c, size: 4, writable: false },
    dialogBodyWidth:     { va: 0x00d3b14c, size: 4, writable: false },
    dialogBodyY:         { va: 0x00d3b150, size: 4, writable: false },
    dialogBodyX:         { va: 0x00d3b154, size: 4, writable: false },
    infoHeightBlocks:    { va: 0x00eadd84, size: 4, writable: false },
    infoWidthBlocks:     { va: 0x00eadd88, size: 4, writable: false },
    infoY:               { va: 0x00eadd8c, size: 4, writable: false },
    infoX:               { va: 0x00eadd90, size: 4, writable: false },
    selectedBuildingId:  { va: 0x00eadd6c, size: 4, writable: false }
};

function address(va) {
    return pharaohModule.base.add(va - preferredBase);
}

const enumWindows = new NativeFunction(
    Module.getGlobalExportByName('EnumWindows'), 'bool', ['pointer', 'pointer']);
const getWindowThreadProcessId = new NativeFunction(
    Module.getGlobalExportByName('GetWindowThreadProcessId'),
    'uint32', ['pointer', 'pointer']);
const isWindowVisible = new NativeFunction(
    Module.getGlobalExportByName('IsWindowVisible'), 'bool', ['pointer']);
const getClientRect = new NativeFunction(
    Module.getGlobalExportByName('GetClientRect'), 'bool', ['pointer', 'pointer']);
const clientToScreen = new NativeFunction(
    Module.getGlobalExportByName('ClientToScreen'), 'bool', ['pointer', 'pointer']);
const getCursorPosExport = Module.getGlobalExportByName('GetCursorPos');
const postMessage = new NativeFunction(
    Module.getGlobalExportByName('PostMessageW'),
    'bool', ['pointer', 'uint', 'pointer', 'pointer']);
/* The game composes every frame in a system-memory RGB565 buffer before it
 * is presented, so a capture copies that buffer rather than the window. */
const framePixels = address(0x00e92e18);   /* uint16_t * */
const framePitchBytes = address(0x00e38d94);
const renderWidth = address(0x00e38db0);
const renderHeight = address(0x00e38dac);

function frameGeometry() {
    const pixels = framePixels.readPointer();
    const pitch = framePitchBytes.readS32();
    const width = renderWidth.readS32();
    const height = renderHeight.readS32();
    if (pixels.isNull() || width <= 0 || height <= 0 || pitch < width * 2)
        throw new Error('The frame buffer is not ready');
    return { pixels: pixels, pitch: pitch, width: width, height: height };
}

/* Write a copied frame as a 16-bit BI_BITFIELDS (5-6-5) top-down BMP. */
function writeFrameBitmap(path, capture) {
    const rowBytes = capture.width * 2;
    const header = Memory.alloc(66);
    header.writeU16(0x4d42);
    header.add(2).writeU32(66 + rowBytes * capture.height);
    header.add(6).writeU32(0);
    header.add(10).writeU32(66);
    header.add(14).writeU32(40);
    header.add(18).writeS32(capture.width);
    header.add(22).writeS32(-capture.height);
    header.add(26).writeU16(1);
    header.add(28).writeU16(16);
    header.add(30).writeU32(3);
    header.add(34).writeU32(rowBytes * capture.height);
    for (let offset = 38; offset < 54; offset += 4) header.add(offset).writeU32(0);
    header.add(54).writeU32(0xf800);
    header.add(58).writeU32(0x07e0);
    header.add(62).writeU32(0x001f);
    const file = new File(path, 'wb');
    file.write(header.readByteArray(66));
    file.write(capture.pixels.readByteArray(rowBytes * capture.height));
    file.close();
}

/* Run one frame on the window thread, copy it, then store it as a BMP. */
function captureWindow(path) {
    if (typeof path !== 'string' || !/\.bmp$/i.test(path))
        throw new Error('Capture path must end in .bmp');
    if (pendingInput !== null) throw new Error('Another input action is active');
    const frame = frameGeometry();
    const capture = { width: frame.width, height: frame.height, copied: false,
        pixels: Memory.alloc(frame.width * 2 * frame.height) };
    const action = { kind: 'shot', window: findGameWindow(), error: null };
    const capturedBefore = inputCounter('captured');
    pendingInput = action;
    inputState.add(inputStateOffsets.capture).writePointer(capture.pixels);
    return new Promise(function (resolve, reject) {
        postFrames(action, 1, function () {
            pendingInput = null;
            capture.copied = inputCounter('captured') > capturedBefore;
            inputState.add(inputStateOffsets.capture).writePointer(ptr(0));
            if (action.error === null && !capture.copied)
                action.error = 'The window thread did not run the capture frame';
            if (action.error !== null) {
                reject(new Error(action.error));
                return;
            }
            writeFrameBitmap(path, capture);
            resolve({ path: path, width: capture.width, height: capture.height,
                currentWindow: readCell('currentWindow') });
        });
    });
}


const diagnosticMessageDown = 0x83a0;
const diagnosticMessageUp = 0x83a1;
const diagnosticMessageFrame = 0x83a2;
const rawButtonBits = address(0x00e38e07);
let pendingInput = null;
/* Virtual cursor. `virtualCursor` is in screen coordinates for GetCursorPos
 * (used when cursorSampleEnabled is set); `virtualClient` is written to the
 * cursor sample cells, which otherwise come from WM_MOUSEMOVE. The real
 * pointer never moves, and real mouse moves are rewritten while it is set. */
let virtualCursor = null;
let virtualClient = null;
const cursorSampleX = address(0x00e38e0a);   /* int16_t */
const cursorSampleY = address(0x00e38e08);   /* int16_t */

function applyVirtualSample() {
    if (virtualClient === null) {
        setInputCell('virt', 0);
        return;
    }
    setInputCell('vx', virtualClient.x);
    setInputCell('vy', virtualClient.y);
    setInputCell('virt', 1);
    cursorSampleX.writeS16(virtualClient.x);
    cursorSampleY.writeS16(virtualClient.y);
}
const mouseButtonMasks = { left: 1, right: 2 };

Interceptor.attach(getCursorPosExport, {
    onEnter(args) { this.point = args[0]; },
    onLeave(result) {
        if (virtualCursor === null || this.point.isNull()) return;
        this.point.writeS32(virtualCursor.x);
        this.point.add(4).writeS32(virtualCursor.y);
        result.replace(ptr(1));
    }
});

function clientPoint(window, x, y) {
    const rectangle = Memory.alloc(16);
    if (!getClientRect(window, rectangle))
        throw new Error('GetClientRect failed');
    const width = rectangle.add(8).readS32();
    const height = rectangle.add(12).readS32();
    if (!Number.isInteger(x) || !Number.isInteger(y))
        throw new Error('Cursor coordinates must be integers');
    if (x < 0 || y < 0 || x >= width || y >= height)
        throw new Error('Point is outside the Pharaoh client rectangle');
    const target = Memory.alloc(8);
    target.writeS32(x);
    target.add(4).writeS32(y);
    if (!clientToScreen(window, target)) throw new Error('ClientToScreen failed');
    return { x: target.readS32(), y: target.add(4).readS32() };
}

function findGameWindow() {
    const processId = Memory.alloc(4);
    let found = null;
    const callback = new NativeCallback(function (window) {
        getWindowThreadProcessId(window, processId);
        if (processId.readU32() === Process.id && isWindowVisible(window)) {
            found = window;
            return 0;
        }
        return 1;
    }, 'bool', ['pointer', 'pointer']);
    enumWindows(callback, ptr(0));
    if (found === null) throw new Error('Visible Pharaoh window was not found');
    return found;
}

function checkedFrameCount(value) {
    value = value === undefined ? 1 : Number(value);
    if (!Number.isInteger(value) || value < 0 || value > 120)
        throw new Error('Frame count must be an integer from 0 through 120');
    return value;
}

function postFrames(action, count, done) {
    if (count === 0) {
        done();
        return;
    }
    let sent = 0;
    action.frameTarget = inputCounter('frames') + count;
    const timer = setInterval(function () {
        if (!postMessage(action.window, diagnosticMessageFrame, ptr(0), ptr(0))) {
            clearInterval(timer);
            action.error = 'PostMessageW failed while requesting a frame';
            done();
            return;
        }
        ++sent;
        if (sent === count) {
            clearInterval(timer);
            waitForCounter('frames', action.frameTarget, 5000, function (reached) {
                if (!reached && action.error === null)
                    action.error = 'The window thread did not run every requested frame';
                done();
            });
        }
    }, 20);
}

function virtualKey(name) {
    const keys = {
        backspace: 0x08, tab: 0x09, enter: 0x0d, shift: 0x10,
        control: 0x11, alt: 0x12, escape: 0x1b, space: 0x20,
        pageup: 0x21, pagedown: 0x22, end: 0x23, home: 0x24,
        left: 0x25, up: 0x26, right: 0x27, down: 0x28,
        insert: 0x2d, delete: 0x2e,
        f1: 0x70, f2: 0x71, f3: 0x72, f4: 0x73,
        f5: 0x74, f6: 0x75, f7: 0x76, f8: 0x77,
        f9: 0x78, f10: 0x79, f11: 0x7a, f12: 0x7b
    };
    name = String(name).toLowerCase();
    if (keys[name] !== undefined) return keys[name];
    if (/^[a-z0-9]$/.test(name)) return name.toUpperCase().charCodeAt(0);
    throw new Error('Unsupported key name: ' + name);
}

/* Diagnostic messages are handled natively: dispatching a frame inside a
 * JavaScript callback would hold the script lock, and a frame that enters a
 * nested message loop (a modal popup) would then deadlock the agent. */
const inputStateOffsets = { mask: 0, down: 4, up: 8, frames: 12, vx: 16, vy: 20,
    virt: 24, capture: 28, captured: 32, depth: 36, nested: 40, callFunction: 44,
    callArg0: 48, callArg1: 52, callArg2: 56, callArg3: 60, callArg4: 64, calls: 68,
    callResult: 72 };
const inputState = Memory.alloc(128);
for (let offset = 0; offset < 128; offset += 4) inputState.add(offset).writeU32(0);
function inputCounter(name) { return inputState.add(inputStateOffsets[name]).readS32(); }
function setInputCell(name, value) { inputState.add(inputStateOffsets[name]).writeS32(value); }
/* Lockstep words: armed, seed, end_seed, srand_len, srand_pos, srand_count,
 * then the srand queue. */
const lockstepState = Memory.alloc(4 * 40);
for (let offset = 0; offset < 160; offset += 4) lockstepState.add(offset).writeU32(0);
let srandPatched = false;
const inputModule = new CModule(`
#include <gum/guminterceptor.h>
/* Lockstep ticks: the CRT rand() seed 0x00604950 at the tick start and the
   values the tick's srand 0x0056233E calls take (the restored game's frame
   times). Listener threads ignore nested hooks, so this is plain C. */
typedef struct { unsigned armed, seed, end_seed, srand_len, srand_pos, srand_count,
    srand_queue[32], unused; } Lockstep;
extern Lockstep lockstep;
extern unsigned crt_seed;
/* FNV-1a over a native range, as LostTomb's cellhash command. */
unsigned fnv_range (const unsigned char *data, unsigned bytes)
{
  unsigned hash = 2166136261u, i;
  for (i = 0; i < bytes; i++) hash = (hash ^ data[i]) * 16777619u;
  return hash;
}
void lockstep_srand (unsigned seed)
{
  if (lockstep.srand_pos < lockstep.srand_len)
    seed = lockstep.srand_queue[lockstep.srand_pos++];
  lockstep.srand_count++;
  crt_seed = seed;
}
typedef struct { int mask, down, up, frames, vx, vy, virt; unsigned char *capture;
    int captured, depth, nested;
    int (*call_function) (int, int, int, int, int);
    int call_args[5], calls, call_result; } InputState;
extern InputState state;
extern void dispatch_frame (void);
extern unsigned char raw_bits;
extern short sample_x;
extern short sample_y;
extern unsigned char *frame_pixels;
extern int frame_pitch;
extern int render_width;
extern int render_height;
extern unsigned char current_window;

/* Video windows play inside their own loop; a forced frame there is unsafe. */
static int video_window (void)
{
  unsigned char w = current_window;
  return w == 0x13 || w == 0x40 || w == 0x41 || w == 0x44 || w == 0x4a;
}

static void copy_frame (void)
{
  int row, column, bytes = render_width * 2;
  unsigned char *target = state.capture;
  for (row = 0; row < render_height; row++)
  {
    unsigned char *source = frame_pixels + row * frame_pitch;
    for (column = 0; column < bytes; column++) target[column] = source[column];
    target += bytes;
  }
  state.capture = 0;
  state.captured++;
}

void on_enter (GumInvocationContext *ic)
{
  unsigned int message = (unsigned int) (gsize) gum_invocation_context_get_nth_argument (ic, 1);
  if (state.virt && message == 0x200)
    gum_invocation_context_replace_nth_argument (ic, 3,
        GSIZE_TO_POINTER (((state.vy & 0xffff) << 16) | (state.vx & 0xffff)));
  if (message == 0x83a3)
  {
    /* A native cdecl call on the window thread (diagnostics). */
    if (state.call_function != 0)
    {
      if (lockstep.armed) { crt_seed = lockstep.seed; lockstep.armed = 0; }
      state.call_result = state.call_function (state.call_args[0], state.call_args[1],
          state.call_args[2], state.call_args[3], state.call_args[4]);
      lockstep.end_seed = crt_seed;
      /* Leftover values must not reach srand calls of later frames. */
      lockstep.unused = lockstep.srand_len - lockstep.srand_pos;
      lockstep.srand_len = lockstep.srand_pos = 0;
    }
    state.calls++;
    return;
  }
  if (message < 0x83a0 || message > 0x83a2) return;
  if (state.virt) { sample_x = (short) state.vx; sample_y = (short) state.vy; }
  if (state.depth != 0)
  {
    /* A nested loop of the running frame delivered this message: it keeps
       running frames itself, so only the input state changes here. */
    state.nested++;
    if (message == 0x83a0) { raw_bits |= state.mask; state.down++; }
    else if (message == 0x83a1) { raw_bits &= ~state.mask; state.up++; }
    else { if (state.capture != 0) copy_frame (); state.frames++; }
    return;
  }
  if (video_window ())
  {
    state.nested++;
    if (message == 0x83a0) state.down++;
    else if (message == 0x83a1) state.up++;
    else state.frames++;
    return;
  }
  state.depth = 1;
  if (message == 0x83a0) { raw_bits |= state.mask; dispatch_frame (); state.down++; }
  else if (message == 0x83a1) { raw_bits &= ~state.mask; dispatch_frame (); state.up++; }
  else { dispatch_frame (); if (state.capture != 0) copy_frame (); state.frames++; }
  state.depth = 0;
}
`, {
    state: inputState,
    dispatch_frame: address(0x004d6b60),
    raw_bits: rawButtonBits,
    sample_x: cursorSampleX,
    sample_y: cursorSampleY,
    frame_pixels: framePixels,
    frame_pitch: framePitchBytes,
    render_width: renderWidth,
    render_height: renderHeight,
    current_window: address(0x00e38dda),
    lockstep: lockstepState,
    crt_seed: address(0x00604950)
});
Interceptor.attach(address(0x00414cd0), { onEnter: inputModule.on_enter });

/* Poll a native counter until it reaches a target or the time runs out. */
function waitForCounter(name, target, milliseconds, done) {
    const deadline = Date.now() + milliseconds;
    (function poll() {
        if (inputCounter(name) >= target) done(true);
        else if (Date.now() >= deadline) done(false);
        else setTimeout(poll, 10);
    })();
}

function bytesHex(bytes) {
    return Array.prototype.map.call(new Uint8Array(bytes), function (value) {
        return value.toString(16).padStart(2, '0');
    }).join('');
}

function readCell(name) {
    const cell = cells[name];
    if (cell === undefined) throw new Error('Unknown cell: ' + name);
    const target = address(cell.va);
    if (cell.size === 1) return target.readU8();
    if (cell.size === 2) return target.readU16();
    return target.readU32();
}

/* Draw tracing (image/richText) floods hosts without RPC; a caller may set
 * `globalThis.pharaohQuiet = true` to keep only state and step messages. */
const quietKinds = globalThis.pharaohQuiet === true ? { image: 1, richText: 1 } : {};

function emit(kind, payload) {
    if (quietKinds[kind] !== undefined) return;
    if (eventCount >= eventLimit) {
        ++droppedEvents;
        return;
    }
    ++eventCount;
    payload.kind = kind;
    payload.sequence = eventCount;
    send(payload);
}

function safeString(value) {
    if (value.isNull()) return null;
    try { return value.readCString(2048); }
    catch (_) { return '<unreadable>'; }
}

function hook(va, callbacks) {
    Interceptor.attach(address(va), callbacks);
}

hook(0x0053e590, {
    onEnter(args) {
        emit('image', {
            image: args[0].toInt32(), x: args[1].toInt32(), y: args[2].toInt32()
        });
    }
});

hook(0x004c8070, {
    onEnter(args) {
        emit('richText', {
            text: safeString(args[0]), x: args[1].toInt32(), y: args[2].toInt32(),
            width: args[3].toInt32(), calculate: args[4].toInt32(),
            flags: args[5].toInt32()
        });
    }
});

hook(0x004c5e60, {
    onEnter() {
        emit('messageDialog', {
            layout: readCell('dialogLayoutId'),
            scroll: readCell('dialogScrollPosition')
        });
    }
});

hook(0x00505560, {
    onEnter(args) {
        emit('templeInfo', {
            god: args[0].toInt32(), building: readCell('selectedBuildingId')
        });
    }
});

function restoreCell(name) {
    if (savedWrites[name] === undefined) return false;
    address(cells[name].va).writeByteArray(savedWrites[name].match(/../g).map(function (value) {
        return parseInt(value, 16);
    }));
    delete savedWrites[name];
    return true;
}


rpc.exports = {
    info() {
        return {
            pid: Process.id, architecture: Process.arch, moduleName: pharaohModule.name,
            modulePath: pharaohModule.path, base: pharaohModule.base.toString(), size: pharaohModule.size
        };
    },
    snapshot() {
        const values = {};
        Object.keys(cells).forEach(function (name) { values[name] = readCell(name); });
        return { values: values, events: eventCount, droppedEvents: droppedEvents };
    },
    window() {
        const window = findGameWindow();
        const rectangle = Memory.alloc(16);
        if (!getClientRect(window, rectangle))
            throw new Error('GetClientRect failed');
        return {
            handle: window.toString(),
            width: rectangle.add(8).readS32(),
            height: rectangle.add(12).readS32(),
            currentWindow: readCell('currentWindow')
        };
    },
    move(x, y) {
        const window = findGameWindow();
        virtualCursor = clientPoint(window, Number(x), Number(y));
        virtualClient = { x: Number(x), y: Number(y) };
        applyVirtualSample();
        return { x: Number(x), y: Number(y), screen: virtualCursor };
    },
    shot(path) {
        return captureWindow(path);
    },
    skip() {
        /* An ordinary posted click, handled by the game's own loop (videos,
         * logo screens); no frame is forced. */
        const window = findGameWindow();
        const before = readCell('currentWindow');
        const point = ptr(((384 << 16) | 512) >>> 0);
        postMessage(window, 0x0201, ptr(1), point);
        postMessage(window, 0x0202, ptr(0), point);
        return new Promise(function (resolve) {
            setTimeout(function () {
                resolve({ before: before, after: readCell('currentWindow') });
            }, 500);
        });
    },
    call(target, args) {
        /* cdecl native call on the window thread; up to five int arguments. */
        args = args || [];
        const window = findGameWindow();
        inputState.add(inputStateOffsets.callFunction).writePointer(address(Number(target)));
        for (let i = 0; i < 5; i++)
            setInputCell('callArg' + i, i < args.length ? Number(args[i]) | 0 : 0);
        const start = inputCounter('calls');
        const before = readCell('currentWindow');
        if (!postMessage(window, 0x83a3, ptr(0), ptr(0))) throw new Error('Could not post the call');
        return new Promise(function (resolve, reject) {
            waitForCounter('calls', start + 1, 5000, function (reached) {
                if (!reached) reject(new Error('The window thread did not run the call'));
                else resolve({ result: inputCounter('callResult'), before: before,
                    after: readCell('currentWindow') });
            });
        });
    },
    thiscall(target, self) {
        /* A read-only native thiscall without stack arguments, run on the
         * agent thread; the paused, inactive game runs no frames meanwhile. */
        const fn = new NativeFunction(address(Number(target)), 'int', ['pointer'], 'thiscall');
        return fn(ptr(Number(self)));
    },
    releaseCursor() {
        virtualCursor = null;
        virtualClient = null;
        applyVirtualSample();
        return true;
    },
    drag(x0, y0, x1, y1, steps) {
        /* A left-button drag: press at (x0,y0), `steps` cursor moves with one
         * frame each, release at (x1,y1) (construction areas, roads). */
        if (pendingInput !== null) throw new Error('Another input action is active');
        x0 = Number(x0); y0 = Number(y0); x1 = Number(x1); y1 = Number(y1);
        steps = Math.max(1, Number(steps));
        const window = findGameWindow();
        const mask = mouseButtonMasks.left;
        function place(x, y) {
            virtualCursor = clientPoint(window, x, y);
            virtualClient = { x: x, y: y };
            applyVirtualSample();
        }
        place(x0, y0);
        setInputCell('mask', mask);
        const start = { up: inputCounter('up') };
        const action = { kind: 'drag', window: window, error: null };
        pendingInput = action;
        return new Promise(function (resolve, reject) {
            function finish() {
                rawButtonBits.writeU8(rawButtonBits.readU8() & ~mask & 0xff);
                pendingInput = null;
                if (action.error !== null) reject(new Error(action.error));
                else resolve({ x0: x0, y0: y0, x1: x1, y1: y1, steps: steps,
                    after: readCell('currentWindow') });
            }
            postMessage(window, diagnosticMessageFrame, ptr(0), ptr(0));
            setTimeout(function () {
                if (!postMessage(window, diagnosticMessageDown, ptr(0), ptr(0))) {
                    action.error = 'Could not post the press';
                    finish();
                    return;
                }
                let i = 0;
                const timer = setInterval(function () {
                    ++i;
                    place(Math.round(x0 + (x1 - x0) * i / steps),
                        Math.round(y0 + (y1 - y0) * i / steps));
                    postMessage(window, diagnosticMessageFrame, ptr(0), ptr(0));
                    if (i < steps) return;
                    clearInterval(timer);
                    setTimeout(function () {
                        if (!postMessage(window, diagnosticMessageUp, ptr(0), ptr(0)))
                            action.error = 'Could not post the release';
                        waitForCounter('up', start.up + 1, 5000, function () {
                            postFrames(action, 3, finish);
                        });
                    }, 80);
                }, 80);
            }, 40);
        });
    },
    click(x, y, frames, button) {
        if (pendingInput !== null) throw new Error('Another input action is active');
        x = Number(x);
        y = Number(y);
        frames = checkedFrameCount(frames);
        button = button === undefined ? 'left' : String(button);
        const mask = mouseButtonMasks[button];
        if (mask === undefined) throw new Error('Unsupported mouse button: ' + button);

        const window = findGameWindow();
        virtualCursor = clientPoint(window, x, y);
        virtualClient = { x: x, y: y };
        applyVirtualSample();
        setInputCell('mask', mask);
        const start = { down: inputCounter('down'), up: inputCounter('up'),
            frames: inputCounter('frames') };
        const action = {
            kind: 'click', window: window, x: x, y: y, mask: mask,
            before: readCell('currentWindow'),
            downFrames: 0, upFrames: 0, extraFrames: 0, error: null
        };
        pendingInput = action;
        return new Promise(function (resolve, reject) {
            function finish() {
                rawButtonBits.writeU8(rawButtonBits.readU8() & ~mask & 0xff);
                action.downFrames = inputCounter('down') - start.down;
                action.upFrames = inputCounter('up') - start.up;
                action.extraFrames = Math.max(0, inputCounter('frames') - start.frames - 1);
                if (action.downFrames !== 1 || action.upFrames !== 1)
                    action.error = action.error || 'The window thread did not execute both click phases';
                const result = {
                    x: action.x, y: action.y, button: button, before: action.before,
                    after: readCell('currentWindow'),
                    downFrames: action.downFrames, upFrames: action.upFrames,
                    extraFrames: action.extraFrames
                };
                const error = action.error;
                pendingInput = null;
                if (error !== null) reject(new Error(error));
                else resolve(result);
            }

            /* One frame first so the game samples the virtual cursor before
             * the press, as a real pointer would have moved there earlier. */
            if (!postMessage(window, diagnosticMessageFrame, ptr(0), ptr(0))) {
                action.error = 'Could not post the cursor frame';
                finish();
                return;
            }
            setTimeout(function () {
                if (!postMessage(window, diagnosticMessageDown, ptr(0), ptr(0))) {
                    action.error = 'Could not post the click';
                    finish();
                    return;
                }
                setTimeout(function () {
                    if (!postMessage(window, diagnosticMessageUp, ptr(0), ptr(0)))
                        action.error = 'Could not post the click release';
                }, 80);
                setTimeout(function () {
                    waitForCounter('up', start.up + 1, 5000, function () {
                        postFrames(action, frames, finish);
                    });
                }, 160);
            }, 40);
        });
    },
    key(name) {
        if (pendingInput !== null) throw new Error('Another input action is active');
        const key = virtualKey(name);
        const window = findGameWindow();
        const before = readCell('currentWindow');
        const action = { kind: 'key', window: window, extraFrames: 0 };
        pendingInput = action;
        return new Promise(function (resolve, reject) {
            if (!postMessage(window, 0x0100, ptr(key), ptr(1))) {
                pendingInput = null;
                reject(new Error('Could not post key down'));
                return;
            }
            setTimeout(function () {
                const posted = postMessage(window, 0x0101, ptr(key), ptr('0xc0000001'));
                setTimeout(function () {
                    const result = {
                        key: String(name).toLowerCase(), virtualKey: key,
                        before: before, after: readCell('currentWindow')
                    };
                    pendingInput = null;
                    if (!posted) reject(new Error('Could not post key up'));
                    else resolve(result);
                }, 80);
            }, 50);
        });
    },
    frames(count) {
        if (pendingInput !== null) throw new Error('Another input action is active');
        count = checkedFrameCount(count);
        const action = {
            kind: 'frames', window: findGameWindow(),
            before: readCell('currentWindow'), extraFrames: 0, error: null
        };
        pendingInput = action;
        const start = inputCounter('frames');
        return new Promise(function (resolve, reject) {
            postFrames(action, count, function () {
                action.extraFrames = inputCounter('frames') - start;
                const result = {
                    requested: count, executed: action.extraFrames,
                    before: action.before, after: readCell('currentWindow')
                };
                const error = action.error;
                pendingInput = null;
                if (error !== null || action.extraFrames < count)
                    reject(new Error(error || 'Not every requested frame executed'));
                else resolve(result);
            });
        });
    },
    apply(name, value) {
        const cell = cells[name];
        if (cell === undefined || !cell.writable)
            throw new Error('Cell is not on the writable allowlist: ' + name);
        value = Number(value);
        if (!Number.isInteger(value) || value < cell.min || value > cell.max)
            throw new Error('Value outside the allowed range for ' + name);
        const target = address(cell.va);
        if (savedWrites[name] === undefined)
            savedWrites[name] = bytesHex(target.readByteArray(cell.size));
        if (cell.size === 1) target.writeU8(value);
        else if (cell.size === 2) target.writeU16(value);
        else target.writeU32(value >>> 0);
        return { name: name, value: readCell(name), saved: savedWrites[name] };
    },
    restore(name) {
        return restoreCell(name);
    },
    peek(va, size) {
        /* Signed little-endian value of 1, 2 or 4 bytes at a native address. */
        const cell = address(Number(va));
        size = Number(size);
        return size === 1 ? cell.readS8() : size === 2 ? cell.readS16() : cell.readS32();
    },
    peekbytes(va, size) {
        /* Diagnostics: `size` raw bytes at a native address, or null. */
        try { return address(Number(va)).readByteArray(Number(size)); }
        catch (e) { return null; }
    },
    tickseed(seed, srands) {
        /* Diagnostics: the next native call (SimulationTickRun 0x004D7090)
         * starts with this CRT rand() seed 0x00604950, and its srand calls
         * take `srands` in order (empty: their own arguments). */
        if (!srandPatched) {
            /* srand 0x0056233E is 9 bytes before its ret; a jmp to the
             * queue version behaves as the original with an empty queue. */
            Memory.patchCode(address(0x0056233E), 5, function (code) {
                const writer = new X86Writer(code, { pc: address(0x0056233E) });
                writer.putJmpAddress(inputModule.lockstep_srand);
                writer.flush();
            });
            srandPatched = true;
        }
        const values = (srands || []).slice(0, 32);
        lockstepState.add(12).writeU32(values.length);
        lockstepState.add(16).writeU32(0);
        lockstepState.add(20).writeU32(0);
        values.forEach(function (v, i) { lockstepState.add(24 + 4 * i).writeU32(Number(v) >>> 0); });
        lockstepState.add(4).writeU32(Number(seed) >>> 0);
        lockstepState.writeU32(1);
        return true;
    },
    hashranges(ranges) {
        /* Diagnostics: FNV-1a of each [address, bytes] range. */
        const fnv = new NativeFunction(inputModule.fnv_range, 'uint', ['pointer', 'uint']);
        return ranges.map(function (r) { return fnv(address(Number(r[0])), Number(r[1])); });
    },
    tickinfo() {
        /* The CRT seed after the last native call and its srand count. */
        return { seed: lockstepState.add(8).readU32(), callers: [],
                 srands: lockstepState.add(20).readU32(),
                 unusedSrands: lockstepState.add(152).readU32() };
    },
    pokebytes(va, hex) {
        /* Diagnostics: write raw bytes (hex text) at a native address. */
        const bytes = [];
        for (let i = 0; i < hex.length; i += 2) bytes.push(parseInt(hex.substr(i, 2), 16));
        address(Number(va)).writeByteArray(bytes);
        return bytes.length;
    },
    poke(va, value) {
        /* Diagnostics: write one native DWORD; returns the previous value. */
        const cell = address(Number(va));
        const previous = cell.readS32();
        cell.writeS32(Number(value) | 0);
        return previous;
    },
    read(name) {
        return readCell(name);
    },
    async run(steps) {
        const results = [];
        for (const step of steps) {
            const kind = step[0];
            let result;
            if (kind === 'click') result = await rpc.exports.click(step[1], step[2], step[3], 'left');
            else if (kind === 'rclick') result = await rpc.exports.click(step[1], step[2], step[3], 'right');
            else if (kind === 'move') result = rpc.exports.move(step[1], step[2]);
            else if (kind === 'key') result = await rpc.exports.key(step[1]);
            else if (kind === 'frames') result = await rpc.exports.frames(step[1]);
            else if (kind === 'call') result = await rpc.exports.call(step[1], step.slice(2));
            else if (kind === 'set') result = rpc.exports.apply(step[1], step[2]);
            else if (kind === 'wait') {
                const ms = Number(step[1]);
                if (!(ms >= 0 && ms <= 30000)) throw new Error('wait must be 0..30000 ms');
                await new Promise(function (resolve) { setTimeout(resolve, ms); });
                result = { ms: ms };
            } else if (kind === 'snapshot') result = rpc.exports.snapshot();
            else if (kind === 'shot') result = await captureWindow(step[1]);
            else throw new Error('Unsupported step: ' + kind);
            results.push({ step: step, result: result });
            send({ kind: 'step', step: step, result: result,
                currentWindow: readCell('currentWindow') });
        }
        return results;
    },
    restoreAll() {
        Object.keys(savedWrites).forEach(function (name) { restoreCell(name); });
        return true;
    }
};

send({ kind: 'ready', pid: Process.id, architecture: Process.arch,
    modulePath: pharaohModule.path, base: pharaohModule.base.toString() });

/* For hosts without RPC access (the REA Frida backend), a caller may prepend
 * `globalThis.pharaohSteps = [...]` and the agent runs them once on load. */
if (Array.isArray(globalThis.pharaohSteps)) {
    rpc.exports.run(globalThis.pharaohSteps).finally(function () {
        rpc.exports.restoreAll();
    }).then(function (results) {
        send({ kind: 'stepsDone', count: results.length,
            snapshot: rpc.exports.snapshot() });
    }, function (error) {
        send({ kind: 'stepsFailed', error: String(error),
            currentWindow: readCell('currentWindow') });
    });
}
