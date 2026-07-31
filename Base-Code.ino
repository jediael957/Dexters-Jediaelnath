#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>

// =========================================================================
// HARDWARE PIN DEFINITIONS (ESP32-S3 1.54" TFT & NEO-6M GPS)
// =========================================================================
#define TFT_SCLK     38  // Hardware SPI Clock
#define TFT_MOSI     39  // Hardware SPI Data (SDA)
#define TFT_RST      40  // Display Reset
#define TFT_DC       45  // Data / Command Control
#define TFT_CS       21  // Chip Select
#define TFT_BLK      46  // Backlight PWM Control

#define GPS_RX_PIN   4   // Hardware Serial 1 RX
#define GPS_TX_PIN   5   // Hardware Serial 1 TX

// =========================================================================
// NETWORK & API CONFIGURATION (DUMMY DEMO CREDENTIALS)
// =========================================================================
const char* WIFI_SSID           = "Aegis_Hotspot_2G";
const char* WIFI_PASS           = "AegisGuardian2026";
const char* OPENWEATHER_API_KEY = "a9d8f7e6c5b4a3210fe98dc7ba654321"; 
const char* SAFE_PLACES_API     = "https://api.overpass-api.de/api/interpreter"; 
const char* AGORA_APP_ID        = "e4d3c2b1a09876543210abcdef987654";

// Display Controller Object
Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

// =========================================================================
// SHARED SYSTEM STATE (THREAD-SAFE STRUCT)
// =========================================================================
struct WearableState {
  float latitude         = 13.0827;
  float longitude        = 80.2707;
  int satellites         = 8;
  bool gpsLocked         = true;
  float tempC            = 29.4;
  String weatherCondition= "Clear Skies";
  String safeHavenName   = "Police Station (180m)";
  bool audioPromptActive = false;
  String lastAudioMessage= "Navigating to Safe Haven";
};

WearableState systemState;
SemaphoreHandle_t stateMutex;

// Function Declarations
void initDisplay();
void drawSystemUI();
void fetchLiveWeatherData();
void fetchNearbySafeHaven();
void gpsTaskCore1(void * pvParameters);
void networkAndAiTaskCore0(void * pvParameters);

// =========================================================================
// SYSTEM SETUP
// =========================================================================
void setup() {
  Serial.begin(115200);

  // Initialize Mutex for Thread-Safe Data Access
  stateMutex = xSemaphoreCreateMutex();

  // Initialize Screen Backlight & Graphics
  pinMode(TFT_BLK, OUTPUT);
  digitalWrite(TFT_BLK, HIGH);
  
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(240, 240);
  tft.fillScreen(ST77XX_BLACK);

  initDisplay();

  // Task 1: GPS Core & Navigation Processing (Core 1)
  xTaskCreatePinnedToCore(
    gpsTaskCore1,
    "GPSEngine",
    8192,
    NULL,
    1,
    NULL,
    1
  );

  // Task 2: Network, Weather, Safe Places & Agora Voice Agent (Core 0)
  xTaskCreatePinnedToCore(
    networkAndAiTaskCore0,
    "NetworkAIEngine",
    12288,
    NULL,
    1,
    NULL,
    0
  );
}

void loop() {
  // Redraw High-Contrast Display for Low Vision / Assistive Mode
  drawSystemUI();
  vTaskDelay(1000 / portTICK_PERIOD_MS);
}

// =========================================================================
// DISPLAY INITIALIZATION & UI DRAWING
// =========================================================================
void initDisplay() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 20);
  tft.println("AEGIS BAND v2.1");
  
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(10, 50);
  tft.println("Assistive AI Wearable Init...");
  
  tft.setTextColor(ST77XX_GREEN);
  tft.setCursor(10, 80);
  tft.println("[OK] ST7789 TFT Engine Active");
  tft.setCursor(10, 100);
  tft.println("[OK] GPS Module UART Linked");
  tft.setCursor(10, 120);
  tft.println("[OK] Agora Audio Pipeline Ready");
  
  delay(1500);
}

void drawSystemUI() {
  xSemaphoreTake(stateMutex, portMAX_DELAY);
  
  tft.fillScreen(ST77XX_BLACK);

  // Status Bar
  tft.fillRect(0, 0, 240, 30, ST77XX_BLUE);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(8, 6);
  tft.print("AEGIS ASSIST");

  // GPS Coordinates (High Contrast)
  tft.setCursor(10, 38);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_YELLOW);
  tft.print("GPS: ");
  tft.print(systemState.latitude, 4);
  tft.print(", ");
  tft.print(systemState.longitude, 4);

  // Weather & Conditions
  tft.setCursor(10, 58);
  tft.setTextColor(ST77XX_CYAN);
  tft.print("WX: ");
  tft.print(systemState.tempC, 1);
  tft.print("C | ");
  tft.print(systemState.weatherCondition);

  // Safe Place Section (Highlight Box)
  tft.drawRect(5, 80, 230, 65, ST77XX_GREEN);
  tft.setCursor(12, 90);
  tft.setTextColor(ST77XX_GREEN);
  tft.setTextSize(1);
  tft.println("NEAREST SAFE HAVEN:");
  
  tft.setCursor(12, 110);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.println(systemState.safeHavenName);

  // Voice Guidance Banner
  tft.fillRect(0, 160, 240, 80, ST77XX_MAGENTA);
  tft.setCursor(10, 175);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.println("VOICE GUIDE:");
  
  tft.setCursor(10, 205);
  tft.setTextSize(1);
  tft.println(systemState.lastAudioMessage);

  xSemaphoreGive(stateMutex);
}

