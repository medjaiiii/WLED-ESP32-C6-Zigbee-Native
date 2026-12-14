const fxNames = ["Solid","Blink","Breathe","Wipe","Wipe Random","Random Colors","Sweep","Dynamic","Colorloop","Rainbow","Scan","Scan Dual","Fade","Theater","Theater Rainbow","Running","Saw","Twinkle","Dissolve","Dissolve Rnd","Sparkle","Sparkle Dark","Sparkle+","Strobe","Strobe Rainbow","Strobe Mega","Blink Rainbow","Android","Chase","Chase Random","Chase Rainbow","Chase Flash","Chase Flash Rnd","Rainbow Runner","Colorful","Traffic Light","Sweep Random","Chase 2","Aurora","Stream","Scanner","Lighthouse","Fireworks","Rain","Tetrix","Fire Flicker","Gradient","Loading","Rolling Balls","Fairy","Two Dots","Fairytwinkle","Running Dual","Image","Chase 3","Tri Wipe","Tri Fade","Lightning","ICU","Multi Comet","Scanner Dual","Stream 2","Oscillate","Pride 2015","Juggle","Palette","Fire 2012","Colorwaves","Bpm","Fill Noise","Noise 1","Noise 2","Noise 3","Noise 4","Colortwinkles","Lake","Meteor","Copy Segment","Railway","Ripple","Twinklefox","Twinklecat","Halloween Eyes","Solid Pattern","Solid Pattern Tri","Spots","Spots Fade","Glitter","Candle","Fireworks Starburst","Fireworks 1D","Bouncing Balls","Sinelon","Sinelon Dual","Sinelon Rainbow","Popcorn","Drip","Plasma","Percent","Ripple Rainbow","Heartbeat","Pacifica","Candle Multi","Solid Glitter","Sunrise","Phased","Twinkleup","Noise Pal","Sine","Phased Noise","Flow","Chunchun","Dancing Shadows","Washing Machine","Rotozoomer","Blends","TV Simulator","Dynamic Smooth","Spaceships","Crazy Bees","Ghost Rider","Blobs","Scrolling Text","Drift Rose","Distortion Waves","Soap","Octopus","Waving Cell","Pixels","Pixelwave","Juggles","Matripix","Gravimeter","Plasmoid","Puddles","Midnoise","Noisemeter","Freqwave","Freqmatrix","GEQ","Waterfall","Freqpixels","RSVD","Noisefire","Puddlepeak","Noisemove","Noise2D","Perlin Move","Ripple Peak","Firenoise","Squared Swirl","PacMan","DNA","Matrix","Metaballs","Freqmap","Gravcenter","Gravcentric","Gravfreq","DJ Light","Funky Plank","Shimmer","Pulser","Blurz","Drift","Waverly","Sun Radiation","Colored Bursts","Julia","RSVD","RSVD","RSVD","Game Of Life","Tartan","Polar Lights","Swirl","Lissajous","Frizzles","Plasma Ball","Flow Stripe","Hiphotic","Sindots","DNA Spiral","Black Hole","Wavesins","Rocktaves","Akemi","PS Volcano","PS Fire","PS Fireworks","PS Vortex","PS Fuzzy Noise","PS Ballpit","PS Box","PS Attractor","PS Impact","PS Waterfall","PS Spray","PS GEQ 2D","PS GEQ Nova","PS Ghost Rider","PS Blobs","PS DripDrop","PS Pinball","PS Dancing Shadows","PS Fireworks 1D","PS Sparkler","PS Hourglass","PS Spray 1D","PS 1D Balance","PS Chase","PS Starburst","PS GEQ 1D","PS Fire 1D","PS Sonic Stream","PS Sonic Boom","PS Springy","PS Galaxy"];
const paletteNames = [
"Default","* Random Cycle","* Color 1","* Colors 1&2","* Color Gradient","* Colors Only","Party","Cloud","Lava","Ocean",
"Forest","Rainbow","Rainbow Bands","Sunset","Rivendell","Breeze","Red & Blue","Yellowout","Analogous","Splash",
"Pastel","Sunset 2","Beach","Vintage","Departure","Landscape","Beech","Sherbet","Hult","Hult 64",
"Drywet","Jul","Grintage","Rewhi","Tertiary","Fire","Icefire","Cyane","Light Pink","Autumn",
"Magenta","Magred","Yelmag","Yelblu","Orange & Teal","Tiamat","April Night","Orangery","C9","Sakura",
"Aurora","Atlantica","C9 2","C9 New","Temperature","Aurora 2","Retro Clown","Candy","Toxy Reaf","Fairy Reaf",
"Semi Blue","Pink Candy","Red Reaf","Aqua Flash","Yelblu Hot","Lite Light","Red Flash","Blink Red","Red Shift","Red Tide",
"Candy2","Traffic Light"
];
const customPaletteCount = 0;
import {logger} from 'zigbee-herdsman-converters/lib/logger';
import {light} from 'zigbee-herdsman-converters/lib/modernExtend';
import * as modernExtend from 'zigbee-herdsman-converters/lib/modernExtend';
import {presets as e, access as ea} from 'zigbee-herdsman-converters/lib/exposes';

