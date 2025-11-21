#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include "time.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);

// Pin Configuration
#define I2C_SDA 8
#define I2C_SCL 9
#define BUTTON_A 3
#define BUTTON_B 4

// Eye Animation Parameters
const int eyeWidth = 40;
const int eyeHeight = 25;
const int eyeSpacing = 50;
const int eyeY = 32;
const int cornerRadius = 5;

// Animation States
enum BlinkState { OPEN, CLOSING, CLOSED, OPENING };
enum EyeExpression { NEUTRAL, LOOK_LEFT, LOOK_RIGHT, BORED, SLEEPY, EXCITED };
BlinkState blinkState = OPEN;
EyeExpression currentExpression = NEUTRAL;
EyeExpression previousExpression = NEUTRAL;

unsigned long lastBlinkTime = 0;
unsigned long blinkStartTime = 0;
const int minBlinkInterval = 2000;
const int maxBlinkInterval = 6000;
const int blinkDuration = 150;
float blinkProgress = 0.0;
unsigned long nextBlinkTime = 0;

// Expression Timing
unsigned long lastExpressionChange = 0;
unsigned long lastMovementTime = 0;
const long boredTimeout = 600000; // 10 minutes
const long expressionDuration = 9000; // 9 seconds for random glances
const long sleepyTimeStart = 22 * 3600; // 10 PM in seconds
const long sleepyTimeEnd = 6 * 3600; // 6 AM in seconds

// Menu System
enum AppMode { FACE_MODE, MENU_MODE, TIME_SET_MODE, BRIGHTNESS_MODE, ABOUT_MODE };
AppMode currentMode = FACE_MODE;

// Menu Navigation
int menuSelection = 0;
int menuFirstVisible = 0;
const char* menuItems[] = {
  "Set Waktu", 
  "Kecerahan Layar",
  "Tentang",
  "Kembali"
};
const int menuItemCount = 4;
const int maxVisibleItems = 3;
const int holdDuration = 1000; // 1 second for hold action

// WiFi and Time
const char* ssid = "Infinix SMART 9";
const char* password = "Gilang123";
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600; // GMT+7 (WIB)
const int daylightOffset_sec = 0;
struct tm timeinfo;
unsigned long lastTimeUpdate = 0;
const long timeUpdateInterval = 3600000;

// Button Handling
unsigned long buttonAPressTime = 0;
unsigned long buttonBPressTime = 0;
bool buttonAPressed = false;
bool buttonBPressed = false;

// Time Setting Variables
int tempHours = 0;
int tempMinutes = 0;
int timeSetStage = 0; // 0=hour, 1=minute

// Brightness Setting
int oledBrightness = 128; // Default brightness (0-255)

void setup() {
  Serial.begin(115200);
  
  // Initialize I2C and OLED
  Wire.begin(I2C_SDA, I2C_SCL);
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    while(1);
  }
  display.setRotation(0);
  display.setTextColor(SSD1306_WHITE);
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(oledBrightness);
  
  // Initialize buttons
  pinMode(BUTTON_A, INPUT_PULLUP);
  pinMode(BUTTON_B, INPUT_PULLUP);
  
  // Connect to WiFi and sync time
  connectToWiFi();
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  
  // Initial display
  display.clearDisplay();
  display.display();
  
  // Random seed for animations
  randomSeed(analogRead(0));
  nextBlinkTime = millis() + random(minBlinkInterval, maxBlinkInterval);
  lastExpressionChange = millis();
  lastMovementTime = millis();
}

void loop() {
  unsigned long currentTime = millis();
  
  // Handle button inputs
  handleButtons(currentTime);
  
  // Update expressions only in face mode
  if(currentMode == FACE_MODE) {
    updateEyeExpressions(currentTime);
  }
  
  // Main state machine
  switch(currentMode) {
    case FACE_MODE:
      updateFaceMode(currentTime);
      break;
      
    case MENU_MODE:
      drawMenuDisplay();
      break;
      
    case TIME_SET_MODE:
      handleTimeSetting(currentTime);
      break;
      
    case BRIGHTNESS_MODE:
      handleBrightnessSetting(currentTime);
      break;
      
    case ABOUT_MODE:
      drawAboutDisplay(currentTime);
      break;
  }
  
  delay(16); // ~60fps
}

