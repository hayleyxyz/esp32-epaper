#include "IswSource.h"

#include <HTTPClient.h>
#include <ArduinoJson.h>

void IswSource::fetchHeadlines(size_t count) {
    HTTPClient http;

    http.begin(iswRussiaUkraineJson);
    
    int httpCode = http.GET();

    headlines.clear();

    if (httpCode == 200) {
        String payload = http.getString();
        
        JsonDocument doc;
        deserializeJson(doc, payload);

        for (auto event : doc["keyTakeaways"].as<JsonArray>()) {
            Serial.printf("ISW Headline: %s\n", event.as<const char*>());
            String headline = String(event.as<const char*>());
            sanitiseHeadline(headline);
            headlines.push_back(headline);
        }
    }
    else {
        Serial.printf("Failed to fetch ISW page. HTTP code: %d\n", httpCode);
    }

    http.end();
}
