# LALU-01 Smart Locker

> **Sistem Loker Helm Pintar Berbasis Scan QR KTM (ESP32 & ESP32-CAM + IoT Live Dashboard)**

![Platform](https://img.shields.io/badge/Platform-ESP32%20%7C%20ESP32--CAM-blue)
![Framework](https://img.shields.io/badge/Framework-Arduino%20(PlatformIO)-00979D)
![Storage](https://img.shields.io/badge/Storage-Flash%20NVS%20%7C%20Google%20Sheets-green)

**LALU-01** adalah purwarupa **Sistem Loker Helm Pintar** berbasis dua mikrokontroler (**ESP32 DevKit V1** dan **ESP32-CAM**) yang memanfaatkan **QR Code KTM (Kartu Tanda Mahasiswa)** sebagai kunci digital sementara tanpa kunci fisik. Sistem mendukung identifikasi otomatis Program Studi Universitas Brawijaya, penyimpanan status non-volatil (Flash NVS), serta sinkronisasi *real-time* ke **Google Sheets Dashboard** dengan dukungan *fallback offline*.

---

## Fitur Utama

* **Autentikasi QR Code KTM (2 Siklus):**
  * **Scan 1 (Menitipkan Helm):** Menyimpan 15-digit NIM sebagai pemilik sementara loker dan membuka solenoid secara otomatis.
  * **Scan 2 (Mengambil Helm):** Memverifikasi kesesuaian NIM pemilik; akses ditolak otomatis jika KTM berbeda, lalu menghapus data loker setelah helm diambil.
* **Identifikasi Otomatis Program Studi UB:** Membaca kode prefix 5-digit (digit ke-3 s/d ke-7 NIM) melalui kamus prodi lokal (`prodi_ub.h`) dan menampilkannya pada LCD 16x2.
* **Penyimpanan Non-Volatil (Flash NVS):** Menggunakan `Preferences` ESP32 agar status loker (`TERISI`/`KOSONG`) beserta NIM pemilik tetap aman tersimpan meskipun daya listrik padam/dicabut.
* **Sinkronisasi Cloud Non-Blocking (Dual-Core):** Pengiriman log aktivitas ke Google Sheets berjalan di *background task* (Core 0) menggunakan FreeRTOS Queue, sehingga kontrol pintu & UI (Core 1) tetap responsif dan tetap dapat beroperasi dalam mode offline saat WiFi terputus.
* **Keamanan Tambahan:** *Safety Auto-Lock* 60 detik jika pintu lupa dikunci, batas waktu tunggu scan QR 60 detik, serta tombol *Admin Reset* (`*`) untuk kebutuhan demo/pameran.

---

## Arsitektur & Struktur Proyek

Proyek ini menggunakan **PlatformIO** dengan konfigurasi *multi-environment* dalam satu workspace:

```text
Proyek Perancangan LALU-01/
├── platformio.ini                   # Konfigurasi dual environment (devkit_v1 & esp32_cam)
├── lib/
│   └── ESP32QRCodeReader/           # Library pemindai QR (patched untuk ESP32 Arduino Core v3)
└── src/
    ├── main_controller/
    │   ├── main.cpp                 # Firmware ESP32 DevKit V1 (FSM, Keypad, LCD, Relay, NVS, Sheets)
    │   └── prodi_ub.h               # Database pemetaan prefix NIM (digit 3-7) ke Program Studi UB
    └── vision_sensor/
        └── main.cpp                 # Firmware ESP32-CAM (QR Scanner OV2640, ekstraksi 15-digit NIM)
```

---

## Pemetaan Pin (Wiring)

### 1. ESP32 DevKit V1 (Main Controller)
| Komponen | Pin ESP32 DevKit V1 | Keterangan |
| :--- | :--- | :--- |
| **LCD I2C 16x2 (`0x27`)** | `GPIO 21` (SDA), `GPIO 22` (SCL) | Tampilan panduan, status loker & prodi |
| **Keypad 4x4 (Baris 1–4)** | `GPIO 19, 18, 5, 17` | Input nomor loker & kontrol |
| **Keypad 4x4 (Kolom 1–4)** | `GPIO 16, 4, 15, 23` | Input nomor loker & kontrol |
| **Relay Ch 1 (Loker 1)** | `GPIO 13` | Active-Low (`LOW` = Buka, `HIGH` = Kunci) |
| **Relay Ch 2 (Loker 2)** | `GPIO 14` | Active-Low (`LOW` = Buka, `HIGH` = Kunci) |
| **UART Serial2 (ke CAM)** | `GPIO 25` (RX2), `GPIO 26` (TX2) | Baudrate `115200` |

### 2. Komunikasi ESP32-CAM $\leftrightarrow$ ESP32 DevKit V1
| ESP32-CAM (AI-Thinker) | ESP32 DevKit V1 | Fungsi |
| :--- | :--- | :--- |
| `U0T` (TX / GPIO 1) | `GPIO 25` (RX2) | Mengirim 15-digit NIM hasil scan |
| `U0R` (RX / GPIO 3) | `GPIO 26` (TX2) | Jalur komunikasi serial |
| `GND` | `GND` | Common Ground (wajib) |
| `5V` | `VIN / 5V` | Catu daya 5V stabil |

---

## Cara Penggunaan Singkat

1. **Menitipkan Helm (Scan 1):**
   * Tekan **`1`** atau **`2`** pada keypad (pastikan berstatus `KOSONG`), lalu tekan **`#`**.
   * Arahkan QR Code KTM ke lensa ESP32-CAM (jarak 10–15 cm).
   * Solenoid terbuka otomatis & nama Program Studi tampil di LCD.
   * Masukkan helm, tutup pintu, lalu tekan **`#`** untuk mengunci.
2. **Mengambil Helm (Scan 2):**
   * Tekan nomor loker (`1`/`2` berstatus `TERISI`), lalu tekan **`#`**.
   * Scan ulang QR Code KTM yang sama untuk verifikasi pemilik.
   * Ambil helm, tutup pintu, lalu tekan **`#`** untuk mengunci dan mengosongkan kembali loker.
3. **Tombol Tambahan:**
   * **`0`**: Hapus pilihan / batalkan transaksi.
   * **`*`**: *Admin Reset* (mengosongkan status loker di memori ESP32 tanpa menghapus log Google Sheets).

---

## Cara Build & Upload (PlatformIO)

1. Buka folder proyek ini di **VS Code** dengan ekstensi **PlatformIO IDE**.
2. Pada `src/main_controller/main.cpp`, isi `WIFI_SSID`, `WIFI_PASSWORD` (Hotspot 2.4 GHz), dan `GOOGLE_SCRIPT_URL` dengan URL Web App Google Apps Script Anda.
3. **Upload ke Main Controller:** Pilih environment **`env:devkit_v1`**, lalu klik **Build & Upload**.
4. **Upload ke Vision Sensor:** Pilih environment **`env:esp32_cam`** (menggunakan ESP32-CAM-MB / USB-TTL), lalu klik **Build & Upload**.