void updateEyeExpressions(unsigned long currentTime) {
  // Get current time in seconds since midnight
  struct tm timeinfo;
  if(getLocalTime(&timeinfo)) {
    long currentSeconds = timeinfo.tm_hour * 3600 + timeinfo.tm_min * 60 + timeinfo.tm_sec;
    
    // Check for sleepy time (10 PM to 6 AM)
    if((currentSeconds >= sleepyTimeStart || currentSeconds < sleepyTimeEnd) && currentExpression != SLEEPY) {
      setExpression(SLEEPY);
      return;
    }
    else if(currentSeconds < sleepyTimeStart && currentSeconds >= sleepyTimeEnd && currentExpression == SLEEPY) {
      setExpression(NEUTRAL);
    }
  }
  
  // Check for bored state (no movement for 10 minutes)
  if(currentTime - lastMovementTime > boredTimeout && currentExpression != BORED) {
    setExpression(BORED);
    return;
  }
  
  // Random glances when neutral
  if(currentExpression == NEUTRAL && currentTime - lastExpressionChange > expressionDuration) {
    int r = random(100);
    if(r < 3) { // 3% chance for random glance
      if(random(2) == 0) {
        setExpression(LOOK_LEFT);
      } else {
        setExpression(LOOK_RIGHT);
      }
      return;
    }
  }
  
  // Return to neutral after random glances
  if((currentExpression == LOOK_LEFT || currentExpression == LOOK_RIGHT) && 
     currentTime - lastExpressionChange > expressionDuration/2) {
    setExpression(NEUTRAL);
  }
}

void setExpression(EyeExpression newExpression) {
  if(currentExpression != newExpression) {
    previousExpression = currentExpression;
    currentExpression = newExpression;
    lastExpressionChange = millis();
  }
}

void connectToWiFi() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("Connecting to WiFi..."));
  display.display();
  
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    display.print(F("."));
    display.display();
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println(F("WiFi Connected!"));
    display.print(F("IP: "));
    display.println(WiFi.localIP());
    display.display();
    delay(2000);
  } else {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println(F("WiFi Failed!"));
    display.display();
    delay(2000);
  }
}

void updateFaceMode(unsigned long currentTime) {
  // Update time periodically
  if (currentTime - lastTimeUpdate > timeUpdateInterval && WiFi.status() == WL_CONNECTED) {
    getLocalTime(&timeinfo);
    lastTimeUpdate = currentTime;
  }
  
  // Handle blinking animation
  updateBlink(currentTime);
  
  // Draw face display
  drawFaceDisplay();
}

void updateBlink(unsigned long currentTime) {
  switch(blinkState) {
    case OPEN:
      if (currentTime > nextBlinkTime) {
        blinkState = CLOSING;
        blinkStartTime = currentTime;
      }
      break;
      
    case CLOSING:
      blinkProgress = (float)(currentTime - blinkStartTime) / (blinkDuration / 2);
      if (blinkProgress >= 1.0) {
        blinkState = CLOSED;
        blinkStartTime = currentTime;
      }
      break;
      
    case CLOSED:
      if (currentTime - blinkStartTime > 20) {
        blinkState = OPENING;
        blinkStartTime = currentTime;
      }
      break;
      
    case OPENING:
      blinkProgress = 1.0 - ((float)(currentTime - blinkStartTime) / (blinkDuration / 2));
      if (blinkProgress <= 0.0) {
        blinkState = OPEN;
        lastBlinkTime = currentTime;
        nextBlinkTime = currentTime + random(minBlinkInterval, maxBlinkInterval);
      }
      break;
  }
}

