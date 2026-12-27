#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

constexpr int TFT_CS   = 27;
constexpr int TFT_DC   = 26;  // Ekrandaki A0
constexpr int TFT_RST  = 25;
constexpr int TFT_MOSI = 23;  // Ekrandaki SDA
constexpr int TFT_SCK  = 18;

// Pinleri açıkça belirlemek için yazılımsal SPI:
Adafruit_ST7735 tft(
  TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST
);

void setup() {
  Serial.begin(115200);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.setTextWrap(false);

  Serial.println("TFT test komutlari gonderiliyor.");
}

void loop() {
  tft.fillScreen(ST77XX_RED);
  delay(1000);

  tft.fillScreen(ST77XX_GREEN);
  delay(1000);

  tft.fillScreen(ST77XX_BLUE);
  delay(1000);

  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 20);
  tft.println("TFT TEST");
  tft.setCursor(10, 55);
  tft.println("ESP32");
  delay(3000);
}