const CLUSTER = 0xFCB0;
const ENDPOINT = 10;
const UINT16 = 0x21;

const fxLookup = Object.fromEntries(
    fxNames
        .map((name, id) => [name, id])
        .filter(([name]) => name && !name.startsWith('RSVD'))
        .map(([name, id]) => [`${id} - ${name}`, id])
);

const paletteLookup = Object.fromEntries(
    paletteNames.map(
        (name, id) => [`${id} - ${name}`, id]
    )
);

for (let i = 0; i < customPaletteCount; i++) {
    paletteLookup[`Custom ${i + 1}`] = 255 - i;
}

const powerLookup = {
    '0 - Instant': 0,
    '1 - Fade': 1,
    '2 - Forward': 2,
    '3 - Reverse': 3,
    '4 - Center out': 4,
    '5 - Edges in': 5,
};

const gpioLookup = {
    'GPIO 0': 0,
    'GPIO 1': 1,
    'GPIO 2': 2,
    'GPIO 3': 3,
    'GPIO 6': 6,
    'GPIO 7': 7,
    'GPIO 10': 10,
    'GPIO 11': 11,
};

const orderLookup = {
    'GRB': 0,
    'RGB': 1,
    'BRG': 2,
    'RBG': 3,
    'BGR': 4,
    'GBR': 5,
};

const stripLookup = {
    'WS2811 / WS2812 RGB (800 kHz)': 22,
    'WS2811 RGB (400 kHz)': 24,
    'SK6812 RGBW': 30,
};

const applyLookup = {
    'Idle': 0,
    'Apply': 1,
};

const bootLookup = {
    '0 - Always OFF': 0,
    '1 - Always ON': 1,
    '2 - Restore previous': 2,
};

const reverseLookup = {
    'Normal': 0,
    'Reversed': 1,
};

const relayEnableLookup = {
    'Disabled': 0,
    'Enabled': 1,
};

const relayGpioLookup = {
    'GPIO 6': 6,
    'GPIO 7': 7,
    'GPIO 10': 10,
    'GPIO 11': 11,
};

const relayPolarityLookup = {
    'Active LOW': 0,
    'Active HIGH': 1,
};

