// Run with Node 24 and zigbee-herdsman-converters installed at the repo root.
import {test} from 'node:test';
import assert from 'node:assert/strict';
import {setImmediate as flush} from 'node:timers/promises';
import {prepareDefinition, setLogger} from 'zigbee-herdsman-converters';

const warnings = [];
setLogger({debug() {}, info() {}, warning(message) { warnings.push(message); }, error: assert.fail});
const controls = Array.from({length: 24}, (_, i) => i);
const diagnostics = [24, 25, 26, 27, 28, 29];

// Match Z2M: install its logger before importing the external converter.
const {default: raw} = await import('../../zigbee2mqtt/wled-zb-c6.mjs');
const definition = prepareDefinition(raw);

function bench(t) {
    t.mock.timers.enable({apis: ['setTimeout']});
    warnings.length = 0;
    async function tick(ms) {
        t.mock.timers.tick(ms);
        await flush();
    }
    function controller(ieeeAddr, interval = 0) {
        const reads = [];
        const ep = {
            async read(cluster, ids) {
                assert.equal(cluster, 0xFCB0);
                reads.push([...ids]);
                return Object.fromEntries(ids.map(id => [id, 0]));
            },
        };
        const device = {ieeeAddr, getEndpoint: id => id === 10 ? ep : undefined};
        const options = {wled_diagnostics_poll_interval: interval};
        const emit = (type, extra = {}) => definition.onEvent({type,
            data: type === 'stop' ? {ieeeAddr} : {device, options, ...extra}});
        t.after(() => emit('stop'));
        return {device, emit, ep, reads};
    }
    return {controller, tick};
}

test('start and join burst coalesce, diagnostics remain independent, stop cancels timers', async t => {
    const {controller, tick} = bench(t);
    const {emit, reads} = controller('0x01', 120);
    await emit('start');
    await emit('deviceJoined');
    await emit('deviceAnnounce');
    await emit('deviceInterview', {status: 'successful'});
    assert.equal(reads.length, 0);
    await tick(3000);
    assert.deepEqual(reads.flat(), controls);
    assert.equal(reads.length, 4);
    assert.ok(reads.every(group => group.length === 6));
    await tick(117000);
    assert.deepEqual(reads.slice(4), [diagnostics]);
    await emit('deviceAnnounce');
    await tick(3000);
    assert.deepEqual(reads.slice(5).flat(), controls);
    await emit('stop');
    await tick(240000);
    assert.equal(reads.length, 9);
    assert.deepEqual(warnings, []);
});

test('zero disables diagnostic polling only; no recurring control reads or reads on option changes', async t => {
    const {controller, tick} = bench(t);
    const {emit, reads} = controller('0x02');
    await emit('start');
    await tick(3000);
    await emit('deviceOptionsChanged', {from: {}, to: {}});
    await emit('deviceInterview', {status: 'failed'});
    await tick(600000);
    assert.deepEqual(reads.flat(), controls);
    assert.deepEqual(warnings, []);
});

test('devices are independent and stopping during a read cancels remaining groups', async t => {
    const {controller, tick} = bench(t);
    const a = controller('0x03');
    const b = controller('0x04');
    const c = controller('0x05');
    const gate = Promise.withResolvers();
    const read = a.ep.read;
    a.ep.read = async (...args) => {const result = await read(...args); await gate.promise; return result;};
    await a.emit('start');
    await b.emit('deviceAnnounce');
    await c.emit('start');
    await c.emit('stop');
    await tick(3000);
    await a.emit('deviceAnnounce');
    await tick(3000);
    assert.equal(a.reads.length, 1);
    assert.deepEqual(b.reads.flat(), controls);
    assert.deepEqual(c.reads, []);
    await a.emit('stop');
    gate.resolve();
    await tick(10000);
    assert.equal(a.reads.length, 1);
    assert.deepEqual(warnings, []);
});

test('offline timeout ends the pass; a later announce can recover', async t => {
    const {controller, tick} = bench(t);
    const {ep, emit, reads} = controller('0x06');
    const read = ep.read;
    ep.read = async (...args) => {await read(...args); throw Error('timeout');};
    await emit('start');
    await tick(3000);
    await tick(60000);
    assert.equal(reads.length, 1);
    assert.equal(warnings.length, 1);
    ep.read = read;
    await emit('deviceAnnounce');
    await tick(3000);
    assert.deepEqual(reads.slice(1).flat(), controls);
});

test('announce during a failing read allows one recovery, without overlapping reads', async t => {
    const {controller, tick} = bench(t);
    const {ep, emit, reads} = controller('0x07');
    const gate = Promise.withResolvers();
    const read = ep.read;
    ep.read = async (...args) => {
        await read(...args);
        ep.read = read;
        return gate.promise;
    };
    await emit('start');
    await tick(3000);
    await emit('deviceAnnounce');
    await emit('deviceJoined');
    await tick(3000);
    assert.equal(reads.length, 1);
    gate.reject(Error('offline during startup'));
    await flush();
    await tick(3000);
    await tick(60000);
    assert.deepEqual(reads.slice(1).flat(), controls);
    assert.equal(warnings.length, 1);
});

