# Bağlantılar

> Kablo takıp çıkarırken adaptörü prizden, USB'yi bilgisayardan çek.

## Kurulum sırası

Ana program (`SeraPanel`) baştan yüklenir ve her adımda aynı kalır. Bağlı olmayan parçalar `--` görünür, program yine çalışır.

### 1. adım: sensörler

![Sensörler](adim-1-sensorler.png)

**Kontrol:** USB'yi tak, programı yükle. Seri Monitör'de sıcaklık, nem, toprak ve ışık değerleri gelmeli.

### 2. adım: ekran ve LED

![Ekran ve LED](adim-2-ekran-led.png)

**Kontrol:** Ekranda değerler görünmeli. BH1750'nin üstünü elinle kapatınca LED yanmalı.

### 3. adım: adaptör, röle, fan ve pompa

![Güç ve röle](adim-3-guc-role.png)

**Kontrol:** Önce pompanın hortumunu bir kaba koy. USB'yi çıkar, adaptörü tak. Fan ve pompa açılışta dönmemeli; dönüyorsa hemen fişi çek, kırmızı kablo NC'dedir, NO'ya taşı. Web panelinden fana **Aç** deyince fan dönmeli. Pompayı su dolu bir kapta dene: **Şimdi sula** deyince birkaç saniye çalışıp durmalı.

### 4. adım: kamera

Önce kamera programı yüklenir, sonra kamera sera devresine bağlanır. Ayrıntılar: [kamera.md](kamera.md)

![Kamera beslemesi](adim-4-kamera.png)

**Kontrol:** Adaptörü tak, yaklaşık yarım dakika bekle. Web panelinin **Kamera** bölümünde görüntü belirmeli.

### Tam şema

![Tam devre şeması](devre-semasi.png)

## Sensörler

Hepsinin beslemesi **3,3 V**, GND'si ortaktır.

| Parça | Uç | ESP32 |
|---|---|---|
| DS18B20 | Sarı (veri) | GPIO32 |
| DS18B20 | Kırmızı / Siyah | 3V3 / GND |
| Kapasitif toprak nem | AOUT | GPIO34 |
| Kapasitif toprak nem | VCC / GND | 3V3 / GND |
| DHT11 modülü | S | GPIO33 |
| DHT11 modülü | + / − | 3V3 / GND |
| BH1750 | SDA | GPIO21 |
| BH1750 | SCL | GPIO22 |
| BH1750 | VCC / GND | 3V3 / GND |
| BH1750 | ADDR | GND (adres 0x23) |

DS18B20'nin veri hattı ile 3V3 arasına **4,7 kΩ** direnç takılır.

## TFT ekran (1.8" ST7735)

| TFT | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| CS | GPIO27 |
| RESET | GPIO25 |
| A0 (DC) | GPIO26 |
| SDA (MOSI) | GPIO23 |
| SCK | GPIO18 |
| LED | 220 Ω üzerinden 3V3 |

TFT'deki **SDA**, BH1750'nin SDA hattı değildir; ikisini birleştirme. SD kart uçları boş kalır.

## LED

GPIO19 → 330 Ω (veya 220 Ω) → LED'in uzun bacağı. Kısa bacak GND'ye gider.

## Röle, fan ve pompa

Röle girişleri **LOW ile açılır**. Karttaki **sarı jumper çıkarılmış** olmalıdır; takılı kalırsa 5 V ile 3,3 V hatları birleşir.

| Röle kartı | Bağlantı |
|---|---|
| JD-VCC | Adaptör +5 V |
| VCC (dörtlü grupta) | ESP32 3V3 |
| GND | Ortak GND |
| IN1 | GPIO16 (pompa) |
| IN2 | GPIO17 (fan) |

| Klemens | Fan (2. kanal) | Pompa (1. kanal) |
|---|---|---|
| COM (orta) | Adaptör +5 V | Adaptör +5 V |
| NO | Fanın kırmızı kablosu | Pompanın kırmızı kablosu |
| NC | Boş | Boş |
| Siyah kablo | Ortak GND | Ortak GND |

Pompayı susuz çalıştırma. Hortumun ucunu depodaki su seviyesinden yukarıda tut; yoksa pompa dursa da su akar. Kartları ve adaptörü suyun üstünde, sıçramayacak bir yerde tut. Pompa 5 V ile denendi, ancak gerilim ve akım değerleri ürün bilgisinden doğrulanmadı. Pompanın uçlarına ters paralel bir koruma diyodu (çizgili ucu + tarafa) eklenmesi önerilir; şu anki devrede yok.

## Besleme

| Parça | En yüksek akım (yaklaşık) |
|---|---|
| ESP32 | 0,5 A (Wi-Fi anlık tepe) |
| ESP32-CAM | 0,3 A |
| İki röle bobini | 0,15 A |
| Fan | 0,1 A (etiketinden) |
| Ekran ve LED | 0,06 A |
| Pompa | 0,2 A civarı (tahmin, ölçülmedi) |
| **Toplam** | **yaklaşık 1,3 A; adaptör 2 A** |

| Adaptör | Nereye |
|---|---|
| +5 V | ESP32 **VIN**, röle **JD-VCC**, röle **COM** uçları |
| − | Ortak GND |

- 1000 µF kondansatör 5 V ile GND arasına takılır; şeritli bacak GND'ye gider. Ters takma.
- **Fan ve pompanın +5 V ve GND kablolarını breadboard'dan geçirme, doğrudan adaptörün ucundaki klemense bağla.** Benzetimde, gevşek breadboard temasında pompa kalkarken ortak hat 4,0–4,2 V'a düştü; ayrı kabloyla 4,35–4,4 V'ta kaldı. Bu tür düşüşler kartı yeniden başlatabilir veya ekranı bozabilir. Kondansatör tek başına yetmez.
- Adaptörün +5 V hattını **3V3 pinine veya sensörlerin 3,3 V hattına bağlama**.
- Kesilmiş adaptör kablosunda artı ve eksiyi bağlamadan önce ölç; kablo rengine güvenme.
- USB ile kod yüklerken adaptörü prizden çek ve VIN'e gelen kabloyu ayır. İkisini aynı anda kullanma.
