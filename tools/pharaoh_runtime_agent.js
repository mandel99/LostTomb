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

/* Runs on the window thread right after a complete frame. */
function copyFrame(target) {
    const frame = frameGeometry();
    const rowBytes = frame.width * 2;
    if (frame.width !== target.width || frame.height !== target.height)
        throw new Error('The frame size changed during capture');
    if (frame.pitch === rowBytes)
        Memory.copy(target.pixels, frame.pixels, rowBytes * frame.height);
    else for (let row = 0; row < frame.height; ++row)
        Memory.copy(target.pixels.add(row * rowBytes), frame.pixels.add(row * frame.pitch), rowBytes);
    target.copied = true;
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
    const action = { kind: 'shot', window: findGameWindow(), capture: capture,
        extraFrames: 0, error: null };
    pendingInput = action;
    return new Promise(function (resolve, reject) {
        postFrames(action, 1, function () {
            pendingInput = null;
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

const dispatchInput = new NativeFunction(address(0x004d8310), 'void', []);
const dispatchFrame = new NativeFunction(address(0x004d6b60), 'void', []);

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
    if (virtualClient === null) return;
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
            setTimeout(done, 40);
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

hook(0x00414cd0, {
    onEnter(args) {
        const message = args[1].toUInt32();
        if (virtualClient !== null && message === 0x0200)
            args[3] = ptr(((virtualClient.y & 0xffff) << 16 | (virtualClient.x & 0xffff)) >>> 0);
        if (pendingInput === null) return;
        applyVirtualSample();
        const mask = pendingInput.mask || 0;
        try {
            if (message === diagnosticMessageDown && pendingInput.kind === 'click') {
                rawButtonBits.writeU8(rawButtonBits.readU8() | mask);
                dispatchFrame();
                ++pendingInput.downFrames;
            } else if (message === diagnosticMessageUp && pendingInput.kind === 'click') {
                rawButtonBits.writeU8(rawButtonBits.readU8() & ~mask & 0xff);
                dispatchFrame();
                ++pendingInput.upFrames;
            } else if (message === diagnosticMessageFrame) {
                dispatchFrame();
                ++pendingInput.extraFrames;
                if (pendingInput.capture !== undefined) copyFrame(pendingInput.capture);
            }
        } catch (error) {
            rawButtonBits.writeU8(rawButtonBits.readU8() & ~mask & 0xff);
            pendingInput.error = String(error);
        }
    }
});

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
    releaseCursor() {
        virtualCursor = null;
        virtualClient = null;
        return true;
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
        const action = {
            kind: 'click', window: window, x: x, y: y, mask: mask,
            before: readCell('currentWindow'),
            downFrames: 0, upFrames: 0, extraFrames: 0, error: null
        };
        pendingInput = action;
        return new Promise(function (resolve, reject) {
            function finish() {
                rawButtonBits.writeU8(rawButtonBits.readU8() & ~mask & 0xff);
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
                    action.extraFrames = Math.max(0, action.extraFrames - 1);
                    postFrames(action, frames, finish);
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
        return new Promise(function (resolve, reject) {
            postFrames(action, count, function () {
                const result = {
                    requested: count, executed: action.extraFrames,
                    before: action.before, after: readCell('currentWindow')
                };
                const error = action.error;
                pendingInput = null;
                if (error !== null || action.extraFrames !== count)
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
