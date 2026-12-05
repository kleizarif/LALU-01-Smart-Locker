#include <Arduino.h>
#include <ESP32QRCodeReader.h>

// Inisialisasi QR Code Reader untuk model kamera AI-Thinker (ESP32-CAM)
ESP32QRCodeReader reader(CAMERA_MODEL_AI_THINKER);

// Pin LED Flash (blitz putih depan) & LED Indikator (merah kecil belakang)
#define FLASH_LED_PIN 4       // Flash LED putih depan (Active-HIGH: LOW = Mati)
#define LED_BUILTIN_PIN 33    // LED merah kecil belakang (Active-LOW: LOW = Nyala)

// Variabel untuk mencegah pembacaan ganda berturut-turut (Debounce / Cooldown)
String lastScannedNIM = "";
unsigned long lastScanTime = 0;
const unsigned long SCAN_COOLDOWN_MS = 3000; // Jeda 3 detik untuk kartu yang sama

/**
 * Fungsi helper untuk mengekstrak 15 digit angka NIM dari hasil scan QR code.
 * Mampu membaca jika payload langsung berupa 15 digit angka,
 * maupun jika 15 digit angka tersebut berada di dalam teks atau URL.
 */
String extractNIM(String rawPayload) {
  rawPayload.trim();

  // Kasus 1: Payload tepat 15 karakter dan seluruhnya adalah angka
  if (rawPayload.length() == 15) {
    bool allDigits = true;
    for (size_t i = 0; i < 15; i++) {
      if (!isDigit(rawPayload.charAt(i))) {
        allDigits = false;
        break;
      }
    }
    if (allDigits) return rawPayload;
  }

  // Kasus 2: Payload berupa teks/URL panjang, cari 15 digit angka berturut-turut
  int digitCount = 0;
  int startIndex = -1;
  for (size_t i = 0; i < rawPayload.length(); i++) {
    if (isDigit(rawPayload.charAt(i))) {
      if (digitCount == 0) startIndex = i;
      digitCount++;
      if (digitCount == 15) {
        // Pastikan karakter setelahnya bukan angka
        if (i + 1 == rawPayload.length() || !isDigit(rawPayload.charAt(i + 1))) {
          return rawPayload.substring(startIndex, startIndex + 15);
        } else {
          digitCount = 0;
          startIndex = -1;
        }
      }
    } else {
      digitCount = 0;
      startIndex = -1;
    }
  }

  return "";
}

/**
 * Task FreeRTOS untuk mendengarkan dan memproses hasil pemindaian kamera
 */
void onQrCodeTask(void *pvParameters) {
  struct QRCodeData qrCodeData;

  while (true) {
    // Mengecek apakah kamera mendeteksi QR Code (timeout 100ms)
    if (reader.receiveQrCode(&qrCodeData, 100)) {
      if (qrCodeData.valid) {
        String rawPayload = String((const char *)qrCodeData.payload);
        rawPayload.trim();

        // Cetak log apa yang dilihat oleh kamera
        Serial.print("[DETEKSI] QR Terbaca: ");
        Serial.println(rawPayload);

        String nim = extractNIM(rawPayload);
        unsigned long currentMillis = millis();

        // Validasi: hanya proses jika berhasil mengekstrak 15 digit NIM
        if (nim.length() == 15) {
          if (nim != lastScannedNIM || (currentMillis - lastScanTime >= SCAN_COOLDOWN_MS)) {
            lastScannedNIM = nim;
            lastScanTime = currentMillis;

            // Kedipkan LED indikator merah kecil sebentar di belakang
            digitalWrite(LED_BUILTIN_PIN, LOW);

            // Kirim pesan log sukses dan kirim NIM bersih untuk DevKit V1
            Serial.println("[SUKSES] 15-Digit NIM Valid!");
            Serial.println(nim);
            Serial.flush();

            delay(150);
            digitalWrite(LED_BUILTIN_PIN, HIGH);
          }
        } else {
          Serial.println("[PERINGATAN] QR terbaca, tetapi bukan 15 digit angka NIM!");
        }
      } else {
        Serial.println("[GAGAL] QR terdeteksi tapi buram/rusak (decode error).");
      }
    }
    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}

void setup() {
  // Inisialisasi UART Serial (Baudrate 115200)
  Serial.begin(115200);

  // 1. MATIKAN LAMPU FLASH PUTIH DEPAN (GPIO 4)
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  // 2. Inisialisasi LED merah kecil di belakang board (Default OFF)
  pinMode(LED_BUILTIN_PIN, OUTPUT);
  digitalWrite(LED_BUILTIN_PIN, HIGH);

  // Inisialisasi driver kamera dan modul QR code reader
  reader.setup();
  reader.beginOnCore(1); // Jalankan pemrosesan citra kamera di Core 1

  // Pastikan flash LED tetap mati setelah kamera setup
  digitalWrite(FLASH_LED_PIN, LOW);

  // Buat FreeRTOS Task khusus untuk listener QR Code
  xTaskCreate(
    onQrCodeTask,
    "onQrCode",
    8 * 1024,
    NULL,
    4,
    NULL
  );

  Serial.println();
  Serial.println("============================================");
  Serial.println("  ESP32-CAM QR Scanner Siap! (Flash OFF)   ");
  Serial.println("  Arahkan QR Code KTM ke lensa kamera...   ");
  Serial.println("============================================");
}

void loop() {
  // Pastikan flash tetap mati di loop
  digitalWrite(FLASH_LED_PIN, LOW);
  vTaskDelay(1000 / portTICK_PERIOD_MS);
}