void drawFaceDisplay() {
  display.clearDisplay();
  
  // Display date and time
  if(!getLocalTime(&timeinfo)) {
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println(F("Failed to get time"));
    display.display();
    return;
  }
  
  char dateStr[6];
  strftime(dateStr, sizeof(dateStr), "%d/%m", &timeinfo);
  display.setTextSize(1);
  display.setCursor(2, 2);
  display.print(dateStr);
  
  char timeStr[6];
  strftime(timeStr, sizeof(timeStr), "%H:%M", &timeinfo);
  int16_t x, y;
  uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x, &y, &w, &h);
  display.setCursor(SCREEN_WIDTH - w - 2, 2);
  display.print(timeStr);
  
  // WiFi indicator
  display.setCursor(SCREEN_WIDTH/2 - 3, 2);
  display.print(WiFi.status() == WL_CONNECTED ? F("●") : F("X"));
  
  // Draw eyes with current expression
  drawEyes();
  
  display.display();
}

void drawEyes() {
  int currentEyeHeight = eyeHeight * (1.0 - blinkProgress);
  int currentPupilSize = 10 * (1.0 - blinkProgress);
  currentPupilSize = max(currentPupilSize, 2);
  
  // Eye positions for different expressions
  int leftPupilX = SCREEN_WIDTH/2 - eyeSpacing/2;
  int rightPupilX = SCREEN_WIDTH/2 + eyeSpacing/2;
  int pupilY = eyeY;
  
  // Adjust pupil positions based on expression
  switch(currentExpression) {
    case LOOK_LEFT:
      leftPupilX -= 8;
      rightPupilX -= 8;
      break;
    case LOOK_RIGHT:
      leftPupilX += 8;
      rightPupilX += 8;
      break;
    case BORED:
      currentEyeHeight = eyeHeight * 0.7; // Half-closed eyes
      pupilY += 2; // Look slightly downward
      break;
    case SLEEPY:
      currentEyeHeight = eyeHeight * 0.3; // Mostly closed
      break;
    case EXCITED:
      currentEyeHeight = eyeHeight * 1.1; // Slightly wider
      currentPupilSize *= 0.8; // Smaller pupils
      break;
    case NEUTRAL:
    default:
      // Default positions
      break;
  }
  
  if (blinkState != CLOSED) {
    // Draw eye outlines
    display.drawRoundRect(SCREEN_WIDTH/2 - eyeSpacing/2 - eyeWidth/2, 
                        eyeY - currentEyeHeight/2, 
                        eyeWidth, 
                        currentEyeHeight, 
                        cornerRadius * (1.0 - blinkProgress * 0.5), 
                        SSD1306_WHITE);
    display.drawRoundRect(SCREEN_WIDTH/2 + eyeSpacing/2 - eyeWidth/2, 
                        eyeY - currentEyeHeight/2, 
                        eyeWidth, 
                        currentEyeHeight, 
                        cornerRadius * (1.0 - blinkProgress * 0.5), 
                        SSD1306_WHITE);
    
    // Draw pupils
    if(currentExpression == SLEEPY) {
      // Draw sleepy eyes (straight lines)
      display.drawLine(leftPupilX - 5, pupilY, leftPupilX + 5, pupilY, SSD1306_WHITE);
      display.drawLine(rightPupilX - 5, pupilY, rightPupilX + 5, pupilY, SSD1306_WHITE);
    } else {
      // Normal pupils
      display.fillCircle(leftPupilX, pupilY, currentPupilSize, SSD1306_WHITE);
      display.fillCircle(rightPupilX, pupilY, currentPupilSize, SSD1306_WHITE);
      
      // Add extra effects for excited expression
      if(currentExpression == EXCITED) {
        display.drawRoundRect(SCREEN_WIDTH/2 - eyeSpacing/2 - eyeWidth/2 - 2, 
                            eyeY - currentEyeHeight/2 - 2, 
                            eyeWidth + 4, 
                            currentEyeHeight + 4, 
                            cornerRadius + 2, 
                            SSD1306_WHITE);
        display.drawRoundRect(SCREEN_WIDTH/2 + eyeSpacing/2 - eyeWidth/2 - 2, 
                            eyeY - currentEyeHeight/2 - 2, 
                            eyeWidth + 4, 
                            currentEyeHeight + 4, 
                            cornerRadius + 2, 
                            SSD1306_WHITE);
      }
    }
  } else {
    // Closed eyes
    display.drawLine(SCREEN_WIDTH/2 - eyeSpacing/2 - eyeWidth/2, eyeY, 
                   SCREEN_WIDTH/2 - eyeSpacing/2 + eyeWidth/2, eyeY, SSD1306_WHITE);
    display.drawLine(SCREEN_WIDTH/2 + eyeSpacing/2 - eyeWidth/2, eyeY, 
                   SCREEN_WIDTH/2 + eyeSpacing/2 + eyeWidth/2, eyeY, SSD1306_WHITE);
  }
}

