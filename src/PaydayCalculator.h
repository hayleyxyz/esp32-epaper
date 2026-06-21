#pragma once

#include <HTTPClient.h>
#include <ctime>
#include <vector>

struct Date {
    int year;
    int month;
    int mday;
};

void fetchUkBankHolidays();
int daysUntilPayday(tm today);
