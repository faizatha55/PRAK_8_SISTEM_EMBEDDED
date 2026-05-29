#include <Arduino.h>
#include <SPI.h>

// Definisi PIN SPI Slave di ESP32
#define PIN_MOSI 23
#define PIN_MISO 19
#define PIN_SCLK 18
#define PIN_CS   5

uint32_t totalTransaksi = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Konfigurasi PIN SPI ESP32 sebagai Slave Mode
  pinMode(PIN_CS, INPUT);
  pinMode(PIN_SCLK, INPUT);
  pinMode(PIN_MOSI, INPUT);
  pinMode(PIN_MISO, OUTPUT);

  // Inisialisasi SPI internal ESP32
  SPI.begin(PIN_SCLK, PIN_MISO, PIN_MOSI, PIN_CS);

  Serial.println("=== ESP32 SPI SLAVE (READY) ===");
}

void loop() {
  uint8_t rxBuffer[13] = {0};
  // Teks balasan wajib 13 byte pas
  const char *pesanBalasan = "ESP32_REPLY__"; 
  uint8_t txBuffer[13];
  memcpy(txBuffer, pesanBalasan, 13);

  // Cek apakah CS ditarik ke LOW oleh STM32 Master
  if (digitalRead(PIN_CS) == LOW) {
    
    // Ambil string dari master, sekalian isi jalur MISO dengan teks balasan
    for (size_t i = 0; i < 13; ++i) {
      rxBuffer[i] = SPI.transfer(txBuffer[i]);
    }

    totalTransaksi++;

    // Konversi hasil ke string teks
    char teksDiterima[14];
    memcpy(teksDiterima, rxBuffer, 13);
    teksDiterima[13] = '\0'; 

    // Cetak log ke Serial Monitor untuk debugging
    Serial.print("[#"); Serial.print(totalTransaksi);
    Serial.print("] Diterima dari STM32: ");
    Serial.println(teksDiterima);

    // Kunci program selama CS masih ditekan LOW oleh Master
    while (digitalRead(PIN_CS) == LOW);
  }
}