void handleButtons(unsigned long currentTime) {
  // Button A - Up/Select
  if (digitalRead(BUTTON_A) == LOW && !buttonAPressed) {
    buttonAPressTime = currentTime;
    buttonAPressed = true;
    lastMovementTime = currentTime; // Reset bored timer
    
    // Quick excited look when interacting
    if(currentMode == FACE_MODE) {
      setExpression(EXCITED);
    }
  }
  
  if (digitalRead(BUTTON_A) == HIGH && buttonAPressed) {
    buttonAPressed = false;
    unsigned long pressDuration = currentTime - buttonAPressTime;
    
    if (pressDuration < holdDuration) { // Short press
      if (currentMode == MENU_MODE) {
        menuSelection = (menuSelection - 1 + menuItemCount) % menuItemCount;
        if (menuSelection < menuFirstVisible) {
          menuFirstVisible = menuSelection;
        }
      }
      else if (currentMode == TIME_SET_MODE) {
        if (timeSetStage == 0) tempHours = (tempHours + 1) % 24;
        else tempMinutes = (tempMinutes + 1) % 60;
      }
      else if (currentMode == BRIGHTNESS_MODE) {
        oledBrightness = min(oledBrightness + 16, 255);
        display.ssd1306_command(SSD1306_SETCONTRAST);
        display.ssd1306_command(oledBrightness);
      }
    } 
    else { // Long press (hold)
      if (currentMode == FACE_MODE) {
        currentMode = MENU_MODE;
        menuSelection = 0;
        menuFirstVisible = 0;
      }
      else if (currentMode == MENU_MODE) {
        handleMenuSelection();
      }
      else if (currentMode == TIME_SET_MODE) {
        if (timeSetStage == 0) timeSetStage = 1;
        else {
          // Save time setting
          struct tm tm;
          tm.tm_hour = tempHours;
          tm.tm_min = tempMinutes;
          tm.tm_sec = 0;
          time_t t = mktime(&tm);
          struct timeval now = { .tv_sec = t };
          settimeofday(&now, NULL);
          
          currentMode = MENU_MODE;
        }
      }
      else if (currentMode == BRIGHTNESS_MODE) {
        currentMode = MENU_MODE;
      }
      else if (currentMode == ABOUT_MODE) {
        currentMode = MENU_MODE;
      }
    }
  }
  
  // Button B - Down/Back
  if (digitalRead(BUTTON_B) == LOW && !buttonBPressed) {
    buttonBPressTime = currentTime;
    buttonBPressed = true;
    lastMovementTime = currentTime; // Reset bored timer
  }
  
  if (digitalRead(BUTTON_B) == HIGH && buttonBPressed) {
    buttonBPressed = false;
    unsigned long pressDuration = currentTime - buttonBPressTime;
    
    if (pressDuration < holdDuration) { // Short press
      if (currentMode == MENU_MODE) {
        menuSelection = (menuSelection + 1) % menuItemCount;
        if (menuSelection >= menuFirstVisible + maxVisibleItems) {
          menuFirstVisible = menuSelection - maxVisibleItems + 1;
        }
      }
      else if (currentMode == TIME_SET_MODE) {
        if (timeSetStage == 0) tempHours = (tempHours - 1 + 24) % 24;
        else tempMinutes = (tempMinutes - 1 + 60) % 60;
      }
      else if (currentMode == BRIGHTNESS_MODE) {
        oledBrightness = max(oledBrightness - 16, 0);
        display.ssd1306_command(SSD1306_SETCONTRAST);
        display.ssd1306_command(oledBrightness);
      }
    } 
    else { // Long press (hold)
      if (currentMode != FACE_MODE) {
        currentMode = (currentMode == MENU_MODE) ? FACE_MODE : MENU_MODE;
      }
    }
  }
}

