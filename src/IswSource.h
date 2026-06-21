#pragma once

#include "HeadlineSource.h"

#include <vector>
#include <Arduino.h>

constexpr char iswRussiaUkraineJson[] = "https://gist.githubusercontent.com/hayleyxyz/e2a69faa1aa03453917d65f16fe9e645/raw/isw.json";

class IswSource : public HeadlineSource {
public:
    void fetchHeadlines(size_t count = 10) override;


    const char* getSourceName() const override {
        return "ISW";
    }
};
