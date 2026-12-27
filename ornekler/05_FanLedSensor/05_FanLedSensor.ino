#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <DHT.h>
#include <BH1750.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <math.h>

// ---------- Pinler ----------
constexpr uint8_t FAN_PIN   = 17;  // IN2
constexpr uint8_t POMPA_PIN = 16;  // IN1
constexpr uint8_t LED_PIN   = 19;
constexpr uint8_t DHT_PIN   = 33;
constexpr uint8_t TOPRAK_NEM_PIN = 34;
constexpr uint8_t DS_PIN    = 32;

// TFT: CS, DC/A0, SDA/MOSI, SCK, RESET
// Yazılımsal SPI: GPIO19 TFT tarafından kullanılmaz.
Adafruit_ST7735 tft(27, 26, 23, 18, 25);

DHT dht(DHT_PIN, DHT11);
BH1750 isikSensoru;
OneWire oneWire(DS_PIN);
DallasTemperature toprakSensoru(&oneWire);

// ---------- Eşikler ----------
constexpr float FAN_AC_C = 30.0;
constexpr float FAN_KAPAT_C = 28.0;
constexpr float LED_AC_LUX = 100.0;
constexpr float LED_KAPAT_LUX = 150.0;

bool fanAcik = false;
bool ledAcik = false;
bool bhHazir = false;
bool dsBekliyor = false;

float havaSicaklik = NAN;
float havaNem = NAN;
float toprakSicaklik = NAN;
float lux = NAN;
int toprakHam = 0;

unsigned long sonDht = 0;
unsigned long sonIsik = 0;
unsigned long sonEkran = 0;
unsigned long sonDsIstek = 0;

void fanAyarla(bool ac) {
  fanAcik = ac;
  digitalWrite(FAN_PIN, ac ? LOW : HIGH);
}

void ledAyarla(bool ac) {
  ledAcik = ac;
  digitalWrite(LED_PIN, ac ? HIGH : LOW);
}

// ---------- TFT ----------
void ekranBaslat() {
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);
  tft.setTextWrap(false);

  // Açılışta bu üç renk görünmeli.
  tft.fillScreen(ST77XX_RED);
  delay(350);
  tft.fillScreen(ST77XX_GREEN);
  delay(350);
  tft.fillScreen(ST77XX_BLUE);
  delay(350);

  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(6, 7);
  tft.print("SERA PANEL");
  tft.drawFastHLine(6, 21, 116, ST77XX_CYAN);

  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(6, 35);
  tft.print("TFT BASLADI");
  tft.setCursor(6, 52);
  tft.print("Sensorler aciliyor");
}

