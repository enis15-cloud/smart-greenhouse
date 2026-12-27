# Akıllı Sera Paneli (ESP32)

Bitkinin toprağını, havasını ve ışığını ölçen; değerleri hem küçük bir TFT ekranda hem de tarayıcıda gösteren ESP32 projesi. Bir Erasmus projesi için prototip olarak geliştiriliyor.

[English](README.md)

![Web paneli](docs/web-panel.png)

<img src="docs/tft-screen.png" alt="TFT ekran" width="320">

*Web paneli ve TFT ekranı. Görüntüler benzetimden alındı, değerler örnektir. Bitki fotoğrafı: Danforth Center PlantCV eğitim verileri, CC BY 4.0.*

## Ne yapıyor?

- Hava sıcaklığını, hava nemini, toprak sıcaklığını, toprak nemini ve ışığı ölçer.
- Değerleri TFT ekranda ve aynı Wi-Fi ağındaki tarayıcıda gösterir.
- Seçilen bitkinin sıcaklığına göre fanı açıp kapatır (Arabidopsis, Setaria, sorgum veya kendi ayarın).
- Toprak kuruyunca pompayla sular, yeterince nemlenince durur.
- LED'i 100 lux altında yakar, 150 lux'te söndürür.
- Fan, LED ve pompa web panelinden elle de kontrol edilir.
- ESP32-CAM görüntüsü aynı panelde görünür; bilgisayardaki program bitkinin büyümesini, boyunu ve sararmasını kaydeder.
- Pompa, toprak nemi sensörü kalibre edilmeden otomatik sulamaz. Kurallar ve kalibrasyon: **[docs/tr/sulama.md](docs/tr/sulama.md)**

## Durum

| Bölüm | Durum |
|---|---|
| Dört sensör, TFT ve web paneli | Önceki sürümde kartta çalıştı |
| Fan, LED ve pompanın açılıp kapanması | Ayrı test kodlarıyla kartta çalıştı |
| Hepsini birleştiren yeni ana program | Derlendi, benzetimde bütün adımlar denendi; kart üzerinde denenecek |
| ESP32-CAM ve bitki takibi | Derlendi, benzetimde gerçek bitki fotoğraflarıyla denendi; kart üzerinde denenecek |
| Otomatik sulama | Benzetimde sanal saksı ve arıza durumlarıyla denendi; gerçek toprakla denenecek |

## Devre

![Devre şeması](docs/tr/devre-semasi.png)

Adım adım kurulum: **[docs/tr/baglanti.md](docs/tr/baglanti.md)**

## Malzemeler

- ESP32 geliştirme kartı (ESP32-WROOM-32, CP2102 USB)
- DS18B20 su geçirmez sıcaklık probu (toprak sıcaklığı) ve 4,7 kΩ direnç
- Kapasitif toprak nem sensörü v1.2
- DHT11 modülü, 3 pinli (hava sıcaklığı ve nemi)
- BH1750 / GY-302 ışık sensörü
- 1.8" ST7735 TFT ekran, 128×160, ve 220 Ω direnç
- 5 V 2 kanallı optokuplörlü röle modülü
- 5 V fan ve mini dalgıç su pompası
- Normal LED ve 330 Ω direnç
- 1000 µF kondansatör (10 V veya 16 V)
- ESP32-CAM (AI Thinker); kod yüklemek için Arduino Uno, 4,7 kΩ ve 10 kΩ direnç
- 5 V 2 A adaptör, breadboard, jumper kablolar

## Kurulum

1. Arduino IDE'de **esp32 (Espressif Systems)** kart paketini kur. Kod 3.3.12 sürümüyle derlendi.
2. Kütüphane yöneticisinden şunları kur (bağımlılık sorarsa tümünü yükle):
   - BH1750 (Christopher Laws)
   - OneWire
   - DallasTemperature
   - DHT sensor library (Adafruit)
   - Adafruit GFX Library
   - Adafruit ST7735 and ST7789 Library
3. `SeraPanel` klasöründeki `secrets.example.h` dosyasını aynı klasöre **`secrets.h`** adıyla kopyala ve içine kendi 2,4 GHz Wi-Fi bilgilerini yaz.
4. `SeraPanel/SeraPanel.ino` dosyasını aç. Kart olarak **ESP32 Dev Module**, yükleme hızı olarak **115200** seç.
5. Adaptör bağlı değilken USB ile yükle.
6. Seri Monitör'ü **115200 baud** ile aç, kartın **EN** düğmesine bas. `Panel adresi:` satırındaki adresi aynı ağa bağlı telefon veya bilgisayarın tarayıcısında aç. Adres TFT ekranın sağ üstünde de yazar; birçok cihazda `http://sera.local` da çalışır.

Wi-Fi bağlanmasa da sensörler ve TFT çalışmaya devam eder.

## Kamera ve bitki takibi

![Bitki takibi](docs/plant-tracking.png)

Kurulum, kalibrasyon ve ölçüm doğruluğu: **[docs/tr/kamera.md](docs/tr/kamera.md)**

## Klasörler

| Klasör | İçerik |
|---|---|
| `SeraPanel/` | Ana program: dört sensör, TFT, web paneli, fan, LED ve sulama. Bitki ayarları `bitkiler.h` içinde |
| `SeraKamera/` | ESP32-CAM programı |
| `bitki-takip/` | Bilgisayarda çalışan bitki gelişim takibi (Python) |
| `ornekler/01_DortSensorTesti` | Sensörleri yalnızca Seri Monitör'de gösterir |
| `ornekler/02_TftTesti` | Ekranı renkler ve yazıyla dener |
| `ornekler/03_RoleTesti` | İki röleyi sırayla açıp kapatır. **Bağlıysa pompa da çalışır** |
| `ornekler/04_FanKontrol` | DHT11 sıcaklığına göre fan ve TFT |
| `ornekler/05_FanLedSensor` | Dört sensör, TFT, fan ve LED birlikte (web paneli yok) |
| `docs/tr/` | Türkçe belgeler ve şemalar (`docs/` içindekiler İngilizce) |

## Bilinmesi gerekenler

- Toprak nemi yüzdesi, senin kuru ve ıslak ölçümlerine göredir. Kalibrasyondan önce **ham değer** gösterilir.
- **Hortumun ucu depodaki su seviyesinden yukarıda olmalı.** Yoksa pompa dursa da su akmaya devam eder.
- Web panelinde ve kamerada şifre yoktur, yalnızca yerel ağ için düşünülmüştür. İnternete açma.
- Fan yalnızca dışarıdaki hava daha serinse soğutur. LED eşikleri deneme değerleridir.

## Yapılacaklar

- [ ] Yeni ana programı kart üzerinde denemek
- [ ] Toprak nemini kendi saksımızla kalibre edip sulama süresini ayarlamak
- [ ] Kamerayı kendi bitkimizle tanıtıp uzun süreli takip yapmak

Takıldığın yer için: **[docs/tr/sorun-giderme.md](docs/tr/sorun-giderme.md)**
