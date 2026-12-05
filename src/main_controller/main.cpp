#include <Arduino.h>
#include <Keypad.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include "prodi_ub.h"

// =========================================================================
// KONFIGURASI WIFI & GOOGLE SHEETS WEB APP
// Ganti dengan nama Hotspot HP (2.4 GHz) dan password yang digunakan
// =========================================================================
const char* WIFI_SSID     = "NAMA_WIFI";
const char* WIFI_PASSWORD = "PASSWORD_WIFI";

const char* GOOGLE_SCRIPT_URL = "URL_WEB_APP_APPS_SCRIPT_ANDA";

// Inisialisasi LCD (alamat 0x27, ukuran 16x2)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Konfigurasi UART Serial2 untuk komunikasi dengan ESP32-CAM
#define CAM_RX_PIN 25  // GPIO 25 (RX2) -> Terhubung ke pin TX (U0T) ESP32-CAM
#define CAM_TX_PIN 26  // GPIO 26 (TX2) -> Terhubung ke pin RX (U0R) ESP32-CAM

// Konfigurasi Keypad 4x4
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'D','C','B','A'},
  {'#','9','6','3'},
  {'0','8','5','2'},
  {'*','7','4','1'}
};

byte rowPins[ROWS] = {19, 18, 5, 17};
byte colPins[COLS] = {16, 4, 15, 23};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// =========================================================================
// KONFIGURASI RELAY / SOLENOID (2 LOKER)
// Loker 1 = GPIO 13
// Loker 2 = GPIO 14
// =========================================================================
const int NUM_LOCKERS = 2;
const int relayPins[NUM_LOCKERS] = {13, 14}; 

// Status data penyimpanan helm untuk masing-masing loker (indeks 0 = Loker 1, indeks 1 = Loker 2)
bool lockerOccupied[NUM_LOCKERS] = {false, false};
String lockerKTM[NUM_LOCKERS]    = {"", ""};
String lockerProdi[NUM_LOCKERS]  = {"", ""};

// Penyimpanan Non-Volatil (Flash NVS) agar status loker tetap aman saat listrik mati/dicabut
Preferences prefs;

void simpanStatusLoker(int idx) {
  if (idx < 0 || idx >= NUM_LOCKERS) return;
  prefs.begin("loker_nvs", false);
  prefs.putBool(("occ" + String(idx)).c_str(), lockerOccupied[idx]);
  prefs.putString(("ktm" + String(idx)).c_str(), lockerKTM[idx]);
  prefs.putString(("prodi" + String(idx)).c_str(), lockerProdi[idx]);
  prefs.end();
}

void muatStatusLoker() {
  prefs.begin("loker_nvs", true);
  for (int i = 0; i < NUM_LOCKERS; i++) {
    lockerOccupied[i] = prefs.getBool(("occ" + String(i)).c_str(), false);
    lockerKTM[i]      = prefs.getString(("ktm" + String(i)).c_str(), "");
    lockerProdi[i]    = prefs.getString(("prodi" + String(i)).c_str(), "");
    if (lockerOccupied[i] && lockerKTM[i].length() != 15) {
      lockerOccupied[i] = false;
      lockerKTM[i]      = "";
      lockerProdi[i]    = "";
    }
  }
  prefs.end();
}

// =========================================================================
// ANTREAN PENGIRIMAN DATA KE GOOGLE SHEETS (BACKGROUND TASK)
// =========================================================================
struct SheetLogData {
  char nim[20];
  char prodi[64];
  int loker;
  bool isScan2; // false = Menaruh Helm (Scan 1), true = Mengambil Helm (Scan 2)
};

QueueHandle_t sheetQueue = NULL;

String urlEncode(const String& str) {
  String encoded = "";
  const char* hex = "0123456789ABCDEF";
  for (size_t i = 0; i < str.length(); i++) {
    char c = str.charAt(i);
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else if (c == ' ') {
      encoded += "%20";
    } else {
      encoded += '%';
      encoded += hex[(c >> 4) & 0x0F];
      encoded += hex[c & 0x0F];
    }
  }
  return encoded;
}

