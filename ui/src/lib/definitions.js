/*
 * This program is free software; you can use it, redistribute it
 * and / or modify it under the terms of the GNU General Public License
 * (GPL) as published by the Free Software Foundation; either version 3
 * of the License or (at your option) any later version.
 */

export const OBDStateType = { READ: 0, CALC: 1 };

export const OBDResponseFormat = {
    PREDEFINED: 0,
    INT_8: 1,
    INT_16: 2,
    INT_32: 3,
    INT_64: 4,
};

export const ValueTypes = {
    BOOL: 'bool',
    FLOAT: 'float',
    INT: 'int',
};

export const NetworkMode = {
    AUTO: 2,
    GSM: 13,
    WCDMA: 14,
    LTE: 38,
    GSM_LTE: 51,
};

export const OBD2Protocol = {
    AUTOMATIC: '0',
    SAE_J1850_PWM_41_KBAUD: '1',
    SAE_J1850_PWM_10_KBAUD: '2',
    ISO_9141_5_BAUD_INIT: '3',
    ISO_14230_5_BAUD_INIT: '4',
    ISO_14230_FAST_INIT: '5',
    ISO_15765_11_BIT_500_KBAUD: '6',
    ISO_15765_29_BIT_500_KBAUD: '7',
    ISO_15765_11_BIT_250_KBAUD: '8',
    ISO_15765_29_BIT_250_KBAUD: '9',
    SAE_J1939_29_BIT_250_KBAUD: 'A',
};

export const MQTTIdentifierType = { MAC: 0, MAC_IMEI: 1, CUSTOM: 2 };
export const MQTTProtocol = { MQTT: 0, WEBSOCKET: 1 };
export const OTAMode = { FIRMWARE: 'fw', LITTLE_FS: 'fs' };

export const BuildInExpressionVars = ['millis'];
export const BuildInExpressionFuncs = ['afRatio', 'density', 'numDTCs'];

export const ReadFunctions = [
    { name: 'batteryVoltage', description: 'Battery Voltage' },
    { name: 'mode09Vin', description: 'Mode 09 VIN' },
    { name: 'mode09CalibrationId', description: 'Mode 09 Calibration ID' },
    { name: 'mode09Cvn', description: 'Mode 09 Calibration Verification Number' },
    { name: 'mode09EcuName', description: 'Mode 09 ECU Name' },
];

export const ValueFormatFunctions = [
    { name: 'toBitStr', description: 'Format as Bit String' },
    { name: 'toMiles', description: 'Convert km to mi' },
    { name: 'toGallons', description: 'Convert L to gal' },
    { name: 'toMPG', description: 'Convert L/100km to MPG' },
    { name: 'payload', description: 'Output raw payload' },
    { name: 'mode09Vin', description: 'Decode Mode 09 VIN' },
    { name: 'mode09AsciiItems', description: 'Decode Mode 09 ASCII items' },
    { name: 'mode09HexItems', description: 'Decode Mode 09 hex items' },
];

export const DeviceClasses = [
    { name: 'battery', description: 'Percentage of battery that is left', units: ['%'] },
    { name: 'current', description: 'Current', units: ['A', 'mA'] },
    { name: 'distance', description: 'Generic distance', units: ['km', 'm', 'mi', 'yd', 'in'] },
    { name: 'duration', description: 'Time period', units: ['h', 'min', 's', 'ms'] },
    { name: 'energy', description: 'Energy', units: ['Wh', 'kWh'] },
    { name: 'energy_distance', description: 'Energy Distance', units: ['kWh/100km', 'Wh/km', 'mi/kWh', 'km/kWh'] },
    { name: 'energy_storage', description: 'Energy Storage', units: ['J', 'kJ', 'MJ', 'GJ', 'mWh', 'Wh', 'kWh', 'MWh', 'GWh', 'TWh'] },
    { name: 'power', description: 'Power', units: ['W', 'kW'] },
    { name: 'pressure', description: 'Pressure', units: ['bar', 'hPa', 'kPa', 'psi'] },
    { name: 'speed', description: 'Generic speed', units: ['km/h', 'mph'] },
    { name: 'temperature', description: 'Temperature', units: ['°C', '°F', 'K'] },
    { name: 'voltage', description: 'Voltage', units: ['V', 'mV'] },
    { name: 'volume', description: 'Generic volume', units: ['L', 'gal'] },
    { name: 'volume_storage', description: 'Generic stored volume', units: ['L', 'gal'] },
];

export const DEVICE_WITH_NETWORK_MODE = {
    'T-A7670X': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-A7670X_BLE': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-A7670X-NO-GPS': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-A7670X-NO-GPS_BLE': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-A7670X-GPS-SHIELD': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-A7670X-GPS-SHIELD_BLE': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-Call-A7670X-V1-0': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-Call-A7670X-V1-0_BLE': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-Call-A7670X-V1-1': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-Call-A7670X-V1-1_BLE': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-A7608X': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-A7608X_BLE': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.WCDMA, NetworkMode.LTE],
    'T-SIM7000G': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.LTE, NetworkMode.GSM_LTE],
    'T-SIM7000G_BLE': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.LTE, NetworkMode.GSM_LTE],
    'T-SIM7070G': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.LTE, NetworkMode.GSM_LTE],
    'T-SIM7070G_BLE': [NetworkMode.AUTO, NetworkMode.GSM, NetworkMode.LTE, NetworkMode.GSM_LTE],
};

export const dataIntervals = [1, 3, 5];
export const diagnosticIntervals = [30, 60, 120];
export const discoveryIntervals = [300, 1800, 3600];
export const locationIntervals = [10, 30, 60];

export function stripEmptyProps(obj) {
    if (Array.isArray(obj)) {
        return obj.map(stripEmptyProps);
    }
    if (obj !== null && typeof obj === 'object') {
        const result = {};
        for (const [k, v] of Object.entries(obj)) {
            if (v !== null && v !== undefined && v !== '') {
                result[k] = stripEmptyProps(v);
            }
        }
        return result;
    }
    return obj;
}
