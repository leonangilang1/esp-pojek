#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include "time.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);

// Pin I2C untuk ESP32-C3
#define I2C_SDA 8
#define I2C_SCL 9

// Parameter mata
const int eyeWidth = 40;
const int eyeHeight = 25;
const int eyeSpacing = 50;
const int eyeY = 32;
const int cornerRadius = 5;

// Variabel animasi
bool eyesOpen = true;
unsigned long lastBlinkTime = 0;
const int blinkInterval = 3000;
const int blinkDuration = 200;

// WiFi dan NTP
const char* ssid = "Infinix SMART 9";
const char* password = "Gilang123";
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600; // GMT+7 (WIB)
const int daylightOffset_sec = 0;

// Variabel waktu
struct tm timeinfo;
unsigned long lastTimeUpdate = 0;
const long timeUpdateInterval = 3600000; // Update waktu setiap 1 jam

void setup() {
  Serial.begin(115200);
  
  // Inisialisasi I2C
  Wire.begin(I2C_SDA, I2C_SCL);
  
  // Inisialisasi OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 allocation failed");
    while(1);
  }
  
  display.clearDisplay();
  display.display();
  
  // Koneksi WiFi
  connectToWiFi();
  
  // Konfigurasi waktu
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  getLocalTime(&timeinfo);
}

void loop() {
  // Update waktu dari NTP secara berkala
  if (millis() - lastTimeUpdate > timeUpdateInterval) {
    if(WiFi.status() == WL_CONNECTED) {
      getLocalTime(&timeinfo);
      lastTimeUpdate = millis();
    }
  }
  
  // Animasi berkedip
  if (millis() - lastBlinkTime > blinkInterval) {
    eyesOpen = false;
    drawDisplay();
    delay(blinkDuration);
    eyesOpen = true;
    lastBlinkTime = millis();
  }
  
  drawDisplay();
  delay(100);
}

void connectToWiFi() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Connecting to WiFi");
  display.display();
  
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi connected!");
    display.print("IP: ");
    display.println(WiFi.localIP());
    display.display();
    delay(2000);
  } else {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi failed!");
    display.display();
    delay(2000);
  }
}

void drawDisplay() {
  display.clearDisplay();
  
  // Dapatkan waktu terkini
  if(!getLocalTime(&timeinfo)){
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("Failed to get time");
    display.display();
    return;
  }
  
  // Tampilkan tanggal di kiri atas (format: DD/MM)
  char dateStr[6];
  strftime(dateStr, sizeof(dateStr), "%d/%m", &timeinfo);
  
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 2); // Posisi kiri atas
  display.print(dateStr);
  
  // Tampilkan jam di kanan atas (format: HH:MM)
  char timeStr[6];
  strftime(timeStr, sizeof(timeStr), "%H:%M", &timeinfo);
  
  // Hitung lebar teks jam untuk posisi kanan
  int16_t x, y;
  uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x, &y, &w, &h);
  display.setCursor(SCREEN_WIDTH - w - 2, 2); // Posisi kanan atas
  display.print(timeStr);
  
  // Gambar status WiFi kecil di antara tanggal dan jam
  display.setCursor(SCREEN_WIDTH/2 - 3, 2);
  display.print(WiFi.status() == WL_CONNECTED ? "●" : "X");
  
  // Gambar mata
  if (eyesOpen) {
    // Mata terbuka
    display.drawRoundRect(SCREEN_WIDTH/2 - eyeSpacing/2 - eyeWidth/2, eyeY - eyeHeight/2, 
                        eyeWidth, eyeHeight, cornerRadius, SSD1306_WHITE);
    display.drawRoundRect(SCREEN_WIDTH/2 + eyeSpacing/2 - eyeWidth/2, eyeY - eyeHeight/2, 
                        eyeWidth, eyeHeight, cornerRadius, SSD1306_WHITE);
    
    // Pupil
    display.fillCircle(SCREEN_WIDTH/2 - eyeSpacing/2, eyeY, 10, SSD1306_WHITE);
    display.fillCircle(SCREEN_WIDTH/2 + eyeSpacing/2, eyeY, 10, SSD1306_WHITE);
  } else {
    // Mata tertutup
    display.drawLine(SCREEN_WIDTH/2 - eyeSpacing/2 - eyeWidth/2, eyeY, 
                   SCREEN_WIDTH/2 - eyeSpacing/2 + eyeWidth/2, eyeY, SSD1306_WHITE);
    display.drawLine(SCREEN_WIDTH/2 + eyeSpacing/2 - eyeWidth/2, eyeY, 
                   SCREEN_WIDTH/2 + eyeSpacing/2 + eyeWidth/2, eyeY, SSD1306_WHITE);
    
    // Lengkungan kecil
    display.drawCircle(SCREEN_WIDTH/2 - eyeSpacing/2, eyeY + 2, 2, SSD1306_WHITE);
    display.drawCircle(SCREEN_WIDTH/2 + eyeSpacing/2, eyeY + 2, 2, SSD1306_WHITE);
  }
  
  display.display();
}