test('incomplete read stops the pass and manual GET remains usable', async t => {
    const {controller, tick} = bench(t);
    const {device, ep, emit, reads} = controller('0x08');
    const read = ep.read;
    ep.read = async (...args) => {await read(...args); return {0: 45};};
    await emit('deviceInterview', {status: 'successful'});
    await tick(3000);
    assert.equal(reads.length, 1);
    assert.equal(warnings.length, 1);
    ep.read = read;
    for (const key of ['wled_speed', 'wled_relay_enabled', 'wled_uptime']) {
        const converter = definition.toZigbee.find(c => c.key.includes(key));
        await converter.convertGet(ep, key, {device});
    }
    assert.deepEqual(reads.slice(1), [[2], [19], [24]]);
});

test('grouped read responses decode all control IDs including relay, RGB and speed', () => {
    const values = [45, 11, 101, 128, 5, 4, 500, 500, 20, 2, 1, 22, 0, 1, 1, 850,
        255, 65280, 16711680, 1, 6, 1, 350, 1000];
    for (const cluster of [64688, '64688', 'manuSpecificWled']) {
        const reader = definition.fromZigbee.find(c => c.cluster === cluster && c.type.includes('readResponse'));
        const state = {};
        for (let i = 0; i < 24; i += 6) {
            const data = Object.fromEntries(controls.slice(i, i + 6).map(id => [id, values[id]]));
            Object.assign(state, reader.convert(definition, {data}));
        }
        assert.equal(Object.keys(state).length, 24);
        assert.equal(state.wled_speed, 101);
        assert.equal(state.wled_color_1, '#0000FF');
        assert.equal(state.wled_relay_enabled, 'Enabled');
        assert.equal(state.wled_relay_polarity, 'Active HIGH');
        assert.equal(state.wled_relay_on_delay, 350);
        assert.equal(state.wled_relay_off_delay, 1000);
    }
});

function replayPoll(controller, samples) {
    const read = controller.ep.read;
    controller.ep.read = async (cluster, ids) => {
        const response = await read(cluster, ids);
        return ids[0] === 24 ? samples.shift() : response;
    };
}

test('replay silent reset: one control pass, then only ordinary diagnostic polls', async t => {
    const {controller, tick} = bench(t);
    const a = controller('0x09', 120);
    replayPoll(a, [81706, 81826, 55, 175, 295, 415, 535, 655].map(seconds => ({24: seconds})));
    await a.emit('start');
    await tick(3000);
    assert.deepEqual(a.reads.flat(), controls);
    await tick(117000);
    await tick(120000);
    await tick(120000);
    assert.deepEqual(a.reads.slice(4), [diagnostics, diagnostics, diagnostics]);
    await tick(3000);
    assert.deepEqual(a.reads.slice(7).flat(), controls);
    for (let i = 0; i < 5; i++) await tick(120000);
    assert.deepEqual(a.reads.slice(11), Array(5).fill(diagnostics));
    assert.deepEqual(warnings, []);
});

test('a completed announce sync covers the next low uptime while other devices remain independent', async t => {
    const {controller, tick} = bench(t);
    const a = controller('0x10', 120);
    const b = controller('0x11', 120);
    for (const dev of [a, b]) {
        replayPoll(dev, [{uptime: 900}, {uptime: 20}, {uptime: 140}]);
        await dev.emit('start');
    }
    await tick(3000);
    await tick(117000);
    await a.emit('deviceAnnounce');
    await tick(3000);
    assert.deepEqual(a.reads.slice(5).flat(), controls);
    await tick(117000);
    await tick(3000);
    assert.deepEqual(b.reads.slice(6).flat(), controls);
    await tick(120000);
    assert.deepEqual(a.reads.slice(9), [diagnostics, diagnostics]);
    assert.deepEqual(b.reads.slice(10), [diagnostics]);
});

test('missing, invalid or equal uptime does not trigger reads; zero is a valid new uptime', async t => {
    const {controller, tick} = bench(t);
    const a = controller('0x12', 120);
    replayPoll(a, [{24: 500}, {}, {24: -1}, {24: null}, {24: 500}, {24: 0}]);
    await a.emit('start');
    await tick(3000);
    await tick(117000);
    for (let i = 1; i < 6; i++) await tick(120000);
    assert.deepEqual(a.reads.slice(4), Array(6).fill(diagnostics));
    await tick(3000);
    assert.deepEqual(a.reads.slice(10).flat(), controls);
});

test('stop ignores late uptime replies and the next start has a fresh baseline', async t => {
    const {controller, tick} = bench(t);
    const dev = controller('0x13', 120);
    const gate = Promise.withResolvers();
    replayPoll(dev, [{24: 900}, gate.promise]);
    await dev.emit('start');
    await tick(3000);
    await tick(117000);
    await tick(120000);
    await dev.emit('stop');
    gate.resolve({24: 500});
    await flush();
    await tick(5000);
    assert.equal(dev.reads.length, 6);
    const next = controller('0x13', 120);
    replayPoll(next, [{24: 30}]);
    await next.emit('start');
    await tick(3000);
    await tick(117000);
    await tick(3000);
    assert.deepEqual(next.reads.slice(4), [diagnostics]);
});
