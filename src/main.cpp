#include <SPI.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <time.h>
#include <esp_sntp.h>
#include <HTTPClient.h>

#include <vector>

#include <GxEPD2_BW.h>
#include <GxEPD2_3C.h>

#include "fonts/RobotoMono_Medium6pt7b.h"
#include "fonts/RobotoMono_Medium9pt7b.h"
#include "fonts/RobotoMono_Medium18pt7b.h"
#include "fonts/RobotoMono_Medium36pt7b.h"

#include "BMESensor.h"
#include "PaydayCalculator.h"
#include "RssSource.h"
#include "IswSource.h"
#include "ThingSpeakLog.h"

#include "secrets.h"

constexpr int8_t pin_mosi = 11;
constexpr int8_t pin_miso = 13;
constexpr int8_t pin_clk = 12;

constexpr int8_t pin_epd_cs = 10;
constexpr int8_t pin_dc = 9;
constexpr int8_t pin_rst = 8;
constexpr int8_t pin_busy = 7;

constexpr int8_t pin_epd2_busy = 15;
constexpr int8_t pin_epd2_rst = 16;
constexpr int8_t pin_epd2_dc = 17;
constexpr int8_t pin_epd2_cs = 18;

constexpr int8_t pin_bme_cs = 6;

constexpr int32_t seaLevelPressure = 1014.2;

constexpr char ntpServer[] = "pool.ntp.org";
constexpr char timezone[] = "GMT0BST,M3.5.0/1,M10.5.0";

constexpr char mDNSName[] = "esp32s3-epaper";

GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT> display(GxEPD2_420c_GDEY042Z98(pin_epd_cs, pin_dc, pin_rst, pin_busy));

GxEPD2_BW<GxEPD2_370_GDEY037T03, GxEPD2_370_GDEY037T03::HEIGHT> display2(GxEPD2_370_GDEY037T03(pin_epd2_cs, pin_epd2_dc, pin_epd2_rst, pin_epd2_busy));

Adafruit_BME680 bme(pin_bme_cs);

TaskHandle_t backgroundTaskHandle = NULL;

std::vector<HeadlineSource*> headlineSources;

ThingSpeakLog thingSpeakLogger(secrets::thingspeak::writeApiKey);

void initHeadlineSources() {
    headlineSources.push_back(new RssSource(bbcNewsUrl, "BBC"));
    headlineSources.push_back(new IswSource());
    headlineSources.push_back(new RssSource(rusiRssUrl, "RUSI"));
    headlineSources.push_back(new RssSource(alJazeeraRssUrl, "Al Jazeera"));
    headlineSources.push_back(new RssSource(guardianRssUrl, "Guardian"));
    headlineSources.push_back(new RssSource(hackerNewsRssUrl, "Hacker News"));

}

void connectWiFi() {
  
  Serial.print("Connecting to WiFi");
  WiFi.begin(secrets::wifi::ssid, secrets::wifi::password);

  wl_status_t status;
  while ((status = WiFi.status()) != WL_CONNECTED) {
    switch (status) {
      case WL_NO_SSID_AVAIL:
        Serial.print(".");
        break;
      case WL_CONNECT_FAILED:
        Serial.print("!");

        Serial.println("Rebooting due to WiFi connection failure...");
        delay(1000);
        ESP.restart();
        break;
      case WL_CONNECTION_LOST:
        Serial.print("-");
        break;
      case WL_DISCONNECTED:
        Serial.print("x");
        break;
      default:
        Serial.print("?");
    }
  }

  Serial.println(" connected!");

  // Initialize mDNS
  if (! MDNS.begin(mDNSName)) {
      Serial.println("Error setting up mDNS responder!");
      while(1) {
          delay(1000);
      }
  }
}

