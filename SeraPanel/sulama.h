// Otomatik sulama.
//
// Kural: Toprak nemi alt sinirin altina inince pompa birkac saniye calisir,
// 10 dakika suyun yayilmasi beklenir, nem yeniden olculur. Ust sinira
// ulasilana kadar tekrarlanir.
//
// Tasmaya karsi onlemler:
//  - Pompayi donanim zamanlayicisi kapatir; program takilsa da sure uzamaz.
//  - Uc sulamadan sonra nem artmiyorsa kilitlenir (depo bos, hortum cikmis...).
//  - Gunde en fazla 12 sulama. Sayac elektrik kesilse de silinmez.
//  - Sensor kalibre edilmeden, kopukken ya da havadayken otomatik sulamaz.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <esp_timer.h>
#include <math.h>
#include <time.h>

class Sulama {
 public:
  enum Durum : uint8_t { KAPALI, KALIBRE_YOK, SENSOR_YOK, SENSOR_HAVADA, KILITLI, SINIR,
                         SULUYOR, EMIYOR, SOGUK, YETERLI, BEKLIYOR };

  static constexpr uint32_t EMME_MS      = 10UL * 60 * 1000;
  static constexpr uint32_t ACILIS_MS    = 2UL * 60 * 1000;
  static constexpr uint32_t GUN_MS       = 24UL * 60 * 60 * 1000;
  static constexpr uint8_t  GUNLUK_SINIR = 12;
  static constexpr uint8_t  DENEME       = 3;     // nem artmadan en cok sulama
  static constexpr float    EN_AZ_ARTIS  = 2.0;   // %
  static constexpr float    HAVADA       = 4.0;   // % altinda sensor toprakta degil
  static constexpr float    SOGUK_C      = 10.0;  // toprak bundan sogukken sulama
  static constexpr uint8_t  KURU_OLCUM   = 40;    // art arda kuru olcum (3 sn arayla)
  static constexpr uint8_t  EN_UZUN_SN   = 10;

  bool    otomatik = true;
  uint8_t sure = 2;
  float   yuzde = NAN;
  Durum   durum = BEKLIYOR;

  void basla(uint8_t pin, uint8_t varsayilanSure) {
    _pin = pin;
    esp_timer_create_args_t a = {};
    a.callback = [](void* p) { static_cast<Sulama*>(p)->_kapat(); };
    a.arg = this;
    a.name = "pompa";
    esp_timer_create(&a, &_zamanlayici);

    _nvs.begin("sulama", false);
    otomatik = _nvs.getBool("oto", true);
    sure     = constrain((int)_nvs.getUChar("sure", varsayilanSure), 1, (int)EN_UZUN_SN);
    _kuru    = _nvs.getUShort("kuru", 0);
    _islak   = _nvs.getUShort("islak", 0);
    _sayac   = _nvs.getUChar("sayac", 0);
    _bosa    = _nvs.getUChar("bosa", 0);
    _kilit   = _nvs.getBool("kilit", false);
    _onceki  = _nvs.getFloat("onceki", 0);
    _nvsGun  = _nvs.getUInt("gun", 0);
    _acilis = _gunBasi = millis();
    if (_nvs.getBool("bekle", false)) {
      // Son sulamanin sonucu gorulmeden kart yeniden basladi. Hemen tekrar
      // sulama; bekle, nemin artip artmadigina bak.
      _dongu = _degerlendir = _sulandi = true;
      _sonPompa = millis();
    }
  }

  bool kalibre() const { return _islak > 0 && _kuru >= _islak + 300; }
  bool calisiyor() const { return _acik; }
  bool kilitli() const { return _kilit; }
  uint8_t bugun() const { return _sayac; }
  uint16_t kuru() const { return _kuru; }
  uint16_t islak() const { return _islak; }
  int32_t sonDakika() const { return _sulandi ? (int32_t)((millis() - _sonPompa) / 60000) : -1; }

  // Her olcumde (3 saniyede bir) cagrilir.
  void guncelle(int ham, float toprakC, float havaC, float sicakSinir, uint8_t alt, uint8_t ust) {
    _gunuKontrolEt();
    bool hamGecerli = ham >= 300 && ham <= 4050;
    _ham = hamGecerli ? ham : 0;
    if (!hamGecerli) {
      _duz = NAN;
      yuzde = NAN;
    } else {
      _duz = isfinite(_duz) ? _duz + 0.3f * (ham - _duz) : ham;
      yuzde = kalibre() ? constrain(100.0f * (_kuru - _duz) / (_kuru - _islak), 0.0f, 100.0f) : NAN;
    }
    durum = _karar(hamGecerli, toprakC, havaC, sicakSinir, alt, ust);
  }

  // Elle sulama. Gunluk sinira o da dahildir. Hata metni ya da nullptr dondurur.
  const char* sula() {
    if (_acik) return "Pompa zaten çalışıyor";
    if (_sayac >= GUNLUK_SINIR) return "Günlük sulama sınırına ulaşıldı";
    if (_sulandi && millis() - _sonPompa < 5000) return "Biraz bekleyip tekrar dene";
    _pompala();
    return nullptr;
  }
  void dur() {
    esp_timer_stop(_zamanlayici);
    _kapat();
  }
  void otomatikYap(bool ac) {
    if (!ac) dur();
    otomatik = ac;
    _dongu = false;
    _nvs.putBool("oto", ac);
  }
  void sureYap(int sn) { _nvs.putUChar("sure", sure = constrain(sn, 1, (int)EN_UZUN_SN)); }
  void kilidiAc() {
    _kilit = _dongu = _degerlendir = false;
    _bosa = _sayac = 0;
    _nvs.putBool("kilit", false);
    _nvs.putBool("bekle", false);
    _nvs.putUChar("bosa", 0);
    _nvs.putUChar("sayac", 0);
  }

