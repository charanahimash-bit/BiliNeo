#include <Wire.h>
#include <Adafruit_AS7341.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1 
#define SCREEN_ADDRESS 0x3C 

#define BLUE_LED_1_PIN  2
#define BLUE_LED_2_PIN  5
#define BLUE_LED_3_PIN  6
#define BLUE_LED_4_PIN  9
#define BLUE_LED_5_PIN  A0
#define BLUE_LED_6_PIN  A2

#define GREEN_LED_1_PIN 3
#define GREEN_LED_2_PIN 4
#define GREEN_LED_3_PIN 7
#define GREEN_LED_4_PIN 8
#define GREEN_LED_5_PIN A1
#define GREEN_LED_6_PIN A3

Adafruit_AS7341 as7341;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

uint32_t final_blue_reading = 0;
uint32_t final_green_reading = 0;
long finalfinal = 0;


void setup() {
  Serial.begin(115200);

  pinMode(BLUE_LED_1_PIN, OUTPUT); pinMode(BLUE_LED_2_PIN, OUTPUT);
  pinMode(BLUE_LED_3_PIN, OUTPUT); pinMode(BLUE_LED_4_PIN, OUTPUT);
  pinMode(BLUE_LED_5_PIN, OUTPUT); pinMode(BLUE_LED_6_PIN, OUTPUT);

  pinMode(GREEN_LED_1_PIN, OUTPUT); pinMode(GREEN_LED_2_PIN, OUTPUT);
  pinMode(GREEN_LED_3_PIN, OUTPUT); pinMode(GREEN_LED_4_PIN, OUTPUT);
  pinMode(GREEN_LED_5_PIN, OUTPUT); pinMode(GREEN_LED_6_PIN, OUTPUT);

  killAllLEDs(); 

  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); 
  }
  
  if (!as7341.begin()){
    display.clearDisplay(); display.setCursor(0, 10);
    display.println("AS7341 Error!"); display.display();
    while (1) { delay(10); }
  }

  as7341.setATIME(100);
  as7341.setASTEP(999);
  as7341.setGain(AS7341_GAIN_128X); 

  playSplashScreen();

  // ==========================================
  // STEP 1: Scan Blue
  // ==========================================
  showScanning("Blue");
  final_blue_reading = measureBlue(); 
  delay(500); 

  // ==========================================
  // STEP 2: Scan Green
  // ==========================================
  showScanning("Green");
  final_green_reading = measureGreen(); 

  // ==========================================
  // STEP 3: Show Lab Report
  // ==========================================
  finalfinal = (long)final_green_reading - (long)final_blue_reading;
  showResults(final_blue_reading, final_green_reading, finalfinal);
  
  Serial.println("=== Test Complete ===");
  Serial.print("Diff (Green - Blue): "); Serial.println(finalfinal);
}


void loop() {
  // The Arduino will reach this empty loop and do absolutely nothing forever.
  // The final math will remain permanently on the OLED screen!
}


// =================================================================
// SENSOR READINGS 
// =================================================================
uint32_t measureBlue() {
  digitalWrite(BLUE_LED_1_PIN, HIGH); digitalWrite(BLUE_LED_2_PIN, HIGH);
  digitalWrite(BLUE_LED_3_PIN, HIGH); digitalWrite(BLUE_LED_4_PIN, HIGH);
  digitalWrite(BLUE_LED_5_PIN, HIGH); digitalWrite(BLUE_LED_6_PIN, HIGH);

  uint32_t sum = 0; uint16_t count = 0;
  unsigned long start_time = millis();

  while (millis() - start_time < 5000) {
    if (as7341.readAllChannels()) {
      sum += (uint32_t)as7341.getChannel(AS7341_CHANNEL_445nm_F2) + (uint32_t)as7341.getChannel(AS7341_CHANNEL_480nm_F3);
      count++; 
    }
  }
  killAllLEDs();
  return (count > 0) ? (sum / count) : 0; 
}

uint32_t measureGreen() {
  digitalWrite(GREEN_LED_1_PIN, HIGH); digitalWrite(GREEN_LED_2_PIN, HIGH);
  digitalWrite(GREEN_LED_3_PIN, HIGH); digitalWrite(GREEN_LED_4_PIN, HIGH);
  digitalWrite(GREEN_LED_5_PIN, HIGH); digitalWrite(GREEN_LED_6_PIN, HIGH);

  uint32_t sum = 0; uint16_t count = 0;
  unsigned long start_time = millis();

  while (millis() - start_time < 5000) {
    if (as7341.readAllChannels()) {
      sum += (uint32_t)as7341.getChannel(AS7341_CHANNEL_515nm_F4) + (uint32_t)as7341.getChannel(AS7341_CHANNEL_555nm_F5);
      count++; 
    }
  }
  killAllLEDs();
  return (count > 0) ? (sum / count) : 0; 
}


// =================================================================
// SCREENS & HELPERS
// =================================================================
void showScanning(String colorName) {
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0); display.println("Status: Scanning...");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
  display.setCursor(18, 28); display.print("Emitting "); display.print(colorName); display.println("...");
  display.setCursor(28, 44); display.println("(Please Wait)");
  display.display();
}

void showResults(uint32_t b, uint32_t g, long diff) {
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0); display.println("=== SCAN COMPLETE ===");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
  display.setCursor(0, 16); display.print("Blue Avg:  "); display.println(b);
  display.setCursor(0, 28); display.print("Green Avg: "); display.println(g);
  display.drawLine(0, 40, 128, 40, SSD1306_WHITE);
  display.setCursor(0, 46); display.print("Diff: ");
  display.setTextSize(2); display.println(diff);
  display.display();
}

void playSplashScreen() {
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10); display.println("System Booting...");
  display.setCursor(0, 22); display.println("Initializing Scan");
  display.display(); 
  delay(2000);
}

void killAllLEDs() {
  digitalWrite(BLUE_LED_1_PIN, LOW); digitalWrite(BLUE_LED_2_PIN, LOW);
  digitalWrite(BLUE_LED_3_PIN, LOW); digitalWrite(BLUE_LED_4_PIN, LOW);
  digitalWrite(BLUE_LED_5_PIN, LOW); digitalWrite(BLUE_LED_6_PIN, LOW);
  digitalWrite(GREEN_LED_1_PIN, LOW); digitalWrite(GREEN_LED_2_PIN, LOW);
  digitalWrite(GREEN_LED_3_PIN, LOW); digitalWrite(GREEN_LED_4_PIN, LOW);
  digitalWrite(GREEN_LED_5_PIN, LOW); digitalWrite(GREEN_LED_6_PIN, LOW);
}
