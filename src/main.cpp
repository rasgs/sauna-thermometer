// Sauna thermometer. Broadcasts temperature and humidity over Bluetooth LE in
// the format Sensirion's MyAmbience phone app displays, so the phone keeps its
// normal WiFi or cellular connection.

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <Sensirion_Gadget_BLE.h>

#include "config.h"
#include "sensors.h"

namespace {

// Broadcast while the sensor doesn't answer, to show that the board itself is
// alive. The format has no "no reading" value; this is the lowest it can carry.
constexpr Climate SENSOR_FAULT = {-45.0f, 0.0f};

uint32_t lastReadMs = 0;

// Created on first use: the constructor reads a global table in the library,
// which may not be initialised yet if this were a global itself.
DataProvider &provider() {
    static NimBLELibraryWrapper ble;
    static DataProvider instance(ble, DataType::T_RH_V3, false, true);
    return instance;
}

void readAndBroadcast() {
    Climate climate;
    // Retry, since a long cable can garble a reading now and then. Three tries
    // cover both sensor addresses and return to the first.
    if (readClimate(climate) || readClimate(climate) || readClimate(climate)) {
        Serial.printf("%.1f C  %.1f %%RH", climate.temperature, climate.humidity);
    } else {
        climate = SENSOR_FAULT;
        Serial.print("No sensor");
    }
    provider().writeValueToCurrentSample(climate.temperature,
                                       SignalType::TEMPERATURE_DEGREES_CELSIUS);
    provider().writeValueToCurrentSample(climate.humidity,
                                       SignalType::RELATIVE_HUMIDITY_PERCENTAGE);
    provider().commitSample();

    int battery;
    if (readBatteryPercent(battery)) {
        provider().setBatteryLevel(battery);
        Serial.printf("  battery %d%%", battery);
    }
    Serial.println();
}

// The on/off state lives in flash because pressing RESET clears all memory.
bool loadRunning() {
    Preferences store;
    store.begin("power");
    return store.getBool("running", false);
}

void saveRunning(bool running) {
    Preferences store;
    store.begin("power");
    store.putBool("running", running);
}

// RESET works as an on/off button: each press flips the saved state. The chip
// reports a press as a power-on, so connecting power flips it too. After a crash
// or a voltage dip it carries on as it was.
bool shouldRun() {
    bool running = loadRunning();
    if (esp_reset_reason() == ESP_RST_POWERON) {
        running = !running;
        saveRunning(running);
    }
    return running;
}

void blink(int times, uint32_t ms) {
    while (times--) {
        digitalWrite(LED_BUILTIN, HIGH);
        delay(ms);
        digitalWrite(LED_BUILTIN, LOW);
        delay(ms);
    }
}

void switchOff() {
    Serial.println("Switching off. Press RESET to start.");
    Serial.flush();
    blink(3, 100);
    sensorsPowerOff();
    esp_deep_sleep_start();
}

}  // namespace

void setup() {
    Serial.begin(115200);
    setCpuFrequencyMhz(80);  // the lowest speed Bluetooth supports
    pinMode(LED_BUILTIN, OUTPUT);
    if (!shouldRun()) switchOff();
    blink(1, 1000);
    sensorsBegin();

    provider().enableAltDeviceName();
    provider().begin();
    provider().setAltDeviceName(DEVICE_NAME);
    // Favour range over battery life: the signal has to get through a sauna wall.
    NimBLEDevice::setPower(9);
    NimBLEDevice::getAdvertising()->setMinInterval(400);  // 250 ms, in 0.625 ms units
    NimBLEDevice::getAdvertising()->setMaxInterval(400);
    Serial.printf("Bluetooth ready, device ID %s\n", provider().getDeviceIdString().c_str());

    readAndBroadcast();
    lastReadMs = millis();
}

void loop() {
    if (millis() - lastReadMs >= READ_INTERVAL_MS) {
        lastReadMs = millis();
        digitalWrite(LED_BUILTIN, HIGH);  // a blink per reading shows it's running
        readAndBroadcast();
        digitalWrite(LED_BUILTIN, LOW);
    }

    if (millis() >= AUTO_OFF_MS) {
        saveRunning(false);  // so the next press starts it
        NimBLEDevice::deinit();
        switchOff();
    }

    provider().handleDownload();  // sends stored history when the app asks for it
    delay(3);
}