void handleMenuSelection() {
  switch(menuSelection) {
    case 0: // Set Time
      currentMode = TIME_SET_MODE;
      timeSetStage = 0;
      getLocalTime(&timeinfo);
      tempHours = timeinfo.tm_hour;
      tempMinutes = timeinfo.tm_min;
      break;
      
    case 1: // Brightness
      currentMode = BRIGHTNESS_MODE;
      break;
      
    case 2: // About
      currentMode = ABOUT_MODE;
      break;
      
    case 3: // Back
      currentMode = FACE_MODE;
      break;
  }
}

void drawMenuDisplay() {
  display.clearDisplay();
  
  // Title
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("Menu Utama:"));
  
  // Scroll indicator
  drawScrollIndicator();
  
  // Menu items
  for (int i = 0; i < maxVisibleItems; i++) {
    int itemIndex = menuFirstVisible + i;
    if (itemIndex >= menuItemCount) break;
    
    display.setCursor(10, 15 + i * 12);
    if (itemIndex == menuSelection) {
      display.print(F("> "));
    } else {
      display.print(F("  "));
    }
    display.println(menuItems[itemIndex]);
  }
  
  // Instructions
  display.setCursor(0, SCREEN_HEIGHT - 10);
  display.println(F("A:Atas/Pilih  B:Bawah"));
  
  display.display();
}

void drawScrollIndicator() {
  int scrollBarHeight = 30;
  int scrollBarWidth = 3;
  int scrollBarX = SCREEN_WIDTH - scrollBarWidth - 2;
  int scrollBarY = 12;
  
  display.drawRect(scrollBarX, scrollBarY, scrollBarWidth, scrollBarHeight, SSD1306_WHITE);
  
  float scrollRatio = (float)menuFirstVisible / (menuItemCount - maxVisibleItems);
  int thumbPosition = scrollBarY + (scrollRatio * (scrollBarHeight - 8));
  
  display.fillRect(scrollBarX, thumbPosition, scrollBarWidth, 8, SSD1306_WHITE);
}

void handleTimeSetting(unsigned long currentTime) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("Set Waktu:"));
  
  display.setCursor(10, 20);
  display.print(F("Jam: "));
  if (timeSetStage == 0) display.print(F(">"));
  else display.print(F(" "));
  display.println(tempHours);
  
  display.setCursor(10, 35);
  display.print(F("Menit: "));
  if (timeSetStage == 1) display.print(F(">"));
  else display.print(F(" "));
  display.println(tempMinutes);
  
  display.setCursor(0, SCREEN_HEIGHT - 10);
  display.println(F("A:Ubah  B:Simpan"));
  
  display.display();
}

void handleBrightnessSetting(unsigned long currentTime) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("Kecerahan Layar:"));
  
  // Brightness bar
  int barWidth = map(oledBrightness, 0, 255, 0, SCREEN_WIDTH-20);
  display.drawRect(10, 20, SCREEN_WIDTH-20, 10, SSD1306_WHITE);
  display.fillRect(10, 20, barWidth, 10, SSD1306_WHITE);
  
  display.setCursor(10, 35);
  display.print(F("Nilai: "));
  display.println(oledBrightness);
  
  display.setCursor(0, SCREEN_HEIGHT - 10);
  display.println(F("A:+16  B:Simpan"));
  
  display.display();
}

void drawAboutDisplay(unsigned long currentTime) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("Tentang Aplikasi:"));
  
  display.setCursor(10, 15);
  display.println(F("ESP32-C3 OLED"));
  display.setCursor(10, 27);
  display.println(F("Dengan Animasi Mata"));
  display.setCursor(10, 39);
  display.println(F("Versi 1.0"));
  
  display.setCursor(0, SCREEN_HEIGHT - 10);
  display.println(F("Tekan A untuk kembali"));
  
  display.display();
}