#pragma once

#include <vector>
#include <Arduino.h>

class HeadlineSource {
public:
    virtual void fetchHeadlines(size_t count = 10) = 0;

    virtual const char* getSourceName() const = 0;

    std::vector<String> headlines;

    size_t maxTitleLength = 180; // Maximum length of the headline title

protected:
    void sanitiseHeadline(String& headline) {
        // Replace ’ with '
        headline.replace("‘", "'");
        headline.replace("’", "'");
    }
};