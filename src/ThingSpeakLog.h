#pragma once

#include <Arduino.h>

class ThingSpeakLog {
public:
    ThingSpeakLog(const char* apiKey) : apiKey(apiKey) {}

    void logData(float temp, float pressure, float humidity, float gas);
    constexpr static char updateUrl[] = "https://api.thingspeak.com/update";
    const char* apiKey;
private:
    String buildQuery(float temp, float pressure, float humidity, float gas);
};