/*
  SERA PANELI - ESP32 DEVKIT V1 (30 pin)

  Dort sensoru okur, degerleri TFT ekranda ve web panelinde gosterir.
  Secilen bitkiye gore fani calistirir ve toprak kuruyunca sular; LED'i
  isiga gore yakar. Hepsi web panelinden elle de kontrol edilebilir.
  Bitki ayarlari bitkiler.h, sulama kurallari sulama.h dosyasindadir.

  Kutuphaneler: BH1750, OneWire, DallasTemperature, DHT sensor library,
  Adafruit GFX Library, Adafruit ST7735 and ST7789 Library.
  Kart: ESP32 Dev Module   Yukleme hizi: 115200
*/
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <BH1750.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <math.h>
#include "panel_html.h"
#include "bitkiler.h"
#include "sulama.h"

// Wi-Fi bilgileri secrets.h dosyasindadir; bu dosya GitHub'a yuklenmez.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "secrets.h yok: secrets.example.h dosyasini secrets.h adiyla kopyalayip Wi-Fi bilgilerini yazin."
#endif

// ==================== PINLER ====================
constexpr uint8_t PIN_POMPA    = 16;  // kartta RX2 -> role IN1
constexpr uint8_t PIN_FAN      = 17;  // kartta TX2 -> role IN2
constexpr uint8_t PIN_LED      = 19;  // 330 ohm -> LED uzun bacak
constexpr uint8_t PIN_DS18B20  = 32;
constexpr uint8_t PIN_DHT      = 33;
constexpr uint8_t PIN_TOPRAK   = 34;
constexpr uint8_t PIN_SDA      = 21;  // BH1750
constexpr uint8_t PIN_SCL      = 22;  // BH1750
constexpr uint8_t PIN_TFT_CS   = 27;
constexpr uint8_t PIN_TFT_DC   = 26;  // ekranda A0
constexpr uint8_t PIN_TFT_RST  = 25;
constexpr uint8_t PIN_TFT_MOSI = 23;  // ekranda SDA
constexpr uint8_t PIN_TFT_SCK  = 18;

// Role LOW ile acilir.
constexpr uint8_t ROLE_ACIK   = LOW;
constexpr uint8_t ROLE_KAPALI = HIGH;

// ==================== AYARLAR ====================
constexpr float LED_AC_LUX    = 100.0;  // bundan karanlikta LED yanar
constexpr float LED_KAPAT_LUX = 150.0;  // bu isikta LED soner

constexpr uint32_t OKUMA_MS        = 3000;   // sicaklik, nem, toprak
constexpr uint32_t ISIK_MS         = 1000;
constexpr uint32_t DS_BEKLEME_MS   = 800;    // DS18B20 olcum suresi
constexpr uint32_t ESKI_VERI_MS    = 15000;  // bu kadar okunamazsa "yok" say
constexpr uint32_t WIFI_TEKRAR_MS  = 30000;
constexpr uint32_t KAMERA_KAYIP_MS = 70000;  // bu kadar ses gelmezse "bagli degil"

// ==================== NESNELER ====================
OneWire oneWire(PIN_DS18B20);
DallasTemperature toprakSensoru(&oneWire);
DHT dht(PIN_DHT, DHT11);
BH1750 isikSensoru;
Adafruit_ST7735 tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_MOSI, PIN_TFT_SCK, PIN_TFT_RST);
WebServer server(80);
Sulama sulama;
Preferences kayit;

// ==================== DURUM ====================
enum Mod : uint8_t { OTOMATIK, ELLE_ACIK, ELLE_KAPALI };

Bitki   bitki = BITKILER[0];  // secili bitkinin ayarlari
uint8_t bitkiNo = 0;

Mod  fanMod = OTOMATIK, ledMod = OTOMATIK;
bool fanAcik = false,   ledAcik = false;

float havaC = NAN, havaNem = NAN, toprakC = NAN, lux = NAN;
int   toprakHam = -1;

