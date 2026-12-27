#include <Arduino.h>
#include <SPI.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

// ---------- Mevcut bağlantılar ----------
constexpr uint8_t FAN_PIN   = 17;  // Röle IN2
constexpr uint8_t POMPA_PIN = 16;  // Röle IN1
constexpr uint8_t DHT_PIN   = 33;

// TFT: CS, DC/A0, MOSI/SDA, SCK, RESET
Adafruit_ST7735 tft(27, 26, 23, 18, 25);
DHT dht(DHT_PIN, DHT11);

// Röleler GND ile tetikleniyor.
constexpr uint8_t ROLE_AC    = LOW;
constexpr uint8_t ROLE_KAPAT = HIGH;

// ---------- Fan eşikleri ----------
constexpr float FAN_AC_ESIK    = 30.0;
constexpr float FAN_KAPAT_ESIK = 28.0;
constexpr unsigned long OKUMA_MS = 3000;

bool fanAcik = false;
unsigned long sonOkuma = 0;

void fanAyarla(bool ac) {
  fanAcik = ac;
  digitalWrite(FAN_PIN, ac ? ROLE_AC : ROLE_KAPAT);
}

void ekranHazirla() {
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);
  tft.setTextWrap(false);
  tft.fillScreen(ST77XX_BLACK);

  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(8, 8);
  tft.print("SERA PANEL");
  tft.drawFastHLine(8, 23, 112, ST77XX_CYAN);

  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(8, 34);
  tft.print("DHT11 bekleniyor");

  tft.setCursor(8, 126);
  tft.print("Ac >=30C / Dur <=28C");
  tft.setCursor(8, 145);
  tft.print("Pompa: KAPALI");
}

void ekranGuncelle(float sicaklik, float nem, bool gecerli) {
  // Yalnızca değişen alanı temizle.
  tft.fillRect(0, 29, 128, 91, ST77XX_BLACK);
  tft.setTextSize(1);

  if (gecerli) {
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(8, 32);
    tft.print("Hava sicakligi");

    tft.setTextSize(2);
    tft.setTextColor(ST77XX_CYAN);
    tft.setCursor(8, 48);
    tft.print(sicaklik, 1);
    tft.print(" C");

    tft.setTextSize(1);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(8, 78);
    tft.print("Hava nemi: %");
    tft.print(nem, 0);
  } else {
    tft.setTextColor(ST77XX_RED);
    tft.setCursor(8, 36);
    tft.print("DHT11 OKUNAMADI");
    tft.setCursor(8, 55);
    tft.print("Baglantiyi kontrol");
    tft.setCursor(8, 69);
    tft.print("et.");
  }

  tft.setTextSize(1);
  tft.setTextColor(fanAcik ? ST77XX_GREEN : ST77XX_WHITE);
  tft.setCursor(8, 101);
  tft.print("Fan komutu: ");
  tft.print(fanAcik ? "AC" : "DUR");
}

void setup() {
  // pinMode'dan once digitalWrite ESP32 3.x'te yok sayilir; gpio_set_level gerekir.
  // Çıkışları etkinleştirmeden önce kapalı seviyeyi hazırla.
  gpio_set_level((gpio_num_t)FAN_PIN, ROLE_KAPAT);
  gpio_set_level((gpio_num_t)POMPA_PIN, ROLE_KAPAT);

  pinMode(FAN_PIN, OUTPUT);
  pinMode(POMPA_PIN, OUTPUT);

  fanAyarla(false);

  Serial.begin(115200);
  dht.begin();
  ekranHazirla();

  Serial.println("Sera fan kontrolu basladi.");
  Serial.println("Fan: IN2 / GPIO17. Pompa: IN1 / GPIO16.");
  Serial.println("30 C'de AC, 28 C'de DUR.");
}

void loop() {
  // Pompa kalibrasyona kadar kapalı.
  digitalWrite(POMPA_PIN, ROLE_KAPAT);

  unsigned long simdi = millis();
  if (simdi - sonOkuma < OKUMA_MS) {
    return;
  }
  sonOkuma = simdi;

  float sicaklik = dht.readTemperature();
  float nem = dht.readHumidity();

  if (isnan(sicaklik) || isnan(nem)) {
    // Bu test için sensör hatasında fanı kapat.
    fanAyarla(false);
    ekranGuncelle(0, 0, false);
    Serial.println("DHT11 hatasi! Fan komutu: DUR. Pompa kapali.");
    return;
  }

  if (sicaklik >= FAN_AC_ESIK) {
    fanAyarla(true);
  } else if (sicaklik <= FAN_KAPAT_ESIK) {
    fanAyarla(false);
  }
  // İki eşik arasında durum değişmez.

  ekranGuncelle(sicaklik, nem, true);

  Serial.printf(
    "Sicaklik: %.1f C | Nem: %.1f %% | Fan komutu: %s\n",
    sicaklik,
    nem,
    fanAcik ? "AC" : "DUR"
  );
}