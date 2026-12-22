#pragma once

struct Climate {
    float temperature;  // °C
    float humidity;     // % relative
};

void sensorsBegin();

// Both return false, leaving the output untouched, if the chip doesn't answer
// or its data fails validation.
bool readClimate(Climate &out);
bool readBatteryPercent(int &out);

// Cuts power to the Qwiic connector and keeps it off during deep sleep.
void sensorsPowerOff();
