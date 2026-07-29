// Zigbee2MQTT external converter for Nesso N1 Plant Monitor
// Place in: Zigbee2MQTT/data/external_converters/nesso_n1.mjs

import { zcl } from 'zigbee-herdsman';
import * as m from 'zigbee-herdsman-converters/lib/modernExtend';

export default {
    zigbeeModel: ['N1 Plant Monitor'],
    model: 'N1-Plant',
    vendor: 'Nesso',
    description: 'Nesso N1 Plant Monitor — soil moisture, temperature, humidity, battery',
    extend: [
        m.temperature({endpointNames: [10]}),
        m.humidity({endpointNames: [10]}),
        m.battery({endpointNames: [10]}),
        m.numeric({
            name: 'soil_moisture_pf',
            cluster: 'genAnalogInput',
            attribute: 'presentValue',
            reporting: {min: '10_SECONDS', max: '1_HOUR', change: 1},
            description: 'Soil moisture capacitance in picofarads (pF)',
            unit: 'pF',
            access: 'STATE_GET',
            endpointNames: [11],
        }),
        m.deviceAddCustomCluster('manuSpecificNesso', {
            ID: 0xFF01,
            manufacturerCode: 0x1234,
            attributes: {},
            commands: {},
            commandsResponse: {},
        }),
    ],
    configuration: async (device, logger) => {
        // Configure attribute reporting for soil moisture
        const endpoint = device.getEndpoint(11);
        if (endpoint) {
            await endpoint.configureReporting('genAnalogInput', [{
                attribute: 'presentValue',
                minimumReportInterval: 10,
                maximumReportInterval: 3600,
                reportableChange: 1,
            }]);
        }
    },
};
