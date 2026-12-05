#ifndef PRODI_UB_H
#define PRODI_UB_H

#include <Arduino.h>

struct ProdiEntry {
  const char* prefix; // 5 digit (digit ke-3 sampai ke-7 pada NIM 15-digit)
  const char* nama;   // Nama Program Studi yang ditampilkan
};

// Daftar 136 Prefix NIM UB Terverifikasi (Revisi v5.1 / 2026):
// - Seluruh prodi berstatus Tetap / Terverifikasi / Diperbaiki / Aman (tanpa catatan Abu-Abu & non-aktif)
const ProdiEntry DAFTAR_PRODI_UB[] = {
  // === KODE 01 — FH ===
  {"50101", "S1 Ilmu Hukum"},
  {"60101", "S2 Ilmu Hukum"},
  {"60102", "S2 Kenotariatan (M.Kn)"},

  // === KODE 02 — FEB ===
  {"50201", "S1 Ekonomi Pembangunan"},
  {"50202", "S1 Manajemen"},
  {"50203", "S1 Akuntansi"},
  {"50204", "S1 Ekonomi, Keuangan, dan Perbankan"},
  {"50205", "S1 Ekonomi Islam"},
  {"50209", "S1 Kewirausahaan"},
  {"60201", "S2 Ilmu Ekonomi"},
  {"60202", "S2 Manajemen"},
  {"60203", "S2 Akuntansi"},
  {"00201", "Pendidikan Profesi Akuntan (PPAk)"},

  // === KODE 03 — FIA ===
  {"50301", "S1 Administrasi Publik"},
  {"50302", "S1 Administrasi Bisnis"},
  {"50304", "S1 Perpajakan"},
  {"50307", "S1 Ilmu Perpustakaan"},
  {"50308", "S1 Pariwisata"},
  {"50309", "S1 Administrasi Pendidikan"},
  {"60301", "S2 Administrasi Publik"},
  {"60302", "S2 Administrasi Bisnis"},
  {"60303", "S2 Manajemen Pendidikan Tinggi"},

  // === KODE 04 — FBIPK (EKS FP) ===
  {"50401", "S1 Agribisnis"},
  {"50402", "S1 Agroekoteknologi"},
  {"50403", "S1 Kehutanan"},
  {"60401", "S2 Ekonomi Pertanian"},
  {"60402", "S2 Agronomi"},
  {"60403", "S2 Pengelolaan Tanah dan Air"},
  {"60404", "S2 Sosiologi"},
  {"60406", "S2 Agribisnis"},
  {"60407", "S2 Patologi Tumbuhan"},
  {"60408", "S2 Entomologi Pertanian"},

  // === KODE 05 — FAST (EKS FAPET) ===
  {"50501", "S1 Peternakan"},
  {"50502", "S1 Industri Peternakan Cerdas"},
  {"60501", "S2 Ilmu Ternak"},

  // === KODE 06 — FT ===
  {"50601", "S1 Teknik Sipil"},
  {"50602", "S1 Teknik Mesin"},
  {"50603", "S1 Teknik Elektro"},
  {"50604", "S1 Teknik Pengairan"},
  {"50605", "S1 Arsitektur"},
  {"50606", "S1 Perencanaan Wilayah dan Kota (PWK)"},
  {"50607", "S1 Teknik Industri"},
  {"50611", "S1 Teknik Kimia"},
  {"60601", "S2 Teknik Sipil"},
  {"60602", "S2 Teknik Mesin"},
  {"60603", "S2 Teknik Elektro"},
  {"60604", "S2 Teknik Pengairan"},
  {"60605", "S2 Arsitektur Lingkungan Binaan"},
  {"60606", "S2 Perencanaan Wilayah dan Kota"},
  {"60607", "S2 Teknik Industri"},
  {"00601", "Program Profesi Insinyur (PPI)"},
  {"00602", "Pendidikan Profesi Arsitek (PPAr)"},

  // === KODE 07 — FK ===
  {"50701", "S1 Kedokteran (Pendidikan Dokter)"},
  {"50705", "S1 Farmasi"},
  {"50706", "S1 Kebidanan"},
  {"60701", "S2 Ilmu Biomedik"},
  {"60702", "S2 Manajemen Rumah Sakit"},
  {"60704", "S2 Ilmu Kebidanan"},
  {"00702", "Profesi Dokter"},
  {"00705", "Profesi Bidan"},
  {"00706", "Profesi Apoteker"},

  // === KODE 08 — FPIK ===
  {"50801", "S1 Manajemen Sumberdaya Perairan"},
  {"50802", "S1 Pemanfaatan Sumberdaya Perikanan"},
  {"50803", "S1 Teknologi Hasil Perikanan"},
  {"50804", "S1 Agrobisnis Perikanan"},
  {"50805", "S1 Budidaya Perairan (Akuakultur)"},
  {"50806", "S1 Ilmu Kelautan"},
  {"60801", "S2 Budidaya Perairan"},

  // === KODE 09 — FSTEM (EKS FMIPA) ===
  {"50901", "S1 Biologi"},
  {"50902", "S1 Kimia"},
  {"50903", "S1 Fisika"},
  {"50904", "S1 Matematika"},
  {"50905", "S1 Statistika"},
  {"50907", "S1 Teknik Geofisika"},
  {"50908", "S1 Instrumentasi"},
  {"50910", "S1 Ilmu Aktuaria"},
  {"50911", "S1 Sains Data"},
  {"50912", "S1 Bioinformatika"},
  {"60901", "S2 Biologi"},
  {"60902", "S2 Kimia"},
  {"60903", "S2 Fisika"},
  {"60904", "S2 Matematika"},
  {"60905", "S2 Statistika"},

  // === KODE 10 — FTAB (EKS FTP) ===
  {"51001", "S1 Teknologi Pangan"},
  {"51002", "S1 Teknik Pertanian dan Biosistem"},
  {"51003", "S1 Teknik Industri Pertanian"},
  {"51005", "S1 Bioteknologi"},
  {"51006", "S1 Teknik Bioproses"},
  {"51009", "S1 Teknik Lingkungan"},
  {"61001", "S2 Teknologi Hasil Pertanian"},
  {"61002", "S2 Teknologi Industri Pertanian"},
  {"61003", "S2 Teknik Pertanian dan Biosistem"},

  // === KODE 11 — FIB ===
  {"51101", "S1 Sastra Inggris"},
  {"51102", "S1 Sastra Jepang"},
  {"51103", "S1 Bahasa dan Sastra Prancis"},
  {"51104", "S1 Sastra Cina"},
  {"51105", "S1 Pendidikan Bahasa dan Sastra Indonesia"},
  {"51106", "S1 Pendidikan Bahasa Inggris"},
  {"51107", "S1 Pendidikan Bahasa Jepang"},
  {"51108", "S1 Seni Rupa Murni"},
  {"51109", "S1 Antropologi"},
  {"61101", "S2 Ilmu Linguistik"},

  // === KODE 12 — FISIP ===
  {"51201", "S1 Sosiologi"},
  {"51202", "S1 Ilmu Komunikasi"},
  {"51203", "S1 Psikologi"},
  {"51204", "S1 Hubungan Internasional (HI)"},
  {"51205", "S1 Ilmu Politik"},
  {"51206", "S1 Ilmu Pemerintahan"},
  {"61201", "S2 Ilmu Sosial (Sosiologi)"},
  {"61202", "S2 Ilmu Komunikasi"},
  {"61203", "S2 Ilmu Politik"},
  {"61205", "S2 Sains Psikologi"},

  // === KODE 13 — FKH ===
  {"51301", "S1 Pendidikan Dokter Hewan"},
  {"01301", "Profesi Dokter Hewan (PPDH)"},

  // === KODE 14 — FV ===
  {"41402", "D4 Desain Grafis"},
  {"41403", "D4 Manajemen Perhotelan"},
  {"31405", "D3 Administrasi Bisnis"},
  {"31407", "D3 Teknologi Informasi"},
  {"31415", "D3 Keuangan dan Perbankan"},

  // === KODE 15 — FILKOM ===
  {"51502", "S1 Teknik Informatika"},
  {"51503", "S1 Teknik Komputer"},
  {"51504", "S1 Sistem Informasi"},
  {"51506", "S1 Pendidikan Teknologi Informasi"},
  {"51507", "S1 Teknologi Informasi"},
  {"61501", "S2 Ilmu Komputer"},
  {"61502", "S2 Sistem Informasi"},

  // === KODE 16 — FKG ===
  {"51601", "S1 Kedokteran Gigi"},
  {"01601", "Profesi Dokter Gigi"},

  // === KODE 17 — FIKES ===
  {"51701", "S1 Ilmu Keperawatan"},
  {"51702", "S1 Ilmu Gizi"},
  {"61701", "S2 Keperawatan"},
  {"01701", "Profesi Ners"},
  {"01702", "Profesi Dietisien"},

  // === KODE 00 — SPUB ===
  {"60001", "S2 Pengelolaan Sumberdaya Lingkungan & Pembangunan"},
  {"60002", "S2 Kajian Wanita"},
  {"60003", "S2 Wawasan Pertahanan Nasional"}
};

const int JUMLAH_PRODI_UB = sizeof(DAFTAR_PRODI_UB) / sizeof(DAFTAR_PRODI_UB[0]);

/**
 * Mengidentifikasi nama Program Studi berdasarkan digit ke-3 sampai ke-7 NIM UB.
 * Contoh: "235060300111038" -> substring(2, 7) = "50603" -> "S1 Teknik Elektro"
 * Mengembalikan String kosong ("") jika prefix tidak ditemukan di daftar terverifikasi.
 */
inline String identifikasiProdiUB(const String& nim) {
  if (nim.length() < 7) return "";
  String prefix = nim.substring(2, 7);
  for (int i = 0; i < JUMLAH_PRODI_UB; i++) {
    if (prefix.equals(DAFTAR_PRODI_UB[i].prefix)) {
      return String(DAFTAR_PRODI_UB[i].nama);
    }
  }
  return "";
}

#endif // PRODI_UB_H
