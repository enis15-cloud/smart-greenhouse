# Kamera ve bitki takibi

ESP32-CAM fotoğrafı çeker, bilgisayardaki program bitkiyi arka plandan ayırıp ölçer. Kamera ile ana kart arasında kablo yoktur; aynı Wi-Fi ağında birbirlerini bulurlar.

## 1. Kamera programını yükle

![Uno ile yükleme](adim-4-kamera-yukleme.png)

- `SeraKamera` klasöründe `secrets.example.h` dosyasını `secrets.h` adıyla kopyala, Wi-Fi bilgilerini yaz.
- Arduino IDE'de kart: **AI Thinker ESP32-CAM**. Ek kütüphane gerekmez.
- **4,7 kΩ ve 10 kΩ dirençleri atlama.** Uno'nun sinyali 5 V, kameranınki 3,3 V'tur. 4,7 kΩ direnç tekse, sera devresinin enerjisi kesikken DS18B20'ninkini ödünç al ve sonra geri tak.
- 1 kΩ + 2 kΩ kullanma: Uno R3'ün iç direnciyle birlikte sinyal çok zayıf kalabilir.
- `Connecting......` yazıp kalırsa: IO0–GND kablosunu kontrol et, yazı çıkarken RST düğmesine bas.
- USB aşırı akım uyarısı veren FT232 kartını kullanma.

Yükleme bitince kamerayı [4. adımdaki](baglanti.md) gibi 5 V hattına bağla.

## 2. Kamerayı yerleştir

- Kamera ve saksı **sabit** kalsın. Yerleri oynarsa bitkiyi yeniden tanıtmak gerekir.
- Arkaya düz, mat ve **yeşil olmayan** bir yüzey koy (beyaz veya gri karton iyi olur).
- Bitkinin büyümesi için kadrajda boşluk bırak. Yapraklar görüntüde ne kadar büyük olursa ölçüm o kadar doğru olur.

## 3. Takip programını aç

Bilgisayarda Python 3 kurulu olmalı. `bitki-takip` klasöründe **`Baslat.bat`** dosyasına çift tıkla. Tarayıcıda `http://localhost:8000` açılır.

Ana karta ulaşılamadığını yazarsa, TFT'nin sağ üstündeki IP adresini **Ayarlar** bölümüne gir.

## 4. Bitkiyi tanıt (kalibrasyon)

1. **Bitkiyi tanıt** düğmesine bas.
2. Farklı yaprakların ortasına 3–6 kez tıkla.
3. Saksı veya arkadaki yeşil şeyler karışıyorsa, sürükleyerek bitkinin etrafına bir çerçeve çiz.
4. **Kaydet** de. Mor çizgi yaprakların çevresini izlemeli. İzlemiyorsa tekrarla.

Program sonra 30 dakikada bir 5 fotoğraf alıp ortalamasını ölçer. Kayıtlar `bitki-takip/kayitlar` klasörüne yazılır; `olcumler.csv` Excel'de açılır. Karanlıkta ölçüm yapılmaz.

Bitkinin iyi gelişip gelişmediğine karar vermez; yalnızca görünen değişimi ölçer.

## Ne kadar doğru?

Yöntem gerçek bitki fotoğraflarıyla ayarlandı ve denendi. Fotoğraflar önce ESP32-CAM kalitesine düşürüldü: 800×600, bulanıklık, gürültü, renk ve ışık kayması, JPEG sıkıştırması. Kendi kameranla henüz denenmedi.

| Bitki | Alan hatası (ortalama) | Ölçümden ölçüme oynama | Boy hatası |
|---|---|---|---|
| Geniş yapraklı, üstten (Arabidopsis, 4 fotoğraf) | en çok %2 | ±%1–3 | %1'in altında |
| İnce yapraklı, yandan (Setaria, 4 günlük seri) | %0–8 fazla | ±%5–10 | %0–4 |
| Sorgum, yandan (kontrol) | %2 | ±%8 | %10 (kuruyan ince uçlar) |

- **Büyüme:** Setaria'da 3 günde gerçek artış %43, ölçülen ortalama %54 (±13 puan). Yön doğru, ince yaprakta miktar abartılı.
- **Sararma:** Arabidopsis fotoğraflarında yaprakların %10, %25 ve %50'si yapay olarak sarartıldı; %9, %22–23 ve %46–47 ölçüldü.

Tek bir ölçüme değil, günler içindeki eğilime bak.

Fotoğraflar: Donald Danforth Plant Science Center, PlantCV eğitim verileri (CC BY 4.0).
