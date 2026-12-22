#include "sensors.h"

#include <Arduino.h>
#include <Wire.h>
#include <driver/gpio.h>

namespace {

constexpr gpio_num_t PIN_QWIIC_POWER = GPIO_NUM_0;  // high = on; also the BOOT button
constexpr uint32_t I2C_HZ = 50000;                  // slow, to tolerate a long sensor cable

constexpr uint8_t FUEL_GAUGE = 0x36;  // MAX17048, on the board
constexpr uint8_t GAUGE_VCELL = 0x02;
constexpr uint8_t GAUGE_SOC = 0x04;

uint8_t crc8(const uint8_t *data, size_t length) {
    uint8_t crc = 0xFF;
    while (length--) {
        crc ^= *data++;
        for (int bit = 0; bit < 8; bit++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
    }
    return crc;
}

bool readSht35(uint8_t address, Climate &out) {
    // Single measurement, high repeatability, no clock stretching.
    Wire.beginTransmission(address);
    Wire.write(0x24);
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) return false;
    delay(20);

    uint8_t data[6];
    if (Wire.requestFrom(address, sizeof(data)) != sizeof(data)) return false;
    Wire.readBytes(data, sizeof(data));
    if (crc8(data, 2) != data[2] || crc8(data + 3, 2) != data[5]) return false;

    out.temperature = -45.0f + 175.0f * ((data[0] << 8) | data[1]) / 65535.0f;
    out.humidity = 100.0f * ((data[3] << 8) | data[4]) / 65535.0f;
    return true;
}

bool readGauge(uint8_t reg, uint16_t &out) {
    Wire.beginTransmission(FUEL_GAUGE);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(FUEL_GAUGE, static_cast<uint8_t>(2)) != 2) return false;
    out = Wire.read() << 8;
    out |= Wire.read();
    return true;
}

}  // namespace

void sensorsBegin() {
    // A pull-up rather than a driven output, so pressing BOOT is harmless.
    pinMode(PIN_QWIIC_POWER, INPUT_PULLUP);
    delay(50);
    Wire.begin(SDA, SCL, I2C_HZ);
    Wire.setTimeOut(50);

    Serial.print("I2C devices:");
    for (uint8_t address = 0x08; address < 0x78; address++) {
        Wire.beginTransmission(address);
        if (Wire.endTransmission() == 0) Serial.printf(" 0x%02x", address);
    }
    Serial.println();
}

bool readClimate(Climate &out) {
    // The address depends on the breakout's ADDR jumper: stay on the one that
    // answers, and try the other one after a failure.
    static uint8_t address = 0x45;
    if (readSht35(address, out)) return true;
    address ^= 0x44 ^ 0x45;
    return false;
}

bool readBatteryPercent(int &out) {
    uint16_t cell, charge;
    if (!readGauge(GAUGE_VCELL, cell) || !readGauge(GAUGE_SOC, charge)) return false;
    out = constrain(static_cast<int>(lroundf(charge / 256.0f)), 0, 100);
    return true;
}

void sensorsPowerOff() {
    Wire.end();
    pinMode(PIN_QWIIC_POWER, OUTPUT);
    digitalWrite(PIN_QWIIC_POWER, LOW);
    gpio_hold_en(PIN_QWIIC_POWER);
    gpio_deep_sleep_hold_en();
}