void kirimKeGoogleSheets(const SheetLogData& item) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(">> [SHEETS] WiFi belum terhubung, mencoba reconnect...");
    WiFi.reconnect();
    unsigned long startWait = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startWait < 4000) {
      vTaskDelay(200 / portTICK_PERIOD_MS);
    }
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println(">> [SHEETS] Gagal kirim: WiFi offline (Loker tetap berjalan offline).");
      return;
    }
  }

  String aktivitas = item.isScan2 ? "Mengambil Helm (Scan 2)" : "Menaruh Helm (Scan 1)";
  String url = String(GOOGLE_SCRIPT_URL)
             + "?nim=" + urlEncode(String(item.nim))
             + "&prodi=" + urlEncode(String(item.prodi))
             + "&loker=" + String(item.loker)
             + "&aktivitas=" + urlEncode(aktivitas);

  WiFiClientSecure client;
  client.setInsecure(); // Bypass verifikasi sertifikat SSL Google yang dinamis

  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(8000);

  Serial.println(">> [SHEETS] Mengirim log: " + String(item.nim) + " | " + aktivitas);
  if (http.begin(client, url)) {
    int httpCode = http.GET();
    if (httpCode > 0) {
      String payload = http.getString();
      Serial.println(">> [SHEETS] HTTP " + String(httpCode) + " -> " + payload);
    } else {
      Serial.println(">> [SHEETS] Error HTTP: " + http.errorToString(httpCode));
    }
    http.end();
  } else {
    Serial.println(">> [SHEETS] Gagal inisialisasi koneksi HTTPS.");
  }
}

void googleSheetsWorkerTask(void* pvParameters) {
  SheetLogData item;
  while (true) {
    if (xQueueReceive(sheetQueue, &item, portMAX_DELAY) == pdTRUE) {
      kirimKeGoogleSheets(item);
    }
  }
}

void antrekanLogSheets(const String& nim, const String& prodi, int loker, bool isScan2) {
  if (sheetQueue == NULL) return;
  SheetLogData item;
  memset(&item, 0, sizeof(item));
  nim.toCharArray(item.nim, sizeof(item.nim));
  prodi.toCharArray(item.prodi, sizeof(item.prodi));
  item.loker = loker;
  item.isScan2 = isScan2;

  if (xQueueSend(sheetQueue, &item, 0) != pdTRUE) {
    Serial.println(">> [SHEETS] Antrean penuh, log dilewati.");
  }
}

// =========================================================================
// STATE SYSTEM
// 1. STATE_PILIH_LOKER   : Pengguna memilih loker (1 atau 2) lalu tekan C
// 2. STATE_WAIT_QR       : Menunggu scan KTM (untuk Titip atau Ambil helm)
// 3. STATE_LOKER_TERBUKA : Pintu terbuka -> Pengguna menekan D untuk mengunci
// =========================================================================
enum SystemState {
  STATE_PILIH_LOKER,
  STATE_WAIT_QR,
  STATE_LOKER_TERBUKA
};

SystemState currentState = STATE_PILIH_LOKER;
int selectedLoker = 0;
String inputText = "";
bool isTakingOut = false; // TRUE jika proses pengambilan helm (scan ke-2)
unsigned long timerStartTime = 0;

// Batas waktu timeout
const unsigned long SAFETY_AUTO_LOCK_TIMEOUT = 60000; // 60 detik auto-lock darurat
const unsigned long QR_WAIT_TIMEOUT = 60000;          // 1 menit (60 detik) batas scan QR

void tampilanPilihLoker() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pilih Loker(1-2)");
  lcd.setCursor(0, 1);
  lcd.print("No: _ (#:Lanjut)");
}