bool     isikHazir = false, dsOlcuyor = false, olcumVar = false;
uint32_t sonOkuma = 0, sonIsik = 0, sonOlcum = 0, sonDhtTamam = 0;
uint32_t sonAgKontrol = 0, sonWifiDeneme = 0;
bool     agBildirildi = false;

// ESP32-CAM 20 saniyede bir kendini tanitir (POST /api/kamera).
String   kameraIP = "";
uint32_t sonKamera = 0;

// ==================== BITKI ====================
void bitkiyiYukle() {
  kayit.begin("bitki", false);
  bitkiNo = kayit.getUChar("no", 0);
  if (bitkiNo >= BITKI_SAYISI) bitkiNo = 0;
  bitki = BITKILER[bitkiNo];
  if (bitkiNo == OZEL_BITKI) {
    bitki.fanAc    = kayit.getFloat("fanAc", bitki.fanAc);
    bitki.fanKapat = kayit.getFloat("fanKapat", bitki.fanKapat);
    bitki.nemAlt   = kayit.getUChar("nemAlt", bitki.nemAlt);
    bitki.nemUst   = kayit.getUChar("nemUst", bitki.nemUst);
  }
}

// ==================== CIKISLAR ====================
void fanYaz(bool ac) {
  if (ac != fanAcik) Serial.printf("Fan: %s\n", ac ? "ACILDI" : "KAPANDI");
  fanAcik = ac;
  digitalWrite(PIN_FAN, ac ? ROLE_ACIK : ROLE_KAPALI);
}

void ledYaz(bool ac) {
  if (ac != ledAcik) Serial.printf("LED: %s\n", ac ? "YANDI" : "SONDU");
  ledAcik = ac;
  digitalWrite(PIN_LED, ac ? HIGH : LOW);
}

void fanKarar() {
  if (fanMod == ELLE_ACIK)        fanYaz(true);
  else if (fanMod == ELLE_KAPALI) fanYaz(false);
  else if (!isfinite(havaC))      fanYaz(false);  // sensor yoksa guvenli taraf
  else if (havaC >= bitki.fanAc)     fanYaz(true);
  else if (havaC <= bitki.fanKapat)  fanYaz(false);
  // Iki sinir arasinda onceki durum korunur.
}

void ledKarar() {
  if (ledMod == ELLE_ACIK)        ledYaz(true);
  else if (ledMod == ELLE_KAPALI) ledYaz(false);
  else if (!isfinite(lux))        ledYaz(false);
  else if (lux < LED_AC_LUX)      ledYaz(true);
  else if (lux >= LED_KAPAT_LUX)  ledYaz(false);
  // 100-150 lux arasinda onceki durum korunur.
}

void nemKarar() {
  sulama.guncelle(toprakHam, toprakC, havaC, bitki.fanAc, bitki.nemAlt, bitki.nemUst);
}

// Role LOW ile acildigi icin cikis acilmadan ONCE seviyeyi HIGH yapmak gerekir.
// ESP32 3.x surumunde pinMode'dan once yazilan digitalWrite yok sayiliyor;
// bu yuzden gpio_set_level kullaniliyor. Yoksa acilista fan ve pompa calisir.
void cikislariHazirla() {
  gpio_set_level((gpio_num_t)PIN_POMPA, ROLE_KAPALI);
  gpio_set_level((gpio_num_t)PIN_FAN, ROLE_KAPALI);
  gpio_set_level((gpio_num_t)PIN_LED, LOW);
  pinMode(PIN_POMPA, OUTPUT);
  pinMode(PIN_FAN, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_POMPA, ROLE_KAPALI);
  digitalWrite(PIN_FAN, ROLE_KAPALI);
  digitalWrite(PIN_LED, LOW);
}

// ==================== TFT EKRAN ====================
const uint16_t R_ZEMIN = 0x0863, R_KART = 0x10E5, R_YAZI = 0xEF7D, R_SOLUK = 0x94B4;
const uint16_t R_SU = 0x4E17, R_YESIL = 0x7E92, R_ALEV = 0xFC68, R_GUNES = 0xFE8C;

