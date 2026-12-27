const int ROLE1 = 16;
const int ROLE2 = 17;

// GND ile tetiklendiği için:
// LOW = açık, HIGH = kapalı
void setup() {
  // pinMode'dan once digitalWrite ESP32 3.x'te yok sayilir; gpio_set_level gerekir.
  gpio_set_level((gpio_num_t)ROLE1, HIGH);
  gpio_set_level((gpio_num_t)ROLE2, HIGH);

  pinMode(ROLE1, OUTPUT);
  pinMode(ROLE2, OUTPUT);
}

void loop() {
  // Birinci röle
  digitalWrite(ROLE1, LOW);
  delay(2000);
  digitalWrite(ROLE1, HIGH);
  delay(1000);

  // İkinci röle
  digitalWrite(ROLE2, LOW);
  delay(2000);
  digitalWrite(ROLE2, HIGH);
  delay(1000);
}