// Menampilkan nama prodi dengan rapi pada LCD 16x2 (otomatis pindah baris di spasi jika >16 karakter)
void tampilkanProdiLCD(const String& headerJikaMuat, const String& prodi) {
  lcd.clear();
  if (prodi.length() <= 16) {
    lcd.setCursor(0, 0);
    lcd.print(headerJikaMuat);
    lcd.setCursor(0, 1);
    lcd.print(prodi);
  } else {
    int splitIdx = -1;
    for (int i = 16; i >= 0; i--) {
      if (i < (int)prodi.length() && prodi.charAt(i) == ' ') {
        splitIdx = i;
        break;
      }
    }
    if (splitIdx <= 0) splitIdx = 16;

    String baris1 = prodi.substring(0, splitIdx);
    String baris2 = prodi.substring(splitIdx);
    baris2.trim();
    if (baris2.length() > 16) {
      baris2 = baris2.substring(0, 16);
    }

    lcd.setCursor(0, 0);
    lcd.print(baris1);
    lcd.setCursor(0, 1);
    lcd.print(baris2);
  }
}

void resetKeAwal() {
  // Pastikan kedua relay terkunci (HIGH = Terkunci)
  for (int i = 0; i < NUM_LOCKERS; i++) {
    digitalWrite(relayPins[i], HIGH);
  }
  currentState = STATE_PILIH_LOKER;
  selectedLoker = 0;
  inputText = "";
  isTakingOut = false;
  tampilanPilihLoker();
}

void setup() {
  Serial.begin(115200);
  
  // Inisialisasi Serial2 untuk komunikasi dengan ESP32-CAM
  Serial2.begin(115200, SERIAL_8N1, CAM_RX_PIN, CAM_TX_PIN);
  
  // Inisialisasi LCD
  lcd.init(); 
  lcd.backlight();
  
  // Inisialisasi relay (Active-Low: HIGH = Terkunci, LOW = Terbuka)
  for (int i = 0; i < NUM_LOCKERS; i++) {
    pinMode(relayPins[i], OUTPUT);
    digitalWrite(relayPins[i], HIGH); 
  }

  // Koneksi WiFi dengan batas tunggu 6 detik (agar tetap bisa berjalan offline jika WiFi mati)
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Hubungkan WiFi..");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Menghubungkan ke WiFi: ");
  Serial.println(WIFI_SSID);
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 6000) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();

  lcd.clear();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi Terhubung! IP: ");
    Serial.println(WiFi.localIP());
    lcd.setCursor(0, 0);
    lcd.print("WiFi Terhubung!");
    lcd.setCursor(0, 1);
    lcd.print("Sync Sheets Aktif");
  } else {
    Serial.println("WiFi belum terhubung -> Berjalan dalam Mode Offline.");
    lcd.setCursor(0, 0);
    lcd.print("WiFi Tdk Terkonek");
    lcd.setCursor(0, 1);
    lcd.print("Mode Offline");
  }
  delay(1500);

  // Siapkan antrean & worker task di Core 0 untuk kirim Google Sheets tanpa lag UI
  sheetQueue = xQueueCreate(5, sizeof(SheetLogData));
  xTaskCreatePinnedToCore(
    googleSheetsWorkerTask,
    "SheetsWorker",
    12288, // 12 KB stack untuk TLS/HTTPS
    NULL,
    1,
    NULL,
    0
  );
  
  // Muat status loker terakhir dari Flash NVS (aman jika listrik sempat dicabut)
  muatStatusLoker();

  resetKeAwal();
  Serial.println("==================================================");
  Serial.println(" Sistem Loker Helm Pintar (2 Loker + Sheets + NVS)");
  Serial.println(" Loker 1: GPIO 13 | Loker 2: GPIO 14              ");
  Serial.println(" Database Prodi UB Termuat: " + String(JUMLAH_PRODI_UB) + " Prodi");
  for (int i = 0; i < NUM_LOCKERS; i++) {
    Serial.println(" Status Loker " + String(i + 1) + ": " + (lockerOccupied[i] ? ("TERISI (" + lockerKTM[i] + ")") : "KOSONG"));
  }
  Serial.println("==================================================");
}

