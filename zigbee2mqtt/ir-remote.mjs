import {Zcl} from 'zigbee-herdsman';
import * as exposes from 'zigbee-herdsman-converters/lib/exposes';
import {deviceAddCustomCluster, onOff} from 'zigbee-herdsman-converters/lib/modernExtend';
const e = exposes.presets, ea = exposes.access;
const cluster = 'xiaonianIrConfig';
const options = {manufacturerCode: 0x6565};
const modes = {heat: 1, dry: 2, cool: 3, fan_only: 7, auto: 8};
const fans = {auto: 0, quiet: 1, low: 2, medium: 3, high: 5};
const fields = {temperature: 'temperature', ac_mode: 'mode', fan_speed: 'fan', swing: 'swing', ir_tx_status: 'txStatus'};
const brands = {tcl: 0};
const reverse = (map, value) => Object.keys(map).find((key) => map[key] === value);
const thermostat = 'hvacThermostat';
const thermostatModes = {off: 0, auto: 1, cool: 3, heat: 4, fan_only: 7, dry: 8};
const thermostatAttributes = {
    occupied_cooling_setpoint: 'occupiedCoolingSetpoint',
    system_mode: 'systemMode',
};

const fromBattery = {
    cluster: 'genPowerCfg',
    type: ['attributeReport', 'readResponse'],
    convert: (model, msg) => {
        const result = {};
        const {batteryPercentageRemaining, batteryVoltage} = msg.data;
        if (Number.isInteger(batteryPercentageRemaining) && batteryPercentageRemaining <= 200) {
            result.battery = Math.round(batteryPercentageRemaining / 2);
        }
        if (Number.isInteger(batteryVoltage) && batteryVoltage > 0 && batteryVoltage !== 0xff) {
            result.voltage = batteryVoltage * 100;
        }
        return result;
    },
};

const fromThermostat = {
    cluster: thermostat,
    type: ['attributeReport', 'readResponse'],
    convert: (model, msg) => {
        const result = {};
        const {occupiedCoolingSetpoint, systemMode} = msg.data;
        if (Number.isInteger(occupiedCoolingSetpoint) && occupiedCoolingSetpoint >= 1600 && occupiedCoolingSetpoint <= 3100) {
            result.occupied_cooling_setpoint = occupiedCoolingSetpoint / 100;
        }
        const mode = reverse(thermostatModes, systemMode);
        if (mode !== undefined) result.system_mode = mode;
        return result;
    },
};

const toThermostat = {
    key: Object.keys(thermostatAttributes),
    convertSet: async (entity, key, value) => {
        let encoded;
        if (key === 'occupied_cooling_setpoint') {
            if (!Number.isInteger(value) || value < 16 || value > 31) {
                throw new Error('occupied_cooling_setpoint must be an integer from 16 to 31 °C');
            }
            encoded = value * 100;
        } else {
            if (thermostatModes[value] === undefined) throw new Error('Unsupported system_mode');
            encoded = thermostatModes[value];
        }
        await entity.write(thermostat, {[thermostatAttributes[key]]: encoded});
        // Publish confirmed attributes from the firmware's subsequent report.
        return {};
    },
    convertGet: async (entity, key) => {
        await entity.read(thermostat, [thermostatAttributes[key]]);
    },
};

export default {
    zigbeeModel: ['IRRemote_01'], model: 'IRRemote_01', vendor: 'XiaoNian',
    description: 'Battery TCL112AC infrared transmitter (no AC feedback)', ota: true,
    configure: async (device) => {
        const endpoint = device.getEndpoint(1);
        if (endpoint.supportsInputCluster(thermostat)) {
            await endpoint.read(thermostat, Object.values(thermostatAttributes));
        }
    },
    extend: [deviceAddCustomCluster(cluster, {
        ID: 0xFC12, manufacturerCode: 0x6565,
        attributes: {
            temperature: {ID: 0x1000, type: Zcl.DataType.UINT8, write: true},
            mode: {ID: 0x1001, type: Zcl.DataType.UINT8, write: true},
            fan: {ID: 0x1002, type: Zcl.DataType.UINT8, write: true},
            swing: {ID: 0x1003, type: Zcl.DataType.UINT8, write: true},
            txStatus: {ID: 0x1004, type: Zcl.DataType.UINT8},
            acBrand: {ID: 0x1005, type: Zcl.DataType.UINT8, write: true},
        }, commands: {}, commandsResponse: {},
    }), onOff({configureReporting: false, powerOnBehavior: false})],
    exposes: [
        e.climate().withSystemMode(Object.keys(thermostatModes)).withSetpoint('occupied_cooling_setpoint', 16, 31, 1),
        e.numeric('temperature', ea.ALL).withUnit('°C').withValueMin(16).withValueMax(31).withValueStep(1),
        e.enum('ac_mode', ea.ALL, Object.keys(modes)),
        e.enum('fan_speed', ea.ALL, Object.keys(fans)),
        e.enum('swing', ea.ALL, ['off', 'on']),
        e.enum('ir_tx_status', ea.STATE_GET, ['idle', 'sending', 'sent', 'timeout']),
        e.enum('ac_brand', ea.ALL, Object.keys(brands)),
        e.battery(),
        e.batteryVoltage(),
    ],
    fromZigbee: [fromBattery, fromThermostat, {cluster, type: ['attributeReport', 'readResponse'], convert: (model, msg) => {
        const result = {};
        for (const [key, attribute] of Object.entries(fields)) {
            if (msg.data[attribute] === undefined) continue;
            const value = msg.data[attribute];
            result[key] = key === 'ac_mode' ? reverse(modes, value) : key === 'fan_speed' ? reverse(fans, value) :
                key === 'swing' ? (value ? 'on' : 'off') : key === 'ir_tx_status' ? ['idle', 'sending', 'sent', 'timeout'][value] : value;
        }
        if (msg.data.acBrand !== undefined) {
            const brand = reverse(brands, msg.data.acBrand);
            if (brand !== undefined) result.ac_brand = brand;
        }
        return result;
    }}],
    toZigbee: [toThermostat, {key: ['ac_brand'], convertSet: async (entity, key, value) => {
        if (brands[value] === undefined) throw new Error('Unsupported ac_brand');
        await entity.write(cluster, {acBrand: brands[value]}, options);
        return {};
    }, convertGet: async (entity, key) => { await entity.read(cluster, ['acBrand'], options); }},
    {key: Object.keys(fields), convertSet: async (entity, key, value) => {
        if (key === 'ir_tx_status') throw new Error('ir_tx_status is read only');
        let encoded = value;
        if (key === 'temperature') {
            if (typeof value !== 'number' || !Number.isInteger(value) || value < 16 || value > 31)
                throw new Error('temperature must be an integer 16..31');
        } else if (key === 'ac_mode' || key === 'fan_speed') {
            encoded = (key === 'ac_mode' ? modes : fans)[value];
            if (encoded === undefined) throw new Error('Unsupported setting');
        } else {
            if (!['off', 'on'].includes(value)) throw new Error('swing must be off/on');
            encoded = value === 'on' ? 1 : 0;
        }
        await entity.write(cluster, {[fields[key]]: encoded}, options);
        // No optimistic attribute state: wait for the transmitter completion report.
        return {};
    }, convertGet: async (entity, key) => { await entity.read(cluster, [fields[key]], options); }}],
};