const params = {
    wled_relay_enabled: {
        id: 19,
        attr: 'relayEnabled',
        lookup: relayEnableLookup,
    },

    wled_relay_gpio: {
        id: 20,
        attr: 'relayGpio',
        lookup: relayGpioLookup,
    },

    wled_relay_polarity: {
        id: 21,
        attr: 'relayPolarity',
        lookup: relayPolarityLookup,
    },

    wled_relay_on_delay: {
        id: 22,
        attr: 'relayOnDelay',
        max: 2000,
    },

    wled_relay_off_delay: {
        id: 23,
        attr: 'relayOffDelay',
        max: 2000,
    },

    wled_power_on_behavior: {
        id: 13,
        attr: 'bootPolicy',
        lookup: bootLookup,
    },
    wled_effect: {
        id: 0,
        attr: 'effect',
        lookup: fxLookup,
    },
    wled_palette: {
        id: 1,
        attr: 'palette',
        lookup: paletteLookup,
    },
    wled_speed: {
        id: 2,
        attr: 'speed',
    },
    wled_intensity: {
        id: 3,
        attr: 'intensity',
    },
    wled_on_effect: {
        id: 4,
        attr: 'onEffect',
        lookup: powerLookup,
    },
    wled_off_effect: {
        id: 5,
        attr: 'offEffect',
        lookup: powerLookup,
    },

    wled_on_duration: {
        id: 6,
        attr: 'onDuration',
        max: 15000,
    },

    wled_off_duration: {
        id: 7,
        attr: 'offDuration',
        max: 15000,
    },

    wled_pixels: {
        id: 8,
        attr: 'pixels',
        max: 512,
    },

    wled_gpio: {
        id: 9,
        attr: 'gpio',
        lookup: gpioLookup,
    },

    wled_color_order: {
        id: 10,
        attr: 'colorOrder',
        lookup: orderLookup,
    },

    wled_strip_type: {
        id: 11,
        attr: 'stripType',
        lookup: stripLookup,
    },

    wled_hw_apply: {
        id: 12,
        attr: 'apply',
        lookup: applyLookup,
    },

    wled_reverse: {
        id: 14,
        attr: 'reverse',
        lookup: reverseLookup,
    },

    wled_current_limit: {
        id: 15,
        attr: 'currentLimit',
        max: 10000,
    },

    wled_color_1: {
        id: 16,
        attr: 'color1',
        type: 0x23,
        max: 0xFFFFFF,
        hex: true,
    },

    wled_color_2: {
        id: 17,
        attr: 'color2',
        type: 0x23,
        max: 0xFFFFFF,
        hex: true,
    },

    wled_color_3: {
        id: 18,
        attr: 'color3',
        type: 0x23,
        max: 0xFFFFFF,
        hex: true,
    },
};

// A diagnostic poll does not refresh the cached control fields. Read those
// separately once per startup/join, letting normal readResponse handlers publish.
const controlIds = Object.values(params).map(p => p.id).sort((a, b) => a - b);
const syncJobs = new Map();
// Per-device live samples only. MQTT state can be cached across restarts.
const pollSessions = new Map();
const syncNamespace = 'zhc:wled-zb-c6';

function scheduleControlSync(device) {
    const key = device.ieeeAddr;
    const previous = syncJobs.get(key);
    if (previous?.running) {
        // An announce while an offline read is timing out can signal recovery.
        previous.rejoined = device;
        return;
    }
    if (previous) clearTimeout(previous.timer);

    // Allow the receive extension to start and collapse a burst of join events.
    const session = pollSessions.get(key);
    const baseline = session?.uptime;
    const job = {};
    syncJobs.set(key, job);
    job.timer = setTimeout(async () => {
        if (syncJobs.get(key) !== job) return;
        job.running = true;
        let failed = false;
        try {
            const ep = device.getEndpoint(ENDPOINT);
            if (!ep) throw new Error('endpoint 10 missing');
            for (let i = 0; i < controlIds.length; i += 6) {
                if (syncJobs.get(key) !== job) return;
                const ids = controlIds.slice(i, i + 6);
                const result = await ep.read(CLUSTER, ids, {sendPolicy: 'immediate'});
                if (Object.keys(result).length !== ids.length) {
                    throw new Error(`incomplete response for IDs ${ids.join(',')}`);
                }
            }
            if (syncJobs.get(key) === job) {
                // An announce may already have refreshed settings since the last
                // poll. Retire that old baseline, but preserve any newer sample.
                if (session && session.uptime === baseline) session.uptime = undefined;
                logger.info(`WLED settings read: ${controlIds.length} attributes from ${key}`, syncNamespace);
            }
        } catch (error) {
            failed = true;
            if (syncJobs.get(key) === job) {
                logger.warning(`WLED settings sync stopped for ${key}: ${error}`, syncNamespace);
            }
        } finally {
            if (syncJobs.get(key) === job) {
                syncJobs.delete(key);
                if (failed && job.rejoined) scheduleControlSync(job.rejoined);
            }
        }
    }, 2000);
    job.timer.unref();
}

