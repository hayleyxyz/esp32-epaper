#pragma once

#include "HeadlineSource.h"

#include <vector>

constexpr char bbcNewsUrl[] = "https://feeds.bbci.co.uk/news/rss.xml";
constexpr char rusiRssUrl[] = "https://www.rusi.org/rss/latest-publications.xml";
constexpr char alJazeeraRssUrl[] = "https://www.aljazeera.com/xml/rss/all.xml";
constexpr char guardianRssUrl[] = "https://www.theguardian.com/world/rss";
constexpr char hackerNewsRssUrl[] = "https://news.ycombinator.com/rss";

class RssSource : public HeadlineSource {
public:
    RssSource(const char* url, const char* name) : rssUrl(url), sourceName(name) {}

    void fetchHeadlines(size_t count) override;

    const char* getSourceName() const override {
        return sourceName;
    }

private:
    const char* rssUrl;
    const char* sourceName;
};
