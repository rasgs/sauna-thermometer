#pragma once
#include <stdint.h>

// Name offered to the MyAmbience app when it connects.
constexpr char DEVICE_NAME[] = "Sauna";

constexpr uint32_t READ_INTERVAL_MS = 2000;

// The board can't tell whether anyone is watching a broadcast, so it switches
// off this long after starting, to save the battery, in case nobody pressed RESET.
#ifndef AUTO_OFF_MINUTES
#define AUTO_OFF_MINUTES (4 * 60)
#endif
constexpr uint32_t AUTO_OFF_MS = AUTO_OFF_MINUTES * 60UL * 1000;