  const char* kuruKaydet() { return _uc("kuru", _kuru); }
  const char* islakKaydet() { return _uc("islak", _islak); }
  void kalibreSil() {
    _kuru = _islak = 0;
    _nvs.putUShort("kuru", 0);
    _nvs.putUShort("islak", 0);
    _dongu = false;
  }

 private:
  uint8_t  _pin = 0, _sayac = 0, _bosa = 0, _kuruSay = 0;
  uint16_t _kuru = 0, _islak = 0, _ham = 0;
  bool     _kilit = false, _dongu = false, _degerlendir = false, _sulandi = false;
  float    _duz = NAN, _onceki = 0;
  uint32_t _sonPompa = 0, _gunBasi = 0, _acilis = 0, _nvsGun = 0;
  volatile bool _acik = false;
  esp_timer_handle_t _zamanlayici = nullptr;
  Preferences _nvs;

  // Zamanlayici gorevinden de cagrilir: kisa ve guvenli kalmali.
  void _kapat() {
    gpio_set_level((gpio_num_t)_pin, HIGH);  // role LOW ile acilir
    _acik = false;
  }

  // Internet saati varsa gece yarisi, yoksa 24 saat calisinca sayaci sifirlar.
  void _gunuKontrolEt() {
    time_t t = time(nullptr);
    bool yeniGun = false;
    if (t > 1700000000) {
      uint32_t gun = (t + 3 * 3600) / 86400;  // Turkiye saati
      if (gun != _nvsGun) {
        yeniGun = true;
        _nvs.putUInt("gun", _nvsGun = gun);
      }
      _gunBasi = millis();
    } else if (millis() - _gunBasi >= GUN_MS) {
      yeniGun = true;
      _gunBasi = millis();
    }
    if (yeniGun && _sayac) _nvs.putUChar("sayac", _sayac = 0);
  }

  void _pompala() {
    // Kayit pompadan ONCE yapilir: pompa karti resetlese bile sayac dogru kalir.
    _sayac++;
    // Artis, ise yaramayan ilk sulamadan beri olculur: buyuk saksida az az
    // yukselen nem yanlis alarm vermesin.
    if (_bosa == 0) _onceki = isfinite(yuzde) ? yuzde : 0;
    _degerlendir = isfinite(yuzde);
    _nvs.putUChar("sayac", _sayac);
    _nvs.putFloat("onceki", _onceki);
    _nvs.putBool("bekle", _degerlendir);
    _sonPompa = millis();
    _sulandi = true;
    // Once kapatma kurulur; kurulamazsa pompa hic acilmaz.
    if (esp_timer_start_once(_zamanlayici, sure * 1000000ULL) != ESP_OK) return;
    _acik = true;
    gpio_set_level((gpio_num_t)_pin, LOW);
    Serial.printf("Sulama: %u sn (bugun %u/%u)\n", sure, _sayac, GUNLUK_SINIR);
  }

  Durum _karar(bool hamGecerli, float toprakC, float havaC, float sicakSinir, uint8_t alt, uint8_t ust) {
    if (_acik) return SULUYOR;
    if (_kilit) return KILITLI;
    if (!hamGecerli) { _kuruSay = 0; return SENSOR_YOK; }
    if (_sulandi && millis() - _sonPompa < EMME_MS) return otomatik ? EMIYOR : KAPALI;

    if (_degerlendir) {  // son sulama ise yaradi mi?
      _degerlendir = false;
      _nvs.putBool("bekle", false);
      _bosa = (yuzde - _onceki >= EN_AZ_ARTIS || yuzde >= ust) ? 0 : _bosa + 1;
      _nvs.putUChar("bosa", _bosa);
      if (_bosa >= DENEME) {
        _nvs.putBool("kilit", _kilit = true);
        _dongu = false;
        Serial.println("Sulama KILITLENDI: su verildi ama toprak nemi artmadi.");
        return KILITLI;
      }
    }
    if (!otomatik) return KAPALI;
    if (!kalibre()) return KALIBRE_YOK;
    if (yuzde < HAVADA) { _kuruSay = 0; return SENSOR_HAVADA; }
    if (yuzde >= ust) _dongu = false;

    // Hava bitkinin ust sinirindaysa buharlasma artar: 5 puan erken sula.
    float sinir = alt + (isfinite(havaC) && havaC >= sicakSinir ? 5 : 0);
    if (!_dongu) {
      if (yuzde > sinir) { _kuruSay = 0; return YETERLI; }
      if (millis() - _acilis < ACILIS_MS) return BEKLIYOR;
      // Kuruluk 2 dakika surmeli. Sensor topraktan cekilirken deger kuru
      // bolgeden gecer; o anda sulamamali.
      if (++_kuruSay < KURU_OLCUM) return BEKLIYOR;
    }
    if (isfinite(toprakC) && toprakC < SOGUK_C) return SOGUK;
    if (_sayac >= GUNLUK_SINIR) return SINIR;
    _dongu = true;
    _kuruSay = 0;
    _pompala();
    return _acik ? SULUYOR : BEKLIYOR;
  }

  const char* _uc(const char* ad, uint16_t& hedef) {
    // Panelde gorunen anlik deger kaydedilir (yuzde icin kullanilan degil:
    // o yumusatildigi icin geriden gelir).
    if (!_ham) return "Toprak nem sensörü okunamıyor";
    hedef = _ham;
    _nvs.putUShort(ad, hedef);
    _dongu = false;
    if (_kuru && _islak && !kalibre())
      return "Kuru ve ıslak değer birbirine çok yakın ya da ters. İkisini de yeniden kaydet.";
    return nullptr;
  }
};