String ekranEski[10];  // yalnizca degisen yazi yeniden cizilir

void ikonAlev(int x, int y) {
  tft.fillCircle(x + 5, y + 8, 4, R_ALEV);
  tft.fillTriangle(x + 6, y, x + 1, y + 8, x + 9, y + 8, R_ALEV);
  tft.fillCircle(x + 5, y + 9, 2, R_GUNES);
}
void ikonDamla(int x, int y) {
  tft.fillTriangle(x + 5, y, x + 1, y + 7, x + 9, y + 7, R_SU);
  tft.fillCircle(x + 5, y + 8, 4, R_SU);
  tft.drawPixel(x + 3, y + 8, R_YAZI);
  tft.drawPixel(x + 4, y + 10, R_YAZI);
}
void ikonGunes(int x, int y) {
  tft.fillCircle(x + 5, y + 5, 2, R_GUNES);
  tft.drawFastVLine(x + 5, y, 2, R_GUNES);
  tft.drawFastVLine(x + 5, y + 9, 2, R_GUNES);
  tft.drawFastHLine(x, y + 5, 2, R_GUNES);
  tft.drawFastHLine(x + 9, y + 5, 2, R_GUNES);
  tft.drawPixel(x + 2, y + 2, R_GUNES); tft.drawPixel(x + 8, y + 2, R_GUNES);
  tft.drawPixel(x + 2, y + 8, R_GUNES); tft.drawPixel(x + 8, y + 8, R_GUNES);
}
void ikonYaprak(int x, int y) {
  tft.fillCircle(x + 6, y + 4, 3, R_YESIL);
  tft.fillTriangle(x + 10, y, x + 3, y + 3, x + 8, y + 7, R_YESIL);
  tft.drawLine(x + 1, y + 9, x + 7, y + 3, R_ZEMIN);
  tft.drawLine(x, y + 9, x + 3, y + 6, R_YESIL);
}
void ikonPompa(int x, int y, uint16_t renk) {
  tft.fillTriangle(x + 5, y, x + 1, y + 6, x + 9, y + 6, renk);
  tft.fillCircle(x + 5, y + 7, 4, renk);
}
void ikonFan(int x, int y, uint16_t renk) {
  tft.fillCircle(x + 5, y + 2, 2, renk);
  tft.fillCircle(x + 5, y + 8, 2, renk);
  tft.fillCircle(x + 2, y + 5, 2, renk);
  tft.fillCircle(x + 8, y + 5, 2, renk);
  tft.fillCircle(x + 5, y + 5, 1, R_KART);
}
void ikonAmpul(int x, int y, uint16_t renk) {
  tft.fillCircle(x + 5, y + 4, 4, renk);
  tft.fillRect(x + 4, y + 8, 3, 3, R_SOLUK);
}

void yaz(int x, int y, const char* metin, uint16_t renk, uint8_t boy = 1) {
  tft.setTextSize(boy);
  tft.setTextColor(renk);
  tft.setCursor(x, y);
  tft.print(metin);
}

// Metin degistiyse alani temizleyip yeniden yazar.
bool degisti(uint8_t no, const String& metin) {
  if (ekranEski[no] == metin) return false;
  ekranEski[no] = metin;
  return true;
}

void ekranCerceve() {
  for (String& s : ekranEski) s = "";
  tft.fillScreen(R_ZEMIN);
  ikonYaprak(4, 2);
  yaz(18, 4, "SERA", R_YESIL);

  const int  x[4] = {3, 82, 3, 82}, y[4] = {16, 16, 54, 54};
  const char* ad[4] = {"HAVA", "HAVA NEM", "TOPRAK", ""};
  for (int i = 0; i < 4; i++) {
    tft.fillRoundRect(x[i], y[i], 75, 36, 4, R_KART);
    if (i % 2 == 0) ikonAlev(x[i] + 4, y[i] + 2);
    else            ikonDamla(x[i] + 4, y[i] + 2);
    yaz(x[i] + 18, y[i] + 5, ad[i], R_SOLUK);
  }
  tft.fillRoundRect(3, 92, 154, 15, 4, R_KART);
  ikonGunes(8, 94);
  yaz(23, 96, "ISIK", R_SOLUK);
}

