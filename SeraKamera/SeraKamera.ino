/*
  SERA KAMERASI - ESP32-CAM (AI Thinker, OV2640)

  /foto.jpg      tek fotograf (800x600)
  /durum         kisa durum bilgisi
  :81/akis       canli goruntu
  Acildiktan sonra kendini ana karta (sera.local) tanitir; ana panelde
  goruntu kendiliginden belirir. Iki kart arasinda veri kablosu yoktur.

  Kart: AI Thinker ESP32-CAM   Yukleme hizi: 115200
  Ek kutuphane gerekmez.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include "esp_camera.h"
#include "esp_http_server.h"

// Wi-Fi bilgileri secrets.h dosyasindadir; bu dosya GitHub'a yuklenmez.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "secrets.h yok: secrets.example.h dosyasini secrets.h adiyla kopyalayip Wi-Fi bilgilerini yazin."
#endif

constexpr uint8_t  PIN_FLAS       = 4;      // karttaki parlak beyaz LED
constexpr uint32_t TANITMA_MS     = 20000;  // ana karta "buradayim" araligi
constexpr uint32_t WIFI_TEKRAR_MS = 30000;

httpd_handle_t sunucu = nullptr, akisSunucu = nullptr;
IPAddress anaKart;
uint32_t sonTanitma = 0, sonWifi = 0;
bool agBildirildi = false;

// ==================== KAMERA ====================
bool kamerayiBaslat() {
  camera_config_t c = {};
  // AI Thinker ESP32-CAM kartinin sabit kamera baglantilari
  c.pin_pwdn = 32;  c.pin_reset = -1;    c.pin_xclk = 0;
  c.pin_sccb_sda = 26; c.pin_sccb_scl = 27;
  c.pin_d7 = 35; c.pin_d6 = 34; c.pin_d5 = 39; c.pin_d4 = 36;
  c.pin_d3 = 21; c.pin_d2 = 19; c.pin_d1 = 18; c.pin_d0 = 5;
  c.pin_vsync = 25; c.pin_href = 23; c.pin_pclk = 22;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.grab_mode = CAMERA_GRAB_LATEST;  // her zaman en yeni kare

  if (psramFound()) {
    c.frame_size = FRAMESIZE_SVGA;   // 800x600
    c.jpeg_quality = 10;             // kucuk sayi = iyi kalite
    c.fb_count = 2;
    c.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    c.frame_size = FRAMESIZE_VGA;
    c.jpeg_quality = 14;
    c.fb_count = 1;
    c.fb_location = CAMERA_FB_IN_DRAM;
  }
  esp_err_t hata = esp_camera_init(&c);
  if (hata != ESP_OK) {
    Serial.printf("Kamera baslatilamadi: 0x%x (serit kabloyu ve 5 V beslemeyi kontrol et)\n", hata);
    return false;
  }
  return true;
}

// ==================== WEB ====================
const char SAYFA[] = R"HTML(<!doctype html><html lang="tr"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Sera kamerası</title>
<style>body{margin:0;background:#0c181c;color:#e8f2f0;font-family:system-ui,sans-serif;text-align:center;padding:16px}
img{width:100%;max-width:800px;border-radius:14px;background:#13262c}a{color:#76c8c5}</style>
<h1>Sera kamerası</h1><img id="g" alt="Canlı görüntü"><p><a href="/foto.jpg">Tek fotoğraf</a></p>
<script>document.getElementById('g').src='http://'+location.hostname+':81/akis'</script></html>)HTML";

esp_err_t sayfaVer(httpd_req_t *r) {
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  return httpd_resp_send(r, SAYFA, HTTPD_RESP_USE_STRLEN);
}

esp_err_t fotoVer(httpd_req_t *r) {
  camera_fb_t *kare = esp_camera_fb_get();
  if (!kare) {
    httpd_resp_set_status(r, "503 Service Unavailable");
    return httpd_resp_sendstr(r, "Kamera goruntu vermedi");
  }
  httpd_resp_set_type(r, "image/jpeg");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  httpd_resp_set_hdr(r, "Access-Control-Allow-Origin", "*");
  esp_err_t s = httpd_resp_send(r, (const char *)kare->buf, kare->len);
  esp_camera_fb_return(kare);
  return s;
}

esp_err_t durumVer(httpd_req_t *r) {
  char j[160];
  snprintf(j, sizeof(j), "{\"ad\":\"sera-kamera\",\"psram\":%s,\"sinyal_dbm\":%d,\"acik_sn\":%lu,\"ana_kart\":\"%s\"}",
           psramFound() ? "true" : "false", WiFi.RSSI(), (unsigned long)(millis() / 1000),
           anaKart == IPAddress() ? "" : anaKart.toString().c_str());
  httpd_resp_set_type(r, "application/json");
  return httpd_resp_sendstr(r, j);
}

esp_err_t akisVer(httpd_req_t *r) {
  httpd_resp_set_type(r, "multipart/x-mixed-replace;boundary=kare");
  char bas[80];
  while (true) {
    camera_fb_t *kare = esp_camera_fb_get();
    if (!kare) return ESP_FAIL;
    int n = snprintf(bas, sizeof(bas), "\r\n--kare\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
                     (unsigned)kare->len);
    esp_err_t s = httpd_resp_send_chunk(r, bas, n);
    if (s == ESP_OK) s = httpd_resp_send_chunk(r, (const char *)kare->buf, kare->len);
    esp_camera_fb_return(kare);
    if (s != ESP_OK) return s;  // tarayici kapandi
    delay(60);                  // en fazla ~15 kare/sn; kart isinmasin
  }
}

void ekle(httpd_handle_t s, const char *yol, esp_err_t (*islev)(httpd_req_t *)) {
  httpd_uri_t u = {};
  u.uri = yol;
  u.method = HTTP_GET;
  u.handler = islev;
  httpd_register_uri_handler(s, &u);
}

void webBaslat() {
  httpd_config_t a = HTTPD_DEFAULT_CONFIG();
  a.lru_purge_enable = true;
  if (httpd_start(&sunucu, &a) == ESP_OK) {
    ekle(sunucu, "/", sayfaVer);
    ekle(sunucu, "/foto.jpg", fotoVer);
    ekle(sunucu, "/durum", durumVer);
  }
  // Canli goruntu ayri portta: izlenirken fotograf istegi beklemesin.
  a.server_port = 81;
  a.ctrl_port += 1;
  if (httpd_start(&akisSunucu, &a) == ESP_OK) ekle(akisSunucu, "/akis", akisVer);
}

// ==================== ANA KART ====================
void anaKartaTanit() {
  if (anaKart == IPAddress()) {
    anaKart = MDNS.queryHost("sera", 2000);
    if (anaKart == IPAddress()) return;  // ana kart kapali olabilir, sonra tekrar
    Serial.print("Ana kart bulundu: ");
    Serial.println(anaKart);
  }
  HTTPClient h;
  h.setConnectTimeout(2000);
  h.setTimeout(3000);
  h.begin("http://" + anaKart.toString() + "/api/kamera");
  int kod = h.POST("");
  h.end();
  if (kod != 200) anaKart = IPAddress();  // adresi degismis olabilir, yeniden ara
}

// ==================== PROGRAM ====================
void setup() {
  pinMode(PIN_FLAS, OUTPUT);
  digitalWrite(PIN_FLAS, LOW);

  Serial.begin(115200);
  Serial.println("\nSera kamerasi basliyor.");
  if (!kamerayiBaslat()) {
    Serial.println("10 saniye sonra yeniden denenecek.");
    delay(10000);
    ESP.restart();
  }
  Serial.printf("Kamera hazir. PSRAM: %s\n", psramFound() ? "var" : "YOK (dusuk cozunurluk)");

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // goruntu akici kalsin
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  webBaslat();
  sonWifi = millis();
}

void loop() {
  bool bagli = WiFi.status() == WL_CONNECTED;
  if (bagli && !agBildirildi) {
    MDNS.begin("sera-kamera");
    Serial.print("Kamera adresi: http://");
    Serial.println(WiFi.localIP());
    sonTanitma = millis() - TANITMA_MS;  // hemen tanit
  }
  agBildirildi = bagli;

  if (bagli && millis() - sonTanitma >= TANITMA_MS) {
    sonTanitma = millis();
    anaKartaTanit();
  }
  if (!bagli && millis() - sonWifi >= WIFI_TEKRAR_MS) {
    sonWifi = millis();
    WiFi.reconnect();
  }
  delay(100);
}
