#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Inisialisasi LCD 16x2 dengan alamat I2C 0x27
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Definisi Pin HC-SR04
const int pinTrig = 5;
const int pinEcho = 18;

// --- KONFIGURASI MOVING AVERAGE ---
const int JUMLAH_SAMPEL = 10; // Semakin besar, semakin stabil, tapi sedikit lambat merespon perubahan cepat
int riwayatJarak[JUMLAH_SAMPEL]; // Array untuk menyimpan data jarak
int indeksSekarang = 0;          // Menandai posisi data terbaru di array
long totalJarak = 0;             // Variabel penampung jumlah total untuk rata-rata

// Fungsi untuk membaca jarak mentah dari sensor
int bacaJarakMentah() {
  digitalWrite(pinTrig, LOW);
  delayMicroseconds(2);
  
  digitalWrite(pinTrig, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrig, LOW);
  
  long durasi = pulseIn(pinEcho, HIGH, 30000); // Timeout 30ms jika tidak ada pantulan
  
  // Jika timeout (durasi = 0), anggap di luar jangkauan (misal dikasih batas 400cm)
  if (durasi == 0) {
    return 400; 
  }
  
  return durasi * 0.034 / 2;
}

void setup() {
  Serial.begin(115200);
  
  pinMode(pinTrig, OUTPUT);
  pinMode(pinEcho, INPUT);
  
  lcd.init();
  lcd.backlight(); 
  
  // Isi seluruh array riwayat dengan pembacaan awal agar rata-rata tidak mulai dari 0
  int jarakAwal = bacaJarakMentah();
  for (int i = 0; i < JUMLAH_SAMPEL; i++) {
    riwayatJarak[i] = jarakAwal;
    totalJarak += jarakAwal;
  }
  
  lcd.setCursor(0, 0);
  lcd.print("  ESP32 Filter  ");
  lcd.setCursor(0, 1);
  lcd.print(" Moving Average ");
  delay(2000);
  lcd.clear();
}

void loop() {
  // 1. Baca jarak mentah saat ini
  int jarakMentah = bacaJarakMentah();
  
  // Belajar membatasi noise ekstrim (pilihan tambahan):
  // Jika sensor tiba-tiba membaca > 400cm atau < 2cm (di luar kemampuan sensor), abaikan pembacaan ini
  if (jarakMentah >= 2 && jarakMentah <= 400) {
    
    // 2. Terapkan Algoritma Moving Average
    // Kurangi totalJarak dengan data terlama yang akan dibuang
    totalJarak = totalJarak - riwayatJarak[indeksSekarang];
    
    // Masukkan data baru ke dalam array
    riwayatJarak[indeksSekarang] = jarakMentah;
    
    // Tambahkan data baru ke totalJarak
    totalJarak = totalJarak + riwayatJarak[indeksSekarang];
    
    // Geser indeks untuk data berikutnya (kembali ke 0 jika sudah penuh)
    indeksSekarang = (indeksSekarang + 1) % JUMLAH_SAMPEL;
  }
  
  // 3. Hitung nilai rata-rata bergerak
  int jarakStabil = totalJarak / JUMLAH_SAMPEL;
  
  // Tampilkan perbandingan di Serial Monitor untuk melihat efek filternya
  Serial.print("Mentah: "); Serial.print(jarakMentah);
  Serial.print(" cm | Stabil (Avg): "); Serial.print(jarakStabil);
  Serial.println(" cm");
  
  // Tampilkan hasil yang stabil ke LCD 16x2
  lcd.setCursor(0, 0);
  lcd.print("Jarak Terfilter ");
  
  lcd.setCursor(0, 1);
  lcd.print("Jarak: ");
  lcd.print(jarakStabil);
  lcd.print(" cm     "); // Spasi sisa untuk menghapus angka sebelumnya
  
  // Jeda pembacaan (bisa dipercepat karena nilainya sudah diredam filter)
  delay(100);
}