void ekranDeger(uint8_t no, int x, int y, const String& deger, const char* birim) {
  if (!degisti(no, deger)) return;
  tft.fillRect(x, y, 68, 15, R_KART);
  yaz(x, y, deger.c_str(), R_YAZI, 2);
  yaz(x + deger.length() * 12 + 2, y, birim, R_SOLUK);
}

// Alt satir: simge + durum. no 5 fan, 6 LED, 7 pompa.
void ekranCihaz(uint8_t no, int x, const char* yazi, bool acik, uint16_t renk) {
  if (!degisti(no, yazi)) return;
  tft.fillRoundRect(x, 109, 51, 16, 4, R_KART);
  if (no == 5)      ikonFan(x + 1, 111, acik ? renk : R_SOLUK);
  else if (no == 6) ikonAmpul(x + 1, 111, acik ? renk : R_SOLUK);
  else              ikonPompa(x + 1, 111, acik ? renk : R_SOLUK);
  yaz(x + 14, 113, yazi, acik ? renk : R_YAZI);
}

String metin(float v, int hane) {
  return isfinite(v) ? String(v, hane) : String("--");
}

void ekranGuncelle() {
  ekranDeger(0, 9, 34, metin(havaC, 1), "C");
  ekranDeger(1, 88, 34, metin(havaNem, 0), "%");
  ekranDeger(2, 9, 72, metin(toprakC, 1), "C");
  bool yuzdeVar = isfinite(sulama.yuzde);
  if (degisti(8, yuzdeVar ? "TOPR.NEM" : "T.NEM HAM")) {
    tft.fillRect(99, 58, 57, 9, R_KART);
    yaz(100, 59, ekranEski[8].c_str(), R_SOLUK);
    ekranEski[3] = "";
  }
  ekranDeger(3, 88, 72, yuzdeVar ? metin(sulama.yuzde, 0) : toprakHam < 0 ? String("--") : String(toprakHam),
             yuzdeVar ? "%" : "");

  String isik = metin(lux, 0) + " lx";
  if (degisti(4, isik + bitki.kisa)) {
    tft.fillRect(50, 95, 104, 9, R_KART);
    yaz(50, 96, isik.c_str(), R_YAZI);
    yaz(153 - (int)strlen(bitki.kisa) * 6, 96, bitki.kisa, R_YESIL);
  }
  ekranCihaz(5, 3, fanAcik ? "ACIK" : "KAPALI", fanAcik, R_YESIL);
  ekranCihaz(6, 55, ledAcik ? "ACIK" : "KAPALI", ledAcik, R_GUNES);
  bool su = sulama.calisiyor(), kilit = sulama.kilitli();
  ekranCihaz(7, 107, su ? "ACIK" : kilit ? "HATA" : "KAPALI", su || kilit, su ? R_SU : R_ALEV);

  bool bagli = WiFi.status() == WL_CONNECTED;
  String ag = bagli ? WiFi.localIP().toString() : String("WiFi araniyor");
  if (degisti(9, ag)) {
    tft.fillRect(60, 2, 100, 11, R_ZEMIN);
    yaz(157 - (int)ag.length() * 6, 4, ag.c_str(), bagli ? R_SU : R_SOLUK);
  }
}

void ekranBaslat() {
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.setTextWrap(false);
  ekranCerceve();
  ekranGuncelle();
}

