#include "PaydayCalculator.h"
#include <ArduinoJson.h>

// TODO: Make into a class

std::vector<Date> bankHolidays;

void fetchUkBankHolidays() {
  HTTPClient http;
  http.begin("https://www.gov.uk/bank-holidays.json");
  int httpCode = http.GET();

  if (httpCode == 200) {
    String payload = http.getString();
    JsonDocument doc;
    deserializeJson(doc, payload);

    bankHolidays.clear();
    for (JsonObject event : doc["england-and-wales"]["events"].as<JsonArray>()) {
      const char* dateStr = event["date"];
      
      Date d;
      sscanf(dateStr, "%d-%d-%d", &d.year, &d.month, &d.mday);
      d.month--; // convert to 0-indexed
      bankHolidays.push_back(d);
    }
    Serial.printf("Loaded %d UK bank holidays\n", bankHolidays.size());
  } else {
    Serial.printf("Failed to fetch UK Bank Holidays, HTTP code: %d\n", httpCode);
  }

  http.end();
}

bool isBankHoliday(const tm& day) {
    for (const Date& h : bankHolidays) {
        if (h.year == day.tm_year + 1900 &&
            h.month == day.tm_mon &&
            h.mday == day.tm_mday) return true;
    }
    return false;
}

static tm getLastWorkingDay(int y, int m) {
    tm t = {};
    
    t.tm_year = y - 1900;
    t.tm_mon  = m + 1; // next month, day 0 = last day of month m
    t.tm_mday = 0;
    t.tm_isdst = -1;
    
    mktime(&t);

    while (t.tm_wday == 0 || t.tm_wday == 6 || isBankHoliday(t)) {
        t.tm_mday--;
        mktime(&t);
    }

    return t;
}

int daysUntilPayday(tm today) {
    if (bankHolidays.empty()) {
        return -1;
    }

    today.tm_hour = 0; today.tm_min = 0; today.tm_sec = 0;
    today.tm_isdst = -1;
    time_t todayT = mktime(&today);

    int year = today.tm_year + 1900;
    int month = today.tm_mon;

    struct tm payDay  = getLastWorkingDay(year, month);
    time_t payDayT = mktime(&payDay);

    if (payDayT <= todayT) {
        month++;

        if (month > 11) {
          month = 0;
          year++;
        }

        payDay = getLastWorkingDay(year, month);
        payDayT = mktime(&payDay);
    }

    return (int)(difftime(payDayT, todayT) / 86400.0 + 0.5);
}