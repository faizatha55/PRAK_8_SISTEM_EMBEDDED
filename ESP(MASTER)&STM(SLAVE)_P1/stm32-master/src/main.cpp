#include <Arduino.h>
#include <SPI.h>

// Definisikan Pin SPI1 bawaan STM32 Blue Pill
// PA4 = NSS (CS), PA5 = SCK, PA6 = MISO, PA7 = MOSI

void setup() {
  Serial.begin(115200);
  delay(1000);

  // 1. Konfigurasi PIN SPI1 sebagai Slave Mode
  pinMode(PA4, INPUT);  // NSS (CS) dipasang sebagai input dari Master
  pinMode(PA5, INPUT);  // SCK sebagai input clock
  pinMode(PA7, INPUT);  // MOSI sebagai input data
  pinMode(PA6, OUTPUT); // MISO sebagai output data ke Master

  // 2. Aktifkan Hardware Periferal SPI1 pada Register STM32
  // Kita mulai SPI instans standar terlebih dahulu
  SPI.begin(); 
  
  // Mengakses register kontrol untuk memaksa periferal menjadi Slave secara hardware
  SPI1->CR1 &= ~(SPI_CR1_MSTR);                 // Hapus bit Master -> Otomatis beralih ke Slave Mode
  SPI1->CR1 &= ~(SPI_CR1_CPOL | SPI_CR1_CPHA);  // Set ke SPI Mode 0
  SPI1->CR1 |= SPI_CR1_SPE;                     // Pastikan Periferal SPI dalam kondisi Enable (Aktif)

  Serial.println("=== STM32 SPI SLAVE ===");
  Serial.println("Status: Siap menerima string dari ESP32 Master");
}

void loop() {
  uint8_t rxBuffer[7] = {0};
  // Balasan dari STM32 ke ESP32 (Harus pas 7 Byte)
  const char *pesanBalasan = "REPLY77"; 
  uint8_t txBuffer[7];
  memcpy(txBuffer, pesanBalasan, 7);

  // Tunggu CS Pin ditarik ke LOW oleh ESP32 Master
  if (digitalRead(PA4) == LOW) {
    
    // Ambil data 7 byte berturut-turut dari master
    for (size_t i = 0; i < 7; ++i) {
      // Tunggu sampai buffer register penerima isi (RXNE = Receive Buffer Not Empty)
      while (!(SPI1->SR & SPI_SR_RXNE)) {
        if (digitalRead(PA4) == HIGH) return; // Proteksi jika master tiba-tiba membatalkan transmisi
      }
      
      // Baca byte masuk
      rxBuffer[i] = SPI1->DR;
      
      // Tunggu sampai buffer pengirim kosong (TXE = Transmit Buffer Empty)
      while (!(SPI1->SR & SPI_SR_TXE));
      // Isi baris pengiriman untuk byte selanjutnya ke master
      SPI1->DR = txBuffer[i];
    }

    // Ubah hasil biner menjadi teks string teratur
    char teksDiterima[8];
    memcpy(teksDiterima, rxBuffer, 7);
    teksDiterima[7] = '\0'; // Null-terminator agar aman sebagai string teks

    // Cetak hasil ke serial monitor STM32
    Serial.println("--- Data Masuk dari ESP32 ---");
    Serial.print("Teks String : ");
    Serial.println(teksDiterima);
    
    Serial.print("RAW HEX     : ");
    for(int i = 0; i < 7; i++){
      Serial.print(rxBuffer[i], HEX);
      Serial.print(" ");
    }
    Serial.println("\n");
    
    // Tunggu sampai CS kembali HIGH (transmisi selesai) sebelum siap menerima paket berikutnya
    while(digitalRead(PA4) == LOW); 
  }
}