// ==================== SENSORLER ====================
void sensorleriOku() {
  float t = toprakSensoru.getTempCByIndex(0);
  toprakC = (isfinite(t) && t != DEVICE_DISCONNECTED_C && t >= -55 && t <= 125) ? t : NAN;

  uint32_t toplam = 0;
  for (int i = 0; i < 20; i++) toplam += analogRead(PIN_TOPRAK);
  toprakHam = toplam / 20;

  // DHT11 arada bir okumayi kacirir; tek hatada degeri hemen silme.
  float c = dht.readTemperature();
  float n = dht.readHumidity();
  if (isfinite(c) && isfinite(n) && n >= 0 && n <= 100) {
    havaC = c;
    havaNem = n;
    sonDhtTamam = millis();
  } else if (millis() - sonDhtTamam > ESKI_VERI_MS) {
    havaC = havaNem = NAN;
  }

  olcumVar = true;
  sonOlcum = millis();
  Serial.printf("Hava: %.1f C  %%%.0f | Toprak: %.1f C  ham %d | Isik: %.0f lx | Fan: %s | LED: %s\n",
                havaC, havaNem, toprakC, toprakHam, lux,
                fanAcik ? "ACIK" : "KAPALI", ledAcik ? "ACIK" : "KAPALI");
  if (isfinite(sulama.yuzde)) Serial.printf("Toprak nemi: %%%.0f\n", sulama.yuzde);
}

void isigiOku() {
  if (!isikHazir) {
    lux = NAN;
    isikHazir = isikSensoru.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23, &Wire);
    return;  // ilk olcum bir sonraki turda
  }
  float v = isikSensoru.readLightLevel();
  if (isfinite(v) && v >= 0) {
    lux = v;
  } else {
    lux = NAN;
    isikHazir = false;
  }
}

// ==================== WEB ====================
String sayi(float v, int hane) {
  return isfinite(v) ? String(v, hane) : String("null");
}
const char* suDurumu() {
  static const char* AD[] = {"kapali", "kalibre_yok", "sensor_yok", "sensor_havada", "kilitli", "sinir",
                             "suluyor", "emiyor", "soguk", "yeterli", "bekliyor"};
  return AD[sulama.calisiyor() ? Sulama::SULUYOR : sulama.durum];
}
const char* modAdi(Mod m) {
  return m == ELLE_ACIK ? "ac" : m == ELLE_KAPALI ? "kapat" : "oto";
}

void durumGonder() {
  String j = "{\"hazir\":";
  j += olcumVar ? "true" : "false";
  j += ",\"yas_ms\":" + String(olcumVar ? (uint32_t)(millis() - sonOlcum) : 0);
  j += ",\"hava_c\":" + sayi(havaC, 1);
  j += ",\"hava_nem\":" + sayi(havaNem, 0);
  j += ",\"toprak_c\":" + sayi(toprakC, 1);
  j += ",\"toprak_ham\":" + (toprakHam < 0 ? String("null") : String(toprakHam));
  j += ",\"toprak_nem\":" + sayi(sulama.yuzde, 0);
  j += ",\"lux\":" + sayi(lux, 0);
  j += ",\"bitki\":{\"no\":" + String(bitkiNo) + ",\"ad\":\"" + bitki.ad + "\",\"ideal\":\"" + bitki.ideal +
       "\",\"fan_ac\":" + sayi(bitki.fanAc, 1) + ",\"fan_kapat\":" + sayi(bitki.fanKapat, 1) +
       ",\"nem_alt\":" + String(bitki.nemAlt) + ",\"nem_ust\":" + String(bitki.nemUst) + "}";
  j += ",\"pompa\":{\"acik\":" + String(sulama.calisiyor() ? "true" : "false") +
       ",\"mod\":\"" + (sulama.otomatik ? "oto" : "kapat") + "\",\"durum\":\"" + suDurumu() +
       "\",\"bugun\":" + String(sulama.bugun()) + ",\"sinir\":" + String(Sulama::GUNLUK_SINIR) +
       ",\"sure\":" + String(sulama.sure) + ",\"son_dk\":" + String((long)sulama.sonDakika()) +
       ",\"kuru\":" + String(sulama.kuru()) + ",\"islak\":" + String(sulama.islak()) +
       ",\"kalibre\":" + (sulama.kalibre() ? "true" : "false") + "}";
  j += ",\"fan\":{\"acik\":" + String(fanAcik ? "true" : "false") + ",\"mod\":\"" + modAdi(fanMod) + "\"}";
  j += ",\"led\":{\"acik\":" + String(ledAcik ? "true" : "false") + ",\"mod\":\"" + modAdi(ledMod) + "\"}";
  bool kameraVar = kameraIP.length() && millis() - sonKamera < KAMERA_KAYIP_MS;
  j += ",\"kamera\":" + (kameraVar ? "\"" + kameraIP + "\"" : String("null")) + "}";
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Access-Control-Allow-Origin", "*");  // bilgisayardaki takip programi okuyabilsin
  server.send(200, "application/json; charset=utf-8", j);
}