function syncOnEvent(event) {
    const {type, data} = event;
    if (type === 'stop') {
        const job = syncJobs.get(data.ieeeAddr);
        if (job) clearTimeout(job.timer);
        syncJobs.delete(data.ieeeAddr);
        pollSessions.delete(data.ieeeAddr);
    } else if (type === 'start' || type === 'deviceJoined' || type === 'deviceAnnounce' ||
        (type === 'deviceInterview' && data.status === 'successful')) {
        if (data.options?.disabled) return;
        if (type === 'start') pollSessions.set(data.device.ieeeAddr, {});
        scheduleControlSync(data.device);
    }
}

// Diagnostics are read-only and available in firmware v0.7.0a and later.
const diagnostics = {
    wled_uptime: {id: 24, attr: 'uptime'},
    wled_free_heap: {id: 25, attr: 'freeHeap'},
    wled_min_free_heap: {id: 26, attr: 'minFreeHeap'},
    wled_reset_reason: {id: 27, attr: 'resetReason', resetReason: true},
    wled_zigbee_channel: {id: 28, attr: 'zigbeeChannel'},
    wled_flash_size: {id: 29, attr: 'flashSize'},
};
// Poll on the coordinator, not on the ESP32. One batched ZCL read per
// interval; no autonomous reporting, extra flash writes or retry loop.
// Older converter packages without the poll helper retain manual GET.
const diagnosticsPoll = typeof modernExtend.poll === 'function'
    ? [modernExtend.poll({
        key: 'wled_diagnostics',
        defaultIntervalSeconds: 120,
        option: e.numeric('wled_diagnostics_poll_interval', ea.SET)
            .withUnit('s')
            .withValueMin(0)
            .withValueMax(3600)
            .withValueStep(120)
            .withDescription('Diagnostics poll interval (default 120 s; 0 disables polling).'),
        poll: async (device) => {
            const ep = device.getEndpoint(ENDPOINT);
            if (!ep) return;
            const key = device.ieeeAddr;
            const session = pollSessions.get(key);
            const values = await ep.read(CLUSTER, Object.values(diagnostics).map(param => param.id));
            // Ignore late replies after stop/restart. Only a fresh diagnostic
            // read can trigger fallback, never a control reply or manual GET.
            if (!session || session !== pollSessions.get(key)) return;
            const field = diagnostics.wled_uptime;
            const uptime = values?.[field.id] ?? values?.[field.attr];
            if (!Number.isInteger(uptime) || uptime < 0 || uptime > 0xFFFFFFFF) return;
            if (session.uptime !== undefined && uptime < session.uptime) {
                logger.info(`WLED uptime decreased: ${session.uptime} -> ${uptime} s for ${key}`, syncNamespace);
                scheduleControlSync(device);
            }
            session.uptime = uptime;
        },
    })]
    : [];

const resetReasons = [
    'Unknown', 'Power on', 'External reset', 'Software reset',
    'Panic', 'Interrupt watchdog', 'Task watchdog', 'Other watchdog',
    'Deep sleep', 'Brownout', 'SDIO', 'USB', 'JTAG', 'eFuse',
    'Power glitch', 'CPU lockup',
];

const wledDiagnosticsGet = {
    key: Object.keys(diagnostics),
    convertGet: async (entity, key, meta) => {
        const ep = meta.device.getEndpoint(ENDPOINT);
        if (!ep) throw new Error('WLED endpoint 10 not found');
        await ep.read(CLUSTER, [diagnostics[key].id]);
    },
};

function decodeValue(param, value) {
    if (param.resetReason) {
        return resetReasons[Number(value)] ?? `Unknown (${value})`;
    }
    if (param.hex) {
        return '#' + Number(value)
            .toString(16)
            .padStart(6, '0')
            .toUpperCase();
    }

    if (!param.lookup) return Number(value);

    return Object.keys(param.lookup).find(
        name => param.lookup[name] === Number(value)
    );
}

