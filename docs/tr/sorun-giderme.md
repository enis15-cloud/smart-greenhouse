# Sorun giderme

Bu listede yapım sırasında karşılaşılan sorunlar var.

| Belirti | Bak / yap |
|---|---|
| Bilgisayar kartı görmüyor | CP210x USB sürücüsünü kur, sonra Arduino IDE'de yeni çıkan COM portunu seç. |
| `OneWire.h: No such file or directory` | Eksik kütüphaneyi kütüphane yöneticisinden kur. |
| `secrets.h yok` hatası | `secrets.example.h` dosyasını `secrets.h` adıyla kopyala. |
| Yükleme yarıda kesiliyor (`Serial data stream stopped`, `No more data to read`) | Başka bir USB portu dene; bu projede sorun böyle çözüldü. Yükleme hızı 115200 olsun. |
| Windows "USB aşırı akım" uyarısı veriyor | Hemen çıkar. Kısa devre veya arızalı parça olabilir; başka portlarda deneme. Bu projede bir FT232 kartı tek başına takılıyken de bu uyarıyı verdi ve kullanımdan çıkarıldı. |
| Panel adresi görünmüyor | Seri Monitör açıkken EN düğmesine bas ve 15-20 saniye bekle. Ağ 2,4 GHz olmalı. |
| Fan veya pompa, röle kapalıyken çalışıyor | Kırmızı kablo NC'ye bağlıdır. Enerjiyi kesip aynı grubun NO ucuna taşı. |
| Fan yerine pompa çalışıyor | Fan IN2 / GPIO17, pompa IN1 / GPIO16 olmalı. |
| Kart açılırken fan veya pompa kısa süre çalışıyor | ESP32 3.x sürümünde `pinMode`'dan önce yazılan `digitalWrite` yok sayılır ve LOW ile açılan röle açılışta çeker. Bu depodaki kodlarda `gpio_set_level` ile düzeltildi. |
| TFT aydınlanıyor ama mavi veya benekli kalıyor | Önce web panelindeki **TFT ekranı yeniden başlat** düğmesini dene. Düzelirse sorun açılıştaki beslemedir. Düzelmezse SCK, SDA, CS, A0 ve RESET kablolarını değiştir ve `02_TftTesti` ile dene. |
| LED sürekli yanıp sönüyor | LED ışığı BH1750'ye vuruyordur. LED'i sensörden uzağa çevir. |
| Kamera başlatılamadı (`0x105` gibi) | Kameranın şerit kablosunu yerine oturt, kilidini kapat; 5 V beslemeyi kontrol et. |
| Panelde "Kamera bağlı değil" | Kamera ile ana kart aynı Wi-Fi'de olmalı. Kameranın RST düğmesine bas ve 30 saniye bekle. IO0–GND kablosu takılı kaldıysa program başlamaz. |
| Takip programı ana karta ulaşamıyor | TFT'de yazan IP adresini programın Ayarlar bölümüne yaz. |
| Panelde "su verildi ama nem artmadı" | Üç sulamadan sonra nem yükselmemiş. Depo boş, hortum çıkmış, sensör suyun değmediği yerde ya da sulama süresi saksıya göre kısa olabilir. Düzelt, sonra **Kontrol ettim, kilidi aç** düğmesine bas. |
| Panelde "Sensör toprakta görünmüyor" | Sensör havada ya da toprak tamamen kurumuş. Sensörü toprağa batır; toprak çok kuruysa bir kez elle sula. |
| Pompa durduğu halde su akıyor | Hortumun ucu su seviyesinden aşağıda. Yukarı kaldır. |
| Pompa veya fan çalışınca kart yeniden başlıyor ya da ekran bozuluyor | 5 V hattı düşüyor. Fan ve pompanın kablolarını breadboard yerine doğrudan adaptörün ucuna bağla, gevşek kabloları değiştir. |