// Komutlar yalnizca panelden gelsin: baska bir web sitesi bu basligi
// ekleyemez, dolayisiyla pompayi calistiramaz.
bool izinli() {
  if (server.header("X-Sera") == "1") return true;
  server.send(403, "text/plain", "Izin yok");
  return false;
}

void sonucla(const char* hata) {
  if (hata) server.send(409, "text/plain; charset=utf-8", hata);
  else durumGonder();
}

void komutAl() {
  if (!izinli()) return;
  String cihaz = server.arg("cihaz"), mod = server.arg("mod");
  Mod m;
  if (mod == "oto")        m = OTOMATIK;
  else if (mod == "ac")    m = ELLE_ACIK;
  else if (mod == "kapat") m = ELLE_KAPALI;
  else { server.send(400, "text/plain", "Gecersiz mod"); return; }

  if (cihaz == "fan")      { fanMod = m; fanKarar(); }
  else if (cihaz == "led") { ledMod = m; ledKarar(); }
  else { server.send(400, "text/plain", "Gecersiz cihaz"); return; }

  ekranGuncelle();
  durumGonder();
}

void bitkiSec() {
  if (!izinli()) return;
  int no = server.arg("no").toInt();
  if (server.arg("no") == "" || no < 0 || no >= BITKI_SAYISI) return sonucla("Geçersiz bitki");
  if (no == OZEL_BITKI && server.arg("fan_ac") != "") {
    float ac = server.arg("fan_ac").toFloat(), kapat = server.arg("fan_kapat").toFloat();
    int alt = server.arg("nem_alt").toInt(), ust = server.arg("nem_ust").toInt();
    if (!(ac >= 10 && ac <= 45 && kapat <= ac - 1 && kapat >= 5))
      return sonucla("Fan kapanma sıcaklığı, açılmadan en az 1 °C düşük olmalı (10-45 °C)");
    if (!(alt >= 10 && ust <= 95 && ust >= alt + 10))
      return sonucla("Üst nem sınırı, alt sınırdan en az 10 puan yüksek olmalı (%10-95)");
    kayit.putFloat("fanAc", ac);
    kayit.putFloat("fanKapat", kapat);
    kayit.putUChar("nemAlt", alt);
    kayit.putUChar("nemUst", ust);
  }
  if (no != bitkiNo) sulama.sureYap(BITKILER[no].sure);
  kayit.putUChar("no", no);
  bitkiyiYukle();
  fanKarar();
  ekranGuncelle();
  durumGonder();
}