void backgroundTask( void * parameter) {
  setupBmeSensor(bme);

  connectWiFi();

  configTzTime(timezone, ntpServer, ntpServer, ntpServer);

  tm timeNow;
  if (! getLocalTime(&timeNow)) {
      Serial.println("Failed to obtain time");
      return;
  }

  fetchUkBankHolidays();
  auto days = daysUntilPayday(timeNow);

  for (auto& source : headlineSources) {
    source->fetchHeadlines();

    if (source->headlines.size() > 0) {
      Serial.printf("Fetched %d headlines from %s\n", source->headlines.size(), typeid(*source).name());
    } else {
      Serial.printf("No headlines fetched from %s\n", typeid(*source).name());
    }
  }

  unsigned long lastSourceRefresh = millis();
  constexpr unsigned long sourceRefreshInterval = 60UL * 60UL * 1000UL; // 1 hour

  while(true) {
    bme.performReading();

    thingSpeakLogger.logData(bme.temperature, bme.pressure / 100.0, bme.humidity, bme.gas_resistance / 1000.0);

    if (millis() - lastSourceRefresh >= sourceRefreshInterval) {
      ESP.restart(); // Restart the ESP32 to refresh sources
    }

    delay(15000); // Wait for 15 seconds before the next reading
  }
}

void setup()
{
  Serial.begin(115200);

  Serial.println("Starting up...");

  initHeadlineSources();

  xTaskCreatePinnedToCore(
      backgroundTask, /* Function to implement the task */
      "BackgroundTask", /* Name of the task */
      10000,  /* Stack size in words */
      NULL,  /* Task input parameter */
      0,  /* Priority of the task */
      &backgroundTaskHandle,  /* Task handle. */
      0); /* Core where the task should run */

  // Configure SPI2 (FSPI) for ESP32-S3
  SPI.begin(pin_clk, pin_miso, pin_mosi, pin_epd_cs);

  display.init(115200, true, 50, false);
  display.setRotation(0);

  display2.init(115200, true, 50, false);
}

struct TextBounds {
    int16_t x, y;
    uint16_t w, h;
};

char _clockBuffer[16] {0};
TextBounds _clockBounds {0};

char _dateBuffer[30] {0};
TextBounds _dateBounds {0};

TextBounds _sourceNameBounds {0};

bool invert = false;

bool secondDisplayDrawn = false;

unsigned long lastDisplayUpdate = 0;
unsigned long lastDisplay2Update = 0;

void drawDisplay(HeadlineSource* source, std::vector<String> headlines, tm timeNow) {
  display.setFullWindow();
  display.firstPage();

  display.setFont(&RobotoMono_Medium36pt8b);
  display.setTextSize(1);
  display.getTextBounds(_clockBuffer, 0, 0, &_clockBounds.x, &_clockBounds.y, &_clockBounds.w, &_clockBounds.h);

  display.getTextBounds(source->getSourceName(), 0, 0, &_sourceNameBounds.x, &_sourceNameBounds.y, &_sourceNameBounds.w, &_sourceNameBounds.h);

  do {
    display.fillScreen(invert ? GxEPD_BLACK : GxEPD_WHITE);

    // Draw clock
    display.setFont(&RobotoMono_Medium36pt8b);
    display.setTextSize(1);
    display.setTextColor(invert ? GxEPD_WHITE : GxEPD_BLACK);
    display.setCursor(0, _clockBounds.h);
    display.print(_clockBuffer);

    // Draw date
    display.setFont(&RobotoMono_Medium9pt8b);
    display.setTextSize(1);
    display.setTextColor(invert ? GxEPD_WHITE : GxEPD_BLACK);
    
    display.println();
    display.drawFastHLine(0, display.getCursorY() + 6, display.width(), invert ? GxEPD_WHITE : GxEPD_BLACK);

    if (auto pday = daysUntilPayday(timeNow) != -1) {
      display.print(_dateBuffer);
      display.printf(". (£ in %d)", daysUntilPayday(timeNow));
    }

    display.println();

    // Draw sensor readings
    if (bme.pressure != 0) {
      display.setFont(&RobotoMono_Medium9pt8b);
      display.setTextSize(1);
      display.setTextColor(invert ? GxEPD_WHITE : GxEPD_BLACK);
      
      display.printf("%.1fC, %.1f%%, %.1f hPa, %.1f KOhms", bme.temperature, bme.humidity, bme.pressure / 100.0, bme.gas_resistance / 1000.0);
      display.drawFastHLine(0, display.getCursorY() + 6, display.width(), invert ? GxEPD_WHITE : GxEPD_BLACK);
      display.println();
    }

    display.setFont(&RobotoMono_Medium6pt8b);
    display.setTextSize(1);

    bool flip = false;

    for (auto headline : headlines) {
      if (headline.length() == 0) continue;

      display.setTextColor(flip ? GxEPD_RED : (invert ? GxEPD_WHITE : GxEPD_BLACK));
      display.print(headline);
      display.println();

      flip = !flip;
    }

    // Draw text right-of the clock
    display.setFont(&RobotoMono_Medium9pt8b);
    display.setTextSize(1);
    display.setCursor(_clockBounds.w + ((display.width() - _clockBounds.w) - _sourceNameBounds.w) / 2, _clockBounds.h);
    // Print cursor
    Serial.printf("Cursor: %d, %d\n", display.getCursorX(), display.getCursorY());
    display.print(source->getSourceName());
  } while (display.nextPage());

  lastDisplayUpdate = millis();
}

