#include "RssSource.h"

#include <HTTPClient.h>
#include <tinyxml2.h>

void RssSource::fetchHeadlines(size_t count) {
  HTTPClient http;
  http.begin(rssUrl);
  int httpCode = http.GET();

  headlines.clear();

  if (httpCode == 200) {
    String payload = http.getString();
    tinyxml2::XMLDocument doc;
    doc.Parse(payload.c_str());

    auto index = 0;

    tinyxml2::XMLElement* channel = doc.FirstChildElement("rss")->FirstChildElement("channel");
    for (tinyxml2::XMLElement* item = channel->FirstChildElement("item"); item; item = item->NextSiblingElement("item")) {
      const char* title = item->FirstChildElement("title")->GetText();
      const char* link = item->FirstChildElement("link")->GetText();
      if (title && link && index < count) {
        Serial.printf("RSS Headline: %s\n", title);
        String headline = String(title);
        sanitiseHeadline(headline);
        headlines.push_back(headline);
        index++;
      }
    }
  } else {
    Serial.printf("Failed to fetch RSS, HTTP code: %d\n", httpCode);
  }

  http.end();
}