#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Definisi PIN SPI Master standar di STM32 BluePill (SPI1)
#define PIN_MOSI PA7
#define PIN_MISO PA6
#define PIN_SCLK PA5
#define PIN_CS   PA4

// Inisialisasi LCD I2C (Alamat umumnya 0x27, ukuran 16 kolom x 2 baris)
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Serial.begin(115200);
  
  // Mengaktifkan I2C standar STM32 BluePill (SCL = PB6, SDA = PB7)
  Wire.begin(); 
  
  // Inisialisasi Layar LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("STM32 MASTER SPI");
  delay(2000);
  lcd.clear();

  // Konfigurasi Pin Chip Select (CS) SPI
  pinMode(PIN_CS, OUTPUT);
  digitalWrite(PIN_CS, HIGH); // Set HIGH agar posisi stand-by

  // Mengaktifkan SPI Master
  SPI.begin();
  // Set kecepatan 1 MHz, Mode SPI 0 (Sesuai dengan konfigurasi ESP32)
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0)); 
  
  Serial.println("STM32 SPI Master Siap...");
}

void loop() {
  // Data teks yang akan dikirim ke ESP32 (Panjang wajib 13 karakter/byte)
  const char *dataKirim = "PANJI GANTENG";
  uint8_t txBuffer[13];
  memcpy(txBuffer, dataKirim, 13);
  
  uint8_t rxBuffer[13] = {0};

  // Mulai kirim data: Tarik pin CS ke LOW
  digitalWrite(PIN_CS, LOW);
  delayMicroseconds(50); // Beri jeda mikro-detik agar ESP32 bersiap membaca

  // Kirim data sekaligus terima balasan dari ESP32 (Duplex)
  for(int i = 0; i < 13; i++) {
    rxBuffer[i] = SPI.transfer(txBuffer[i]);
    delayMicroseconds(20); // Jeda tipis antar byte agar buffer ESP32 tidak meluber
  }

  // Selesai kirim data: Kembalikan pin CS ke HIGH
  digitalWrite(PIN_CS, HIGH);

  // Ubah biner buffer balasan menjadi teks String C++ yang aman dicetak
  char balasanESP[14];
  memcpy(balasanESP, rxBuffer, 13);
  balasanESP[13] = '\0'; // Penutup string null terminator

  // Tampilkan data pengiriman & balasan ke Layar LCD 16x2
  lcd.setCursor(0, 0);
  lcd.print("TX: PANJI GANTENG"); 
  
  lcd.setCursor(0, 1);
  lcd.print("RX: ");
  lcd.print(balasanESP); // Ini akan memunculkan "ESP32_REPLY__" jika ESP32 merespons

  // Tampilkan juga ke Serial Monitor PC untuk mempermudah pengecekan
  Serial.print("Data Terkirim: "); Serial.println(dataKirim);
  Serial.print("Balasan ESP32: "); Serial.println(balasanESP);
  Serial.println("-------------------------");

  delay(2000); // Kirim ulang paket data setiap 2 detik sekali
}