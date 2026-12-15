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

function emit(kind, payload) {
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
    restoreAll() {
        Object.keys(savedWrites).forEach(function (name) { restoreCell(name); });
        return true;
    }
};

send({ kind: 'ready', pid: Process.id, architecture: Process.arch,
    modulePath: pharaohModule.path, base: pharaohModule.base.toString() });