void loop() {
  tm timeNow { 0 };
  getLocalTime(&timeNow);

  strftime(_clockBuffer, sizeof(_clockBuffer), "%H:%M", &timeNow);
  strftime(_dateBuffer, sizeof(_dateBuffer), "%A, %d %B", &timeNow);

  // Get a random source to display headlines from
  auto sourceIndex = random(0, headlineSources.size());
  auto& source = headlineSources[sourceIndex];
  auto& headlines = source->headlines;


  if (millis() - lastDisplayUpdate >= 60000) { // Update display every 60 seconds
    drawDisplay(source, headlines, timeNow);
  }

  strftime(_clockBuffer, sizeof(_clockBuffer), "%H:%M:%S", &timeNow);

  TextBounds clockBounds2 {0};
  display2.setFont(&RobotoMono_Medium36pt8b);
  display2.setTextSize(1);

  display2.getTextBounds(_clockBuffer, 0, 0, &clockBounds2.x, &clockBounds2.y, &clockBounds2.w, &clockBounds2.h);

  if (! secondDisplayDrawn) {
    display2.setRotation(1);
    display2.setFullWindow();
    display2.firstPage();

    do {
      display2.fillScreen(invert ? GxEPD_BLACK : GxEPD_WHITE);
      display2.setFont(&RobotoMono_Medium36pt8b);
      display2.setTextSize(1);
      display2.setTextColor(invert ? GxEPD_WHITE : GxEPD_BLACK);

      display2.setCursor(0, clockBounds2.h);
      display2.print(_clockBuffer);

    } while (display2.nextPage());

    secondDisplayDrawn = true;
  }
  else if (millis() - lastDisplay2Update >= 10000) { // Update second display every 10 seconds
    
    display2.setPartialWindow(0, 0, clockBounds2.w, clockBounds2.h);

    display2.setFont(&RobotoMono_Medium36pt8b);
    display2.setTextSize(1);
    display2.setTextColor(invert ? GxEPD_WHITE : GxEPD_BLACK);

    display2.firstPage();

    do {
      display2.fillRect(0, 0, clockBounds2.w, clockBounds2.h, invert ? GxEPD_BLACK : GxEPD_WHITE);
      display2.setCursor(0, clockBounds2.h);
      display2.print(_clockBuffer);
    } while (display2.nextPage());

    lastDisplay2Update = millis();
  }

  //invert = ! invert;
}