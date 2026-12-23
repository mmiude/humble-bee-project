const express = require('express');
const mqtt = require('mqtt');
const path = require('path');
const util = require('util');
const fs = require('fs');
const bodyParser = require('body-parser');
const app = express();

const readFile = util.promisify(fs.readFile);
const writeFile = util.promisify(fs.writeFile);

// 1. MQTT CONFIGURATION
const host = 'broker.hivemq.com';
const protocol = 'mqtt';
const port = '1883';
const clientId = 'miude' + Math.random().toString(36).substring(2, 8);
const hostURL = `${protocol}://${host}:${port}`;

// Topics matching your microcontroller
const topicCo2 = 'humbleBee/co2';
const topicBees = 'humbleBee/bees';
const topicAck = 'humbleBee/ack';
const topicSchedule = 'humbleBee/schedule';
const topicCommand = 'humbleBee/command';
const topicReporting = 'humbleBee/config/reporting';

const options = {
    keepalive: 60,
    clientId: clientId,
    protocolId: 'MQTT',
    protocolVersion: 4,
    clean: true,
    reconnectPeriod: 1000,
    connectTimeout: 30 * 1000,
};

app.use(bodyParser.json());

// Allowed interval presets in seconds (5m, 15m, 30m, 1h, 6h, 12h, 24h)
const ALLOWED_INTERVALS_SEC = [120, 300, 900, 1800, 3600, 21600, 43200, 86400];

// Store latest sensor readings, ack, and calibration status in memory
let latestSensors = {
    co2: '--',
    bees: '--',
    lastUpdated: null,
    lastAck: null,
    isCalibrated: false,
    pendingCalibration: false,
    intervalSec: null
};

let lastCommandSent = 'Command';

// Persistent files
const scheduleFile = path.resolve(__dirname, './schedules.json');
const configFile = path.resolve(__dirname, './config.json');

// Device config & wake-up sync state
let deviceConfig = {
    intervalSec: null,        // e.g. 3600 (seconds)
    isCalibrated: false,      // true = green indicator, false = red indicator
    pendingCalibration: false,
    pendingScheduleSync: false,
    pendingReportingSync: false
};

// Load saved config on startup
async function loadConfig() {
    try {
        const data = await readFile(configFile);
        deviceConfig = { ...deviceConfig, ...JSON.parse(data) };
        latestSensors.isCalibrated = Boolean(deviceConfig.isCalibrated);
        latestSensors.pendingCalibration = Boolean(deviceConfig.pendingCalibration);
        latestSensors.intervalSec = deviceConfig.intervalSec;
    } catch (e) {
        // File doesn't exist yet, use defaults
    }
}

async function saveConfig() {
    latestSensors.isCalibrated = Boolean(deviceConfig.isCalibrated);
    latestSensors.pendingCalibration = Boolean(deviceConfig.pendingCalibration);
    latestSensors.intervalSec = deviceConfig.intervalSec;
    await writeFile(configFile, JSON.stringify(deviceConfig, null, 2));
}

async function readSchedules() {
    try {
        const data = await readFile(scheduleFile);
        return JSON.parse(data);
    } catch (e) {
        return [];
    }
}

async function writeSchedules(data) {
    await writeFile(scheduleFile, JSON.stringify(data, null, 2));
}

// Helper: Push only newly updated settings/commands when the device checks in with sensor data
async function syncPendingToDevice() {
    if (deviceConfig.pendingScheduleSync) {
        const schedules = await readSchedules();
        const eventsArray = schedules.map(item => [item.on, item.off]);
        const mqttPayload = JSON.stringify(eventsArray);

        mqttClient.publish(topicSchedule, mqttPayload, { qos: 1, retain: false }, async (err) => {
            if (!err) {
                console.log(`Synced pending schedules to ${topicSchedule}:`, mqttPayload);
                deviceConfig.pendingScheduleSync = false;
                await saveConfig();
            }
        });
    }

    if (deviceConfig.pendingReportingSync) {
        const reportingPayload = deviceConfig.intervalSec ? String(deviceConfig.intervalSec) : '';
        mqttClient.publish(topicReporting, reportingPayload, { qos: 1, retain: false }, async (err) => {
            if (!err) {
                console.log(`Synced pending reporting interval to ${topicReporting}: "${reportingPayload}"`);
                deviceConfig.pendingReportingSync = false;
                await saveConfig();
            }
        });
    }

    if (deviceConfig.pendingCalibration) {
        mqttClient.publish(topicCommand, 'CALIBRATE', { qos: 1, retain: false }, async (err) => {
            if (!err) {
                console.log(`Synced pending CALIBRATE command to ${topicCommand}`);
                deviceConfig.pendingCalibration = false;
                deviceConfig.isCalibrated = true;
                await saveConfig();
            }
        });
    }
}

// 2. CONNECT TO MQTT BROKER
const mqttClient = mqtt.connect(hostURL, options);

mqttClient.on('connect', async () => {
    await loadConfig();
    console.log(`mqttClient connected with id: ${clientId}`);
    mqttClient.subscribe([topicCo2, topicBees, topicAck], { qos: 1 }, (err) => {
        if (err) console.log(`Subscribe error: ${err}`);
        else console.log(`Subscribed to ${topicCo2}, ${topicBees}, and ${topicAck}`);
    });
});