void loop() {
  // =========================================================================
  // FASE 1: MEMILIH NOMOR LOKER DI KEYPAD (HANYA 1 ATAU 2)
  // =========================================================================
  if (currentState == STATE_PILIH_LOKER) {
    char key = keypad.getKey();

    if (key) {
      Serial.print("Tombol Ditekan: ");
      Serial.println(key);

      // Hanya menerima angka 1 atau 2
      if (key == '1' || key == '2') {
        inputText = String(key);
        int no = inputText.toInt();
        int idx = no - 1;

        lcd.setCursor(0, 1);
        lcd.print("                ");
        lcd.setCursor(0, 1);
        
        // Tampilkan status loker saat ini (Kosong / Terisi)
        if (lockerOccupied[idx]) {
          lcd.print("No:" + inputText + " (TERISI) #:Ok");
        } else {
          lcd.print("No:" + inputText + " (KOSONG) #:Ok");
        }
      }
      // Peringatan jika menekan angka selain 1 atau 2
      else if (key >= '3' && key <= '9') {
        lcd.setCursor(0, 1);
        lcd.print("                ");
        lcd.setCursor(0, 1);
        lcd.print("Hanya Loker 1-2!");
        delay(1200);
        lcd.setCursor(0, 1);
        lcd.print("                ");
        lcd.setCursor(0, 1);
        if (inputText.length() > 0) {
          int idx = inputText.toInt() - 1;
          lcd.print("No:" + inputText + (lockerOccupied[idx] ? " (TERISI)" : " (KOSONG)"));
        } else {
          lcd.print("No: _ (#:Lanjut)");
        }
      }
      // Tombol 0: Hapus pilihan / Kembali ke awal
      else if (key == '0') {
        resetKeAwal();
      }
      // Tombol *: Admin Reset (Kosongkan semua loker di memori ESP32 untuk demo/pameran)
      else if (key == '*') {
        for (int i = 0; i < NUM_LOCKERS; i++) {
          lockerOccupied[i] = false;
          lockerKTM[i]      = "";
          lockerProdi[i]    = "";
          simpanStatusLoker(i);
        }
        Serial.println("\n>> [ADMIN RESET] Semua status loker dikosongkan (Data Sheets tetap aman).");
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Admin Reset!");
        lcd.setCursor(0, 1);
        lcd.print("Loker 1&2 Kosong");
        delay(1500);
        resetKeAwal();
      }
      // Tombol #: Konfirmasi nomor loker (OK / Lanjut)
      else if (key == '#') {
        if (inputText.length() > 0) {
          int no = inputText.toInt();
          if (no >= 1 && no <= NUM_LOCKERS) {
            selectedLoker = no;
            int idx = selectedLoker - 1;
            currentState = STATE_WAIT_QR;
            timerStartTime = millis();

            lcd.clear();
            if (!lockerOccupied[idx]) {
              // SIKLUS 1: LOKER KOSONG (TITIP HELM)
              isTakingOut = false;
              Serial.println("\n>> Loker " + String(selectedLoker) + " (KOSONG) -> Mode: TITIP HELM");
              lcd.setCursor(0, 0);
              lcd.print("Loker " + String(selectedLoker) + " (KOSONG)");
              lcd.setCursor(0, 1);
              lcd.print("Scan KTM Titip..");
            } else {
              // SIKLUS 2: LOKER TERISI (AMBIL HELM)
              isTakingOut = true;
              Serial.println("\n>> Loker " + String(selectedLoker) + " (TERISI) -> Mode: AMBIL HELM");
              lcd.setCursor(0, 0);
              lcd.print("Loker " + String(selectedLoker) + " (TERISI)");
              lcd.setCursor(0, 1);
              lcd.print("Scan KTM Ambil..");
            }
          }
        }
      }
    }

    // Peringatan jika mencoba scan QR tanpa memilih loker
    if (Serial2.available() > 0) {
      String data = Serial2.readStringUntil('\n');
      data.trim();
      if (data.length() == 15) {
        Serial.println(">> [PERINGATAN] Pilih loker 1 atau 2 di keypad terlebih dahulu!");
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Pilih Loker Dulu");
        lcd.setCursor(0, 1);
        lcd.print("Tekan 1/2 lalu #");
        delay(1800);
        tampilanPilihLoker();
      }
    }
  }

  // =========================================================================
  // FASE 2: MENUNGGU SCAN QR KTM
  // =========================================================================
  else if (currentState == STATE_WAIT_QR) {
    // Tombol 0: Batal transaksi
    char key = keypad.getKey();
    if (key == '0') {
      Serial.println(">> Dibatalkan oleh pengguna.");
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Dibatalkan!");
      delay(1200);
      resetKeAwal();
      return;
    }

    // Timeout 1 menit jika tidak ada KTM yang di-scan
    if (millis() - timerStartTime >= QR_WAIT_TIMEOUT) {
      Serial.println(">> Timeout: Scan KTM tidak dilakukan.");
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Waktu Habis!");
      delay(1500);
      resetKeAwal();
      return;
    }

    // Baca data UART dari ESP32-CAM
    if (Serial2.available() > 0) {
      String incomingData = Serial2.readStringUntil('\n');
      incomingData.trim();

      if (incomingData.length() == 15) {
        int idx = selectedLoker - 1;
        String namaProdi = identifikasiProdiUB(incomingData);
        if (namaProdi == "") {
          namaProdi = "Prodi Tdk Terdaftar";
          Serial.println(">> [INFO] Prefix NIM (" + incomingData.substring(2, 7) + ") belum terdaftar di list " + String(JUMLAH_PRODI_UB) + " Prodi UB.");
        }

        // =====================================================================
        // SIKLUS 1: PENITIPAN HELM (SCAN PERTAMA KALI)
        // =====================================================================
        if (!isTakingOut) {
          // Simpan data KTM & Prodi ke memori loker & Flash NVS (non-volatil)
          lockerOccupied[idx] = true;
          lockerKTM[idx] = incomingData;
          lockerProdi[idx] = namaProdi;
          simpanStatusLoker(idx);

          Serial.println("\n>> [SCAN 1 - TITIP HELM BERHASIL]");
          Serial.println(">> Loker " + String(selectedLoker) + " disimpan untuk NIM: " + incomingData);
          Serial.println(">> Prodi Mahasiswa: " + namaProdi);

          // BUKA SOLENOID OTOMATIS (LOW = Terbuka)
          digitalWrite(relayPins[idx], LOW);
          Serial.println(">> Pin GPIO " + String(relayPins[idx]) + " LOW (Solenoid " + String(selectedLoker) + " Terbuka)");

          // Kirim log Scan 1 ke Google Sheets di background (non-blocking)
          antrekanLogSheets(incomingData, namaProdi, selectedLoker, false);

          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("KTM Terdaftar!");
          lcd.setCursor(0, 1);
          lcd.print("Loker " + String(selectedLoker) + " Terbuka");
          delay(1500);

          // Tampilkan Prodi Mahasiswa (contoh: S1 Teknik Elektro)
          tampilkanProdiLCD("Prodi:", namaProdi);
          delay(2000);

          currentState = STATE_LOKER_TERBUKA;
          timerStartTime = millis();

          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("Taruh Helm Anda");
          lcd.setCursor(0, 1);
          lcd.print("Tekan #: Kunci");
        }
        // =====================================================================
        // SIKLUS 2: PENGAMBILAN HELM (SCAN KEDUA KALI)
        // =====================================================================
        else {
          // CEK APAKAH NIM COCOK DENGAN PEMILIK LOKER
          if (incomingData == lockerKTM[idx]) {
            Serial.println("\n>> [SCAN 2 - KTM COCOK! PENGAMBILAN HELM]");
            Serial.println(">> NIM Pemilik Terverifikasi: " + incomingData);
            Serial.println(">> Prodi Mahasiswa: " + lockerProdi[idx]);

            // BUKA SOLENOID OTOMATIS (LOW = Terbuka)
            digitalWrite(relayPins[idx], LOW);
            Serial.println(">> Pin GPIO " + String(relayPins[idx]) + " LOW (Solenoid " + String(selectedLoker) + " Terbuka)");

            // Kirim log Scan 2 ke Google Sheets di background (update kolom G -> TRUE)
            antrekanLogSheets(incomingData, lockerProdi[idx], selectedLoker, true);

            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("KTM Cocok! Helm");
            lcd.setCursor(0, 1);
            lcd.print("Loker " + String(selectedLoker) + " Terbuka");
            delay(1500);

            // Tampilkan Prodi Mahasiswa
            tampilkanProdiLCD("Prodi:", lockerProdi[idx]);
            delay(2000);

            currentState = STATE_LOKER_TERBUKA;
            timerStartTime = millis();

            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Ambil Helm Anda");
            lcd.setCursor(0, 1);
            lcd.print("Tekan #: Selesai");
          } else {
            // JIKA BUKAN PEMILIK LOKER -> TOLAK AKSES!
            Serial.println("\n>> [AKSES DITOLAK] NIM tidak cocok dengan pemilik loker!");
            Serial.println(">> Pemilik Asli : " + lockerKTM[idx]);
            Serial.println(">> Yang Mencoba : " + incomingData);

            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Bukan Pemilik!");
            lcd.setCursor(0, 1);
            lcd.print("Akses Ditolak!");
            delay(2200);

            resetKeAwal();
            return;
          }
        }
      }
    }
  }

  // =========================================================================
  // FASE 3: LOKER SEDANG TERBUKA -> PENGGUNA MENEKAN TOMBOL 'D' UNTUK MENGUNCI
  // =========================================================================
  else if (currentState == STATE_LOKER_TERBUKA) {
    // Safety auto-lock (60 detik) jika pengguna lupa menekan D
    if (millis() - timerStartTime >= SAFETY_AUTO_LOCK_TIMEOUT) {
      Serial.println(">> Safety Auto-Lock: 60 detik berlalu, solenoid dikunci.");
      int idx = selectedLoker - 1;
      digitalWrite(relayPins[idx], HIGH); // Kunci kembali
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Waktu Habis!");
      lcd.setCursor(0, 1);
      lcd.print("Auto-Kunci Aktif");
      delay(2000);
      resetKeAwal();
      return;
    }

    char key = keypad.getKey();

    if (key) {
      Serial.print("Tombol Ditekan: ");
      Serial.println(key);

      // PENGGUNA MENEKAN TOMBOL '#' UNTUK MENGUNCI
      if (key == '#') {
        int idx = selectedLoker - 1;
        String prodiAktif = lockerProdi[idx];

        // KUNCI KEMBALI SOLENOID (sinyal HIGH = Terkunci)
        digitalWrite(relayPins[idx], HIGH);
        Serial.println(">> Pin GPIO " + String(relayPins[idx]) + " HIGH (Solenoid " + String(selectedLoker) + " Terkunci)");

        lcd.clear();

        // JIKA INI SELESAI PENGAMBILAN HELM (SCAN KE-2) -> HAPUS DATA LOKER!
        if (isTakingOut) {
          Serial.println(">> [SELESAI TRANSAKSI] Helm diambil (" + prodiAktif + "). Loker " + String(selectedLoker) + " dikosongkan.");
          lockerOccupied[idx] = false;
          lockerKTM[idx] = "";
          lockerProdi[idx] = "";
          simpanStatusLoker(idx);

          lcd.setCursor(0, 0);
          lcd.print("Helm Diambil!");
          lcd.setCursor(0, 1);
          lcd.print("Loker " + String(selectedLoker) + " Kosong");
        } 
        // JIKA INI SELESAI PENITIPAN HELM (SCAN KE-1) -> SIMPAN & KUNCI
        else {
          Serial.println(">> [HELM TERSIMPAN] Loker " + String(selectedLoker) + " terkunci aman (" + prodiAktif + ").");
          lcd.setCursor(0, 0);
          lcd.print("Helm Tersimpan!");
          lcd.setCursor(0, 1);
          lcd.print("Loker " + String(selectedLoker) + " Terkunci");
        }

        delay(1800);

        Serial.println(">> Terima kasih sudah menggunakan loker, Mahasiswa " + prodiAktif);

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Terima Kasih sdh");
        lcd.setCursor(0, 1);
        lcd.print("Pakai Loker Ini!");
        delay(1800);

        // Kembali ke standby awal
        resetKeAwal();
      }
    }
  }
}
