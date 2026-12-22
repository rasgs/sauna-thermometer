// Sauna thermometer. Broadcasts temperature and humidity over Bluetooth LE in
// the format Sensirion's MyAmbience phone app displays, so the phone keeps its
// normal WiFi or cellular connection.

#include <Arduino.h>
#include <NimBLEDevice.h>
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

void switchOff() {
    Serial.println("Switching off. Press RESET to start.");
    Serial.flush();
    NimBLEDevice::deinit();
    sensorsPowerOff();
    esp_deep_sleep_start();
}

}  // namespace

void setup() {
    Serial.begin(115200);
    setCpuFrequencyMhz(80);  // the lowest speed Bluetooth supports
    pinMode(LED_BUILTIN, OUTPUT);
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

    if (millis() >= AUTO_OFF_MS) switchOff();

    provider().handleDownload();  // sends stored history when the app asks for it
    delay(3);
}
