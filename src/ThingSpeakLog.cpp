#include "ThingSpeakLog.h"
#include <HTTPClient.h>

constexpr char ThingSpeakLog::updateUrl[];

String ThingSpeakLog::buildQuery(float temp, float pressure, float humidity, float gas) {
  return String() +
               "?api_key=" + apiKey +
               "&field1=" + String(temp, 2) +
               "&field2=" + String(pressure, 2) +
               "&field3=" + String(humidity, 2) +
               "&field4=" + String(gas, 2);
}

void ThingSpeakLog::logData(float temp, float pressure, float humidity, float gas) {

  HTTPClient http;
  String url = String(updateUrl) + buildQuery(temp, pressure, humidity, gas);
  Serial.print("Updating ThingSpeak with URL: " + url + "...");

  http.begin(url);
  int httpCode = http.GET();

  if (httpCode == 200) {
    Serial.println("ThingSpeak update OK");
  } else {
    Serial.printf("ThingSpeak error: %d\n", httpCode);
  }
  
  http.end();
}