const wledSet = {
    key: Object.keys(params),

    convertSet: async (entity, key, value, meta) => {
        const param = params[key];
        const ep = meta.device.getEndpoint(ENDPOINT);

        if (!ep) {
            throw new Error('WLED endpoint 10 not found');
        }

               let number;

        if (param.hex) {
            if (typeof value !== 'string' ||
                !/^#[0-9A-Fa-f]{6}$/.test(value)) {
                throw new Error('Use #RRGGBB format');
            }

            number = parseInt(value.substring(1), 16);

        } else {
            number = param.lookup
                ? param.lookup[value]
                : Number(value);
        }

        if (!Number.isInteger(number) ||
            number < 0 ||
            number > (param.max ?? 255)) {
            throw new Error(`Invalid ${key}: ${value}`);
        }

        if (key === 'wled_current_limit' &&
            number !== 0 && number < 200) {
            throw new Error('Current limit: 0 or 200-10000 mA');
        }

await ep.write(CLUSTER, {
    [param.id]: {
        value: number,
        type: param.type ?? UINT16,
    },
});

return {
    state: {
        [key]: key === 'wled_hw_apply'
            ? 'Idle'
            : decodeValue(param, number),
    },
};
    },

    convertGet: async (entity, key, meta) => {
        const ep = meta.device.getEndpoint(ENDPOINT);

        await ep.read(CLUSTER, [params[key].id]);
    },
};

function receiveAttributes(model, msg) {
    const result = {};

    for (const [key, param] of Object.entries({...params, ...diagnostics})) {
        const raw = msg.data[param.id]
            ?? msg.data[param.attr];

        if (raw !== undefined) {
            const decoded = decodeValue(param, raw);

            if (decoded !== undefined) {
                result[key] = decoded;
            }
        }
    }

    return result;
}

export default {
    zigbeeModel: ['WLED-ZB-C6'],
    model: 'WLED-ZB-C6',
    vendor: 'Medjai',
    description: 'WLED Zigbee Native RGB Controller',

    onEvent: syncOnEvent,
    extend: [
        ...diagnosticsPoll,
        light({
            color: {
                modes: ['hs'],
                enhancedHue: false,
            },
            powerOnBehavior: false,
            effect: false,
        }),
    ],

    fromZigbee: [
        {
            cluster: CLUSTER,
            type: ['attributeReport', 'readResponse'],
            convert: receiveAttributes,
        },
        // Herdsman may emit the name of an unknown numeric cluster as
        // a string ("64688"), not a number (64688). Z2M matches strictly.
        {
            cluster: String(CLUSTER),
            type: ['attributeReport', 'readResponse'],
            convert: receiveAttributes,
        },
        {
            cluster: 'manuSpecificWled',
            type: ['attributeReport', 'readResponse'],
            convert: receiveAttributes,
        },
    ],

    toZigbee: [wledSet, wledDiagnosticsGet],

    exposes: [
        e.numeric('wled_uptime', ea.STATE | ea.GET)
            .withLabel('Uptime').withUnit('s').withCategory('diagnostic'),
        e.numeric('wled_free_heap', ea.STATE | ea.GET)
            .withLabel('Free heap').withUnit('B').withCategory('diagnostic'),
        e.numeric('wled_min_free_heap', ea.STATE | ea.GET)
            .withLabel('Minimum free heap').withUnit('B').withCategory('diagnostic'),
        e.text('wled_reset_reason', ea.STATE | ea.GET)
            .withLabel('Reset reason').withCategory('diagnostic'),
        e.numeric('wled_zigbee_channel', ea.STATE | ea.GET)
            .withLabel('Zigbee channel')
            .withDescription('Current channel; 0 means unknown')
            .withCategory('diagnostic'),
        e.numeric('wled_flash_size', ea.STATE | ea.GET)
            .withLabel('Flash size').withUnit('B').withCategory('diagnostic'),

        e.enum(
            'wled_relay_enabled',
            ea.ALL,
            Object.keys(relayEnableLookup)
        )
            .withLabel('Relay control')
            .withDescription('External LED power switch')
            .withCategory('config'),

        e.enum(
            'wled_relay_gpio',
            ea.ALL,
            Object.keys(relayGpioLookup)
        )
            .withLabel('Relay GPIO')
            .withCategory('config'),

        e.enum(
            'wled_relay_polarity',
            ea.ALL,
            Object.keys(relayPolarityLookup)
        )
            .withLabel('Relay polarity')
            .withCategory('config'),

        e.numeric('wled_relay_on_delay', ea.ALL)
            .withLabel('Relay ON delay')
            .withDescription('Power stabilization before animation')
            .withUnit('ms')
            .withValueMin(0)
            .withValueMax(2000)
            .withValueStep(50)
            .withCategory('config'),

        e.numeric('wled_relay_off_delay', ea.ALL)
            .withLabel('Relay OFF delay')
            .withDescription('Delay after LED fade-out')
            .withUnit('ms')
            .withValueMin(0)
            .withValueMax(2000)
            .withValueStep(50)
            .withCategory('config'),

        e.enum(
            'wled_reverse',
            ea.ALL,
            Object.keys(reverseLookup)
        )
            .withLabel('LED direction')
            .withCategory('config'),

        e.numeric('wled_current_limit', ea.ALL)
            .withLabel('Estimated current limit')
            .withDescription('0 = WLED per-bus configuration')
            .withUnit('mA')
            .withValueMin(0)
            .withValueMax(10000)
            .withValueStep(200)
            .withCategory('config'),

        e.text('wled_color_1', ea.ALL)
            .withLabel('Color 1 - RGB')
            .withDescription('Exact RGB color: #RRGGBB'),

        e.text('wled_color_2', ea.ALL)
            .withLabel('Color 2 - RGB')
            .withDescription('Secondary color: #RRGGBB'),

        e.text('wled_color_3', ea.ALL)
            .withLabel('Color 3 - RGB')
            .withDescription('Tertiary color: #RRGGBB'),

        e.enum(
            'wled_power_on_behavior',
            ea.ALL,
            Object.keys(bootLookup)
        )
            .withLabel('Power-on behavior')
            .withDescription('Behavior after power restoration')
            .withCategory('config'),

        e.enum(
            'wled_effect',
            ea.ALL,
            Object.keys(fxLookup)
        )
            .withLabel('WLED Effect')
            .withDescription('WLED animation effect'),

        e.enum(
            'wled_palette',
            ea.ALL,
            Object.keys(paletteLookup)
        )
            .withLabel('WLED Palette')
            .withDescription('WLED color palette'),

        e.enum(
            'wled_on_effect',
            ea.ALL,
            Object.keys(powerLookup)
        ).withLabel('Power on effect'),

        e.enum(
            'wled_off_effect',
            ea.ALL,
            Object.keys(powerLookup)
        ).withLabel('Power off effect'),

        e.numeric('wled_on_duration', ea.ALL)
            .withLabel('Power on duration')
            .withUnit('ms')
            .withValueMin(0)
            .withValueMax(15000)
            .withValueStep(100),

        e.numeric('wled_off_duration', ea.ALL)
            .withLabel('Power off duration')
            .withUnit('ms')
            .withValueMin(0)
            .withValueMax(15000)
            .withValueStep(100),

        e.numeric('wled_speed', ea.ALL)
            .withLabel('WLED Speed')
            .withValueMin(0)
            .withValueMax(255)
            .withValueStep(1)
            .withDescription('Animation speed'),

        e.numeric('wled_intensity', ea.ALL)
            .withLabel('WLED Intensity')
            .withValueMin(0)
            .withValueMax(255)
            .withValueStep(1)
            .withDescription('Animation intensity'),

       e.numeric('wled_pixels', ea.ALL)
            .withLabel('LED pixel count')
            .withValueMin(1)
            .withValueMax(512)
            .withValueStep(1)
            .withCategory('config'),

        e.enum(
            'wled_gpio',
            ea.ALL,
            Object.keys(gpioLookup)
        )
            .withLabel('LED data GPIO')
            .withCategory('config'),

        e.enum(
            'wled_color_order',
            ea.ALL,
            Object.keys(orderLookup)
        )
            .withLabel('LED color order')
            .withCategory('config'),

        e.enum(
            'wled_strip_type',
            ea.ALL,
            Object.keys(stripLookup)
        )
            .withLabel('LED strip type')
            .withCategory('config'),

        e.enum(
            'wled_hw_apply',
            ea.ALL,
            Object.keys(applyLookup)
        )
            .withLabel('Apply hardware configuration')
            .withDescription('Automatically turn off, save and restart')
            .withCategory('config'),
    ],
};