void satir(int y, const char *yazi, uint16_t renk) {
  tft.fillRect(0, y, 128, 12, ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(renk);
  tft.setCursor(6, y);
  tft.print(yazi);
}

void ekranGuncelle() {
  char metin[40];

  if (isfinite(havaSicaklik)) {
    snprintf(metin, sizeof(metin),
             "Hava: %.1f C", havaSicaklik);
  } else {
    snprintf(metin, sizeof(metin), "Hava: OKUNAMADI");
  }
  satir(30, metin, ST77XX_WHITE);

  if (isfinite(havaNem)) {
    snprintf(metin, sizeof(metin),
             "Hava nem: %.0f%%", havaNem);
  } else {
    snprintf(metin, sizeof(metin), "Nem: OKUNAMADI");
  }
  satir(47, metin, ST77XX_WHITE);

  if (isfinite(toprakSicaklik)) {
    snprintf(metin, sizeof(metin),
             "Toprak: %.1f C", toprakSicaklik);
  } else {
    snprintf(metin, sizeof(metin), "Toprak: -- C");
  }
  satir(64, metin, ST77XX_WHITE);

  snprintf(metin, sizeof(metin),
           "Nem ham: %d", toprakHam);
  satir(81, metin, ST77XX_WHITE);

  if (isfinite(lux)) {
    snprintf(metin, sizeof(metin), "Isik: %.0f lx", lux);
  } else {
    snprintf(metin, sizeof(metin), "Isik: OKUNAMADI");
  }
  satir(98, metin, ST77XX_YELLOW);

  snprintf(metin, sizeof(metin),
           "Fan: %s", fanAcik ? "ACIK" : "KAPALI");
  satir(115, metin,
        fanAcik ? ST77XX_GREEN : ST77XX_WHITE);

  snprintf(metin, sizeof(metin),
           "LED: %s", ledAcik ? "ACIK" : "KAPALI");
  satir(132, metin,
        ledAcik ? ST77XX_YELLOW : ST77XX_WHITE);

  satir(148, "Pompa: KAPALI", ST77XX_WHITE);
}

void setup() {
  // pinMode'dan once digitalWrite ESP32 3.x'te yok sayilir; gpio_set_level gerekir.
  // Röleler aktif LOW; normal LED aktif HIGH.
  gpio_set_level((gpio_num_t)FAN_PIN, HIGH);
  gpio_set_level((gpio_num_t)POMPA_PIN, HIGH);
  gpio_set_level((gpio_num_t)LED_PIN, LOW);

  pinMode(FAN_PIN, OUTPUT);
  pinMode(POMPA_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(TOPRAK_NEM_PIN, INPUT);

  Serial.begin(115200);

  // Sensörlerden önce TFT testi.
  Serial.println("TFT baslatiliyor...");
  ekranBaslat();
  Serial.println("TFT baslatma komutlari gonderildi.");

  dht.begin();

  analogReadResolution(12);

  Wire.begin(21, 22);
  Wire.setClock(100000);
  Wire.setTimeOut(100);

  bhHazir = isikSensoru.begin(
    BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23, &Wire
  );

  if (!bhHazir) {
    Serial.println("BH1750 bulunamadi.");
  }

  toprakSensoru.begin();
  toprakSensoru.setResolution(12);
  toprakSensoru.setWaitForConversion(false);
  toprakSensoru.requestTemperatures();
  sonDsIstek = millis();
  dsBekliyor = true;

  // DHT11 için başlangıç beklemesi.
  sonDht = millis();
  sonIsik = millis();

  // Açılış mesajını temizle; değer alanını oluştur.
  tft.fillRect(0, 26, 128, 134, ST77XX_BLACK);
  ekranGuncelle();
}

void loop() {
  unsigned long simdi = millis();

  // Pompa otomatik sulama kalibrasyonuna kadar kapalı.
  digitalWrite(POMPA_PIN, HIGH);

  // ---------- DHT11 ve fan ----------
  if (simdi - sonDht >= 3000UL) {
    sonDht = simdi;

    havaSicaklik = dht.readTemperature();
    havaNem = dht.readHumidity();

    if (!isfinite(havaSicaklik)) {
      // Test davranışı: sıcaklık okunamazsa fanı kapat.
      fanAyarla(false);
    } else if (havaSicaklik >= FAN_AC_C) {
      fanAyarla(true);
    } else if (havaSicaklik <= FAN_KAPAT_C) {
      fanAyarla(false);
    }
  }

  // ---------- DS18B20 ----------
  if (dsBekliyor && simdi - sonDsIstek >= 800UL) {
    float olcum = toprakSensoru.getTempCByIndex(0);

    if (isfinite(olcum) &&
        olcum != DEVICE_DISCONNECTED_C &&
        olcum >= -55.0 && olcum <= 125.0) {
      toprakSicaklik = olcum;
    } else {
      toprakSicaklik = NAN;
    }

    dsBekliyor = false;
  }

  if (!dsBekliyor && simdi - sonDsIstek >= 3000UL) {
    toprakSensoru.requestTemperatures();
    sonDsIstek = simdi;
    dsBekliyor = true;
  }

  // ---------- BH1750 ve LED ----------
  if (simdi - sonIsik >= 1000UL) {
    sonIsik = simdi;

    if (bhHazir) {
      float olcum = isikSensoru.readLightLevel();

      if (isfinite(olcum) && olcum >= 0.0) {
        lux = olcum;

        if (lux < LED_AC_LUX) {
          ledAyarla(true);
        } else if (lux >= LED_KAPAT_LUX) {
          ledAyarla(false);
        }
      } else {
        lux = NAN;
        ledAyarla(false);
        bhHazir = false;
      }
    } else {
      lux = NAN;
      ledAyarla(false);
      bhHazir = isikSensoru.begin(
        BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23, &Wire
      );
    }
  }

  // ---------- Toprak nemi ve ekran ----------
  if (simdi - sonEkran >= 1000UL) {
    sonEkran = simdi;

    uint32_t toplam = 0;
    for (int i = 0; i < 8; i++) {
      toplam += analogRead(TOPRAK_NEM_PIN);
    }
    toprakHam = toplam / 8;

    ekranGuncelle();

    Serial.printf(
      "Hava: %.1f C | Nem: %.1f %% | Toprak: %.1f C | "
      "Ham: %d | Lux: %.1f | Fan: %s | LED: %s\n",
      havaSicaklik, havaNem, toprakSicaklik,
      toprakHam, lux,
      fanAcik ? "ACIK" : "KAPALI",
      ledAcik ? "ACIK" : "KAPALI"
    );
  }
}