void pompaKomut() {
  if (!izinli()) return;
  String i = server.arg("islem");
  const char* hata = nullptr;
  if (i == "oto")          sulama.otomatikYap(true);
  else if (i == "kapat")   sulama.otomatikYap(false);
  else if (i == "sula")    hata = sulama.sula();
  else if (i == "dur")     sulama.dur();
  else if (i == "kilitac") sulama.kilidiAc();
  else if (i == "sure") {
    int sn = server.arg("sn").toInt();
    if (sn < 1 || sn > Sulama::EN_UZUN_SN) hata = "Süre 1-10 saniye olmalı";
    else sulama.sureYap(sn);
  }
  else if (i == "kuru")    hata = sulama.kuruKaydet();
  else if (i == "islak")   hata = sulama.islakKaydet();
  else if (i == "sil")     sulama.kalibreSil();
  else hata = "Geçersiz işlem";
  if (!hata) nemKarar();
  ekranGuncelle();
  sonucla(hata);
}

void webBaslat() {
  static const char* basliklar[] = {"X-Sera"};
  server.collectHeaders(basliklar, 1);
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", PANEL_HTML); });
  server.on("/api/durum", HTTP_GET, durumGonder);
  server.on("/api/kontrol", HTTP_POST, komutAl);
  server.on("/api/ekran", HTTP_POST, []() { if (izinli()) { ekranBaslat(); durumGonder(); } });
  server.on("/api/bitki", HTTP_POST, bitkiSec);
  server.on("/api/pompa", HTTP_POST, pompaKomut);
  server.on("/api/kamera", HTTP_POST, []() {
    kameraIP = server.client().remoteIP().toString();
    sonKamera = millis();
    server.send(200, "text/plain", "tamam");
  });
  server.onNotFound([]() { server.send(404, "text/plain", "Bulunamadi"); });
  server.begin();
}

void agiKontrolEt() {
  bool bagli = WiFi.status() == WL_CONNECTED;
  if (bagli && !agBildirildi) {
    MDNS.begin("sera");
    Serial.print("Panel adresi: http://");
    Serial.println(WiFi.localIP());
  }
  agBildirildi = bagli;
  if (!bagli && millis() - sonWifiDeneme >= WIFI_TEKRAR_MS) {
    sonWifiDeneme = millis();
    WiFi.reconnect();
  }
}

// ==================== PROGRAM ====================
void setup() {
  cikislariHazirla();  // her seyden once: role ve LED kapali

  Serial.begin(115200);
  Serial.println("\nSera paneli basliyor.");

  bitkiyiYukle();
  sulama.basla(PIN_POMPA, bitki.sure);

  delay(300);  // besleme otursun, sonra ekrani baslat
  ekranBaslat();

  analogReadResolution(12);
  dht.begin();
  toprakSensoru.begin();
  toprakSensoru.setResolution(12);
  toprakSensoru.setWaitForConversion(false);
  Wire.begin(PIN_SDA, PIN_SCL);
  isikHazir = isikSensoru.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23, &Wire);

  Serial.printf("DS18B20: %d adet | BH1750: %s\n",
                toprakSensoru.getDeviceCount(), isikHazir ? "bulundu" : "BULUNAMADI");

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  configTime(3 * 3600, 0, "pool.ntp.org", "time.google.com");  // gunluk sulama sayaci icin
  webBaslat();

  sonOkuma = sonIsik = sonWifiDeneme = millis();
}

void loop() {
  server.handleClient();
  uint32_t simdi = millis();

  // DS18B20 olcumunu baslat, 800 ms sonra butun sensorleri oku.
  if (!dsOlcuyor && simdi - sonOkuma >= OKUMA_MS) {
    toprakSensoru.requestTemperatures();
    sonOkuma = simdi;
    dsOlcuyor = true;
  }
  if (dsOlcuyor && simdi - sonOkuma >= DS_BEKLEME_MS) {
    dsOlcuyor = false;
    sensorleriOku();
    fanKarar();
    nemKarar();
    ekranGuncelle();
  }

  if (simdi - sonIsik >= ISIK_MS) {
    sonIsik = simdi;
    isigiOku();
    ledKarar();
    ekranGuncelle();
  }

  if (simdi - sonAgKontrol >= 1000) {
    sonAgKontrol = simdi;
    agiKontrolEt();
  }
  delay(1);
}
