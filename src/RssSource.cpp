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

    auto rss = doc.FirstChildElement("rss");
    if(! rss) {
      Serial.println("No rss element found in RSS feed");
      return;
    }

    auto channel = rss->FirstChildElement("channel");
    if(! channel) {
      Serial.println("No channel element found in RSS feed");
      return;
    }


    for (auto item = channel->FirstChildElement("item"); item; item = item->NextSiblingElement("item")) {
      auto titleElement = item->FirstChildElement("title");
      auto linkElement = item->FirstChildElement("link");
      if (titleElement && linkElement && index < count) {
        const auto title = titleElement->GetText();
        const auto link = linkElement->GetText();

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