mqttClient.on('error', (err) => {
    console.log(`mqttClient error: ${err}`);
});

// Listen for incoming CO2, Bee count, and ACK/BOOT messages
mqttClient.on('message', async (topic, payload) => {
    const rawValue = payload.toString().trim();
    console.log(`Received [${topic}]: ${rawValue}`);

    let value = rawValue;
    try {
        const parsed = JSON.parse(rawValue);
        value = parsed.msg ?? parsed.value ?? rawValue;
    } catch (e) {
        // Not JSON, keep raw string/number
    }

    const timeStr = new Date().toLocaleTimeString('fi-FI', {
        hour: '2-digit',
        minute: '2-digit',
        second: '2-digit'
    });

    const dateStr = new Date().toLocaleTimeString('fi-FI', {
        day: '2-digit',
        month: '2-digit',
        year: '2-digit',
    });

    // When sensor data arrives, update dashboard AND push any newly queued events/commands
    if (topic === topicCo2 || topic === topicBees) {
        if (topic === topicCo2) {
            latestSensors.co2 = value;
            await syncPendingToDevice();
        }
        if (topic === topicBees) latestSensors.bees = value;
    }

    if (topic === topicAck) {
        const upper = rawValue.toUpperCase();
        if (upper === 'BOOT') {
            latestSensors.lastUpdated = `Device booted ${dateStr}`;
        } else if (upper === 'CALIBRATED') {
            deviceConfig.isCalibrated = true;
            deviceConfig.pendingCalibration = false;
            await saveConfig();
        } else if (upper === 'UNCALIBRATED') {
            deviceConfig.isCalibrated = false;
            await saveConfig();
        } else if (upper === 'OK') {
            latestSensors.lastAck = `Events received ${dateStr}`;
        } else {
            latestSensors.lastAck = `${rawValue} (${timeStr})`;
        }
        console.log('Device ACK:', latestSensors.lastAck);
    }
});

// 3. EXPRESS ROUTES FOR THE WEBPAGE

app.get('/', (req, res) => {
    res.sendFile(path.resolve(__dirname, './index.html'));
});

// Send latest CO2, Bee count, Calibration status, and Device ACK to the webpage
app.get('/api/sensors', (req, res) => {
    res.json(latestSensors);
});

// Send saved schedules to the calendar when the page loads
app.get('/api/schedules', async (req, res) => {
    const schedules = await readSchedules();
    res.json(schedules);
});

// Receive new schedules, save them, flag pending, and publish immediately in case device is awake
app.post('/api/schedules', async (req, res) => {
    try {
        const schedules = req.body; // Array of { on: epochSec, off: epochSec }
        await writeSchedules(schedules);

        lastCommandSent = 'Schedules';
        deviceConfig.pendingScheduleSync = true;
        await saveConfig();

        const eventsArray = schedules.map(item => [item.on, item.off]);
        const mqttPayload = JSON.stringify(eventsArray);

        mqttClient.publish(topicSchedule, mqttPayload, { qos: 1, retain: false }, (err) => {
            if (err) {
                console.log('MQTT publish error:', err);
                return res.status(500).json({ error: 'Failed to publish to MQTT' });
            }
            console.log(`Queued & published to ${topicSchedule}:`, mqttPayload);
            res.json({ status: 'ok', count: schedules.length });
        });
    } catch (e) {
        console.error(e);
        res.status(500).json({ error: 'Server error' });
    }
});

// Queue & send calibration command
app.post('/api/calibrate', async (req, res) => {
    try {
        lastCommandSent = 'Calibration';
        deviceConfig.isCalibrated = false;
        deviceConfig.pendingCalibration = true;
        await saveConfig();

        mqttClient.publish(topicCommand, 'CALIBRATE', { qos: 1, retain: false }, (err) => {
            if (err) {
                console.log('MQTT publish error:', err);
                return res.status(500).json({ error: 'Failed to publish to MQTT' });
            }
            console.log(`Queued & published to ${topicCommand}: CALIBRATE`);
            res.json({ status: 'ok' });
        });
    } catch (e) {
        console.error(e);
        res.status(500).json({ error: 'Server error' });
    }
});

// Save & queue reporting interval in seconds (300, 900, 1800, 3600, 21600, 43200, 86400)
app.post('/api/reporting', async (req, res) => {
    try {
        const intervalSec = Number(req.body.intervalSec);

        if (!ALLOWED_INTERVALS_SEC.includes(intervalSec)) {
            return res.status(400).json({ error: 'Invalid interval selection' });
        }

        const payload = String(intervalSec);
        lastCommandSent = 'Reporting interval';
        deviceConfig.intervalSec = intervalSec;
        deviceConfig.pendingReportingSync = true;
        await saveConfig();

        mqttClient.publish(topicReporting, payload, { qos: 1, retain: false }, (err) => {
            if (err) {
                console.error('MQTT publish error:', err);
                return res.status(500).json({ error: 'Failed to publish reporting config' });
            }
            console.log(`Queued & published to ${topicReporting}: ${payload}`);
            res.status(200).json({ status: 'Reporting interval queued', interval_sec: intervalSec });
        });
    } catch (e) {
        console.error(e);
        res.status(500).json({ error: 'Server error' });
    }
});

app.listen(3000, () => {
    console.log('Server started on http://localhost:3000');
});