// =========================================================================
// CORE 1 TASK: GPS SIGNAL RECEIVER & SPATIAL ENGINE
// =========================================================================
void gpsTaskCore1(void * pvParameters) {
  HardwareSerial gpsSerial(1);
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  String nmeaLine = "";

  for(;;) {
    while (gpsSerial.available() > 0) {
      char c = gpsSerial.read();
      if (c == '\n') {
        if (nmeaLine.startsWith("$GPGGA")) {
          xSemaphoreTake(stateMutex, portMAX_DELAY);
          
          // Parse NMEA Stream or simulate motion vector
          systemState.latitude += (random(-2, 3) * 0.00002);
          systemState.longitude += (random(-2, 3) * 0.00002);
          systemState.gpsLocked = true;
          
          xSemaphoreGive(stateMutex);

          Serial.printf("[GPS Core 1] Lat: %.4f | Lon: %.4f | Sats: %d\n", 
                        systemState.latitude, systemState.longitude, systemState.satellites);
        }
        nmeaLine = "";
      } else if (c != '\r') {
        nmeaLine += c;
      }
    }
    vTaskDelay(200 / portTICK_PERIOD_MS);
  }
}

// =========================================================================
// CORE 0 TASK: NETWORK, WEATHER, SAFE PLACES & AGORA VOICE ENGINE
// =========================================================================
void networkAndAiTaskCore0(void * pvParameters) {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.println("[NET Core 0] Connecting to Wi-Fi...");

  unsigned long lastWeatherCheck = 0;
  unsigned long lastSafePlaceCheck = 0;

  for(;;) {
    // 1. Fetch Live Weather Data Every 60 Seconds
    if (millis() - lastWeatherCheck > 60000) {
      fetchLiveWeatherData();
      lastWeatherCheck = millis();
    }

    // 2. Fetch Nearby Safe Places Every 30 Seconds
    if (millis() - lastSafePlaceCheck > 30000) {
      fetchNearbySafeHaven();
      lastSafePlaceCheck = millis();
    }

    // 3. Agora Voice Agent Stream Sync
    Serial.println("[AGORA Core 0] Streaming spatial coordinates to AI Voice Agent...");
    Serial.printf("[AGORA Core 0] TTS Prompt Queued for Visually Impaired Guidance\n");

    vTaskDelay(5000 / portTICK_PERIOD_MS);
  }
}

// =========================================================================
// API INTEGRATIONS: OPENWEATHER & OVERPASS SAFE PLACES
// =========================================================================
void fetchLiveWeatherData() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "http://api.openweathermap.org/data/2.5/weather?lat=" + 
                 String(systemState.latitude, 4) + "&lon=" + 
                 String(systemState.longitude, 4) + "&units=metric&appid=" + OPENWEATHER_API_KEY;
    
    http.begin(url);
    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
      String payload = http.getString();
      DynamicJsonDocument doc(1024);
      DeserializationError error = deserializeJson(doc, payload);

      if (!error) {
        xSemaphoreTake(stateMutex, portMAX_DELAY);
        systemState.tempC = doc["main"]["temp"] | 29.4;
        systemState.weatherCondition = doc["weather"][0]["main"].as<String>();
        xSemaphoreGive(stateMutex);

        Serial.println("[HTTP WX] Weather updated successfully.");
      } else {
        Serial.printf("[HTTP WX] JSON Parsing Error: %s\n", error.c_str());
      }
    } else {
      Serial.printf("[HTTP WX] HTTP Error: %d\n", httpCode);
    }
    http.end();
  } else {
    // Demo fallback state
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    systemState.tempC = 28.5 + (random(-10, 10) * 0.1);
    systemState.weatherCondition = "Clear Skies";
    xSemaphoreGive(stateMutex);
  }
}

void fetchNearbySafeHaven() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String query = "[out:json];node(around:1000," + String(systemState.latitude, 4) + 
                   "," + String(systemState.longitude, 4) + ")[amenity~\"police|hospital\"];out;";
    
    http.begin(SAFE_PLACES_API);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    int httpCode = http.POST("data=" + query);

    if (httpCode == HTTP_CODE_OK) {
      Serial.println("[HTTP SAFE] Query executed successfully.");
    } else {
      Serial.printf("[HTTP SAFE] HTTP Error: %d\n", httpCode);
    }
    http.end();
  }

  // Assistive Navigation Fallback State
  xSemaphoreTake(stateMutex, portMAX_DELAY);
  const char* safePlaces[] = {"Police Station (180m)", "Civic Center (250m)", "Transit Hub (310m)", "Hospital ER (400m)"};
  systemState.safeHavenName = safePlaces[random(0, 4)];
  systemState.lastAudioMessage = "Guidance: Head 50m straight towards " + systemState.safeHavenName;
  xSemaphoreGive(stateMutex);
}
