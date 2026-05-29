#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Definisi PIN SPI di ESP32 (VSPI Default)
static const uint8_t PIN_SPI_CS = 5;
static const SPISettings SPI_CONFIG(1000000, MSBFIRST, SPI_MODE0);

// Inisialisasi LCD 16x2 (Alamat I2C umumnya 0x27)
LiquidCrystal_I2C lcd(0x27, 16, 2);

uint32_t totalTransaksi = 0;

void printPacket(const char *label, const uint8_t *data, size_t length) {
  Serial.print(label);
  Serial.print(": ");
  for (size_t i = 0; i < length; ++i) {
    if (data[i] < 16) Serial.print('0');
    Serial.print(data[i], HEX);
    if (i + 1 < length) Serial.print(' ');
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Inisialisasi LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("ESP32 SPI MASTER");
  
  // Inisialisasi Pin CS
  pinMode(PIN_SPI_CS, OUTPUT);
  digitalWrite(PIN_SPI_CS, HIGH);

  // Mulai SPI Master
  SPI.begin(18, 19, 23, 5); // SCLK, MISO, MOSI, SS

  Serial.println("=== ESP32 SPI MASTER ===");
  Serial.println("Status: Mengirim data ke STM32 Slave...");
  delay(1000);
  lcd.clear();
}

void loop() {
  const char *pesankirim = "OTOMASI";
  size_t panjangData = 7; // "OTOMASI" = 7 Karakter

  uint8_t txBuffer[7];
  uint8_t rxBuffer[7];

  // Salin string teks ke Buffer TX
  memcpy(txBuffer, pesankirim, panjangData);
  memset(rxBuffer, 0, sizeof(rxBuffer));

  // Mulai komunikasi SPI
  SPI.beginTransaction(SPI_CONFIG);
  digitalWrite(PIN_SPI_CS, LOW);

  for (size_t i = 0; i < panjangData; ++i) {
    rxBuffer[i] = SPI.transfer(txBuffer[i]);
  }

  digitalWrite(PIN_SPI_CS, HIGH);
  SPI.endTransaction();

  totalTransaksi++;

  // Konversi data balasan dari STM32 (rxBuffer) menjadi string agar aman dicetak
  char balasanString[8];
  memcpy(balasanString, rxBuffer, 7);
  balasanString[7] = '\0'; // Penutup string C++

  // Tampilkan ke LCD 16x2
  lcd.setCursor(0, 0);
  lcd.print("TX: ");
  lcd.print(pesankirim);
  lcd.print(" (#");
  lcd.print(totalTransaksi);
  lcd.print(")  "); // Spasi sisa untuk hapus karakter lama

  lcd.setCursor(0, 1);
  lcd.print("RX: ");
  lcd.print(balasanString);
  lcd.print("       ");

  // Log ke Serial Monitor
  Serial.println("--- Transaksi SPI ---");
  Serial.print("Data Terkirim : "); Serial.println(pesankirim);
  printPacket("Data TX (Hex)", txBuffer, panjangData);
  printPacket("Data RX (Hex)", rxBuffer, panjangData);
  Serial.print("Data Balasan  : "); Serial.println(balasanString);
  Serial.println();

  delay(1000);
}