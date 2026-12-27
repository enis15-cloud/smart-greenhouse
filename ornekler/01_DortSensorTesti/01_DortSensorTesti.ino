#include <Wire.h>
#include <BH1750.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>

constexpr int TOPRAK_SICAKLIK_PIN = 32;
constexpr int TOPRAK_NEM_PIN = 34;
constexpr int DHT_PIN = 33;

OneWire oneWire(TOPRAK_SICAKLIK_PIN);
DallasTemperature toprakSicaklikSensoru(&oneWire);
BH1750 isikSensoru;
DHT dht(DHT_PIN, DHT11);

bool isikHazir = false;

void setup() {
  Serial.begin(115200);

  toprakSicaklikSensoru.begin();
  dht.begin();

  analogReadResolution(12);
  pinMode(TOPRAK_NEM_PIN, INPUT);

  Wire.begin(21, 22);
  isikHazir = isikSensoru.begin(
    BH1750::CONTINUOUS_HIGH_RES_MODE,
    0x23,
    &Wire
  );

  Serial.println("Dort sensor testi basliyor.");
  Serial.print("Bulunan DS18B20 sayisi: ");
  Serial.println(toprakSicaklikSensoru.getDeviceCount());

  if (isikHazir) {
    Serial.println("BH1750 bulundu.");
  } else {
    Serial.println("BH1750 bulunamadi!");
  }

  // DHT11'in ilk ölçümüne hazırlanması için bekle.
  delay(2000);
}

void loop() {
  // DS18B20: toprak sıcaklığı
  toprakSicaklikSensoru.requestTemperatures();
  float toprakSicakligi =
    toprakSicaklikSensoru.getTempCByIndex(0);

  // Kapasitif sensör: ham toprak nemi
  long toplam = 0;
  for (int i = 0; i < 20; i++) {
    toplam += analogRead(TOPRAK_NEM_PIN);
    delay(5);
  }
  int toprakNemHam = toplam / 20;

  // DHT11: hava sıcaklığı ve bağıl nem
  float havaNemi = dht.readHumidity();
  float havaSicakligi = dht.readTemperature();

  Serial.println("------------------------------");

  Serial.print("Toprak sicakligi: ");
  if (toprakSicakligi == DEVICE_DISCONNECTED_C) {
    Serial.println("OKUNAMADI");
  } else {
    Serial.print(toprakSicakligi, 2);
    Serial.println(" C");
  }

  Serial.print("Toprak nemi HAM: ");
  Serial.println(toprakNemHam);

  if (isnan(havaNemi) || isnan(havaSicakligi)) {
    Serial.println("DHT11 okunamadi! Baglantiyi kontrol et.");
  } else {
    Serial.print("Hava sicakligi: ");
    Serial.print(havaSicakligi, 1);
    Serial.println(" C");

    Serial.print("Hava bagil nemi: %");
    Serial.println(havaNemi, 1);
  }

  Serial.print("Isik: ");
  if (isikHazir) {
    float lux = isikSensoru.readLightLevel();

    if (lux >= 0) {
      Serial.print(lux, 1);
      Serial.println(" lx");
    } else {
      Serial.println("OKUNAMADI");
    }
  } else {
    Serial.println("SENSOR BULUNAMADI");
  }

  // DHT11'i çok sık okumamak için bekle.
  delay(2000);
}
