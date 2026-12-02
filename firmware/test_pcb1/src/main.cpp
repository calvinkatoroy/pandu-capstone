// Uji semua modul PCB1 (Vest) lewat serial monitor 115200. Ketik satu huruf untuk menjalankan tes.
// Pin sama dengan firmware/vest_node. Radio LoRa HANYA memancar di tes 't' (setelah konfirmasi antena).
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include <TinyGPSPlus.h>
#include <NimBLEDevice.h>
#include "pandu_mac.h"   // sync word sama dengan Gateway

constexpr int PIN_PWR_BTN = 13, PIN_SOS = 27, PIN_BAT = 35, PIN_WATER = 34, PIN_GPS_EN = 4, PIN_XKC_EN = 32;
constexpr int PIN_GPS_RX = 16, PIN_GPS_TX = 17, PIN_SDA = 21, PIN_SCL = 22;
constexpr int PIN_CS = 5, PIN_RST = 25, PIN_DIO0 = 26;
constexpr uint8_t MPU = 0x68;

HardwareSerial gpsSerial(2);
bool loraOk = false;

enum Hasil { BELUM, LOLOS, GAGAL };
enum Tes { T_BAT, T_MPU, T_LORA, T_GPS, T_BLE, T_TOMBOL, T_AIR, T_TX, N_TES };
const char *NAMA[N_TES] = {"Baterai (IO35)", "MPU6050", "LoRa SPI+RST", "GPS", "BLE", "Tombol", "Sensor air", "LoRa TX+DIO0"};
Hasil hasil[N_TES];

void catat(Tes t, bool ok) {
  hasil[t] = ok ? LOLOS : GAGAL;
  Serial.printf(">> %s: %s\n", NAMA[t], ok ? "LOLOS" : "GAGAL");
}

// GPS_EN: LOW = nyala, hi-Z = mati. JANGAN pernah digerakkan HIGH.
void gpsPower(bool on) {
  if (on) { digitalWrite(PIN_GPS_EN, LOW); pinMode(PIN_GPS_EN, OUTPUT); }
  else pinMode(PIN_GPS_EN, INPUT);
}
void xkcPower(bool on) { pinMode(PIN_XKC_EN, OUTPUT); digitalWrite(PIN_XKC_EN, on); }

char tungguHuruf(uint32_t ms) {
  uint32_t mulai = millis();
  while (millis() - mulai < ms) {
    if (Serial.available()) { char c = Serial.read(); if (c > ' ') return c; }
    delay(5);
  }
  return 0;
}

// ---- Baterai ----
void tesBaterai() {
  uint32_t jumlah = 0;
  for (int i = 0; i < 16; i++) jumlah += analogReadMilliVolts(PIN_BAT);
  int mv = jumlah / 16 * 2;
  Serial.printf("VBAT_RAW menurut ESP32 = %d mV (bandingkan dengan multimeter, selisih wajar < 100 mV)\n", mv);
  if (mv < 500) Serial.println("Hampir 0: baterai belum dipasang, atau jalur R6/R7 / TP4056 bermasalah.");
  catat(T_BAT, mv >= 3000 && mv <= 4300);
}

// ---- MPU6050 ----
bool mpuTulis(uint8_t r, uint8_t v) { Wire.beginTransmission(MPU); Wire.write(r); Wire.write(v); return Wire.endTransmission() == 0; }
bool mpuBaca(uint8_t r, uint8_t *b, size_t n) {
  Wire.beginTransmission(MPU); Wire.write(r);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU, (int)n) != (int)n) return false;
  for (size_t i = 0; i < n; i++) b[i] = Wire.read();
  return true;
}
float mpuG() {   // besar percepatan mentah (g), -1 bila gagal
  uint8_t b[6];
  if (!mpuBaca(0x3B, b, 6)) return -1;
  float s = 0;
  for (int i = 0; i < 3; i++) { float a = (int16_t)(b[2 * i] << 8 | b[2 * i + 1]) / 4096.0f; s += a * a; }
  return sqrtf(s);
}
void tesMpu() {
  Wire.end(); Wire.begin(PIN_SDA, PIN_SCL); Wire.setTimeOut(20);
  Serial.print("Alamat I2C yang menjawab:");
  int n = 0;
  for (uint8_t a = 8; a < 120; a++) { Wire.beginTransmission(a); if (Wire.endTransmission() == 0) { Serial.printf(" 0x%02X", a); n++; } }
  Serial.println(n ? "" : " tidak ada (cek VCC pad 8, SDA IO21, SCL IO22)");
  if (!n) {
    Wire.end();
    // Pull-down lemah internal: jalur hanya terbaca 1 bila pull-up di modul GY-521 hidup dan tersambung.
    pinMode(PIN_SDA, INPUT_PULLDOWN); pinMode(PIN_SCL, INPUT_PULLDOWN); delay(10);
    Serial.printf("Level diam: SDA(IO21)=%d SCL(IO22)=%d (harus 1 1; 0 = modul tak bertenaga, solderan putus, atau korslet ke GND)\n",
                  digitalRead(PIN_SDA), digitalRead(PIN_SCL));
    Wire.begin(PIN_SCL, PIN_SDA); Wire.setTimeOut(20);   // coba SDA/SCL tertukar
    for (uint8_t a = 0x68; a <= 0x69; a++) { Wire.beginTransmission(a); if (Wire.endTransmission() == 0) Serial.printf("Menjawab di 0x%02X bila SDA/SCL DITUKAR\n", a); }
    Wire.end();
    catat(T_MPU, false); return;
  }
  uint8_t who = 0;
  if (!mpuBaca(0x75, &who, 1) || !mpuTulis(0x6B, 0) || !mpuTulis(0x1C, 0x10)) { catat(T_MPU, false); return; }
  delay(100);
  Serial.printf("WHO_AM_I = 0x%02X (asli 0x68; nilai lain = kemungkinan klon)\n", who);
  Serial.println("Diamkan papan di meja...");
  delay(1000);
  float jumlah = 0; int k = 0;
  for (int i = 0; i < 50; i++) { float g = mpuG(); if (g >= 0) { jumlah += g; k++; } delay(10); }
  float diam = k ? jumlah / k : -1;
  Serial.printf("Diam: %.2f g (harusnya sekitar 1,0)\n", diam);
  Serial.println("Sekarang goyang papan 5 detik...");
  float lo = 99, hi = 0;
  for (uint32_t t = millis(); millis() - t < 5000; delay(20)) { float g = mpuG(); if (g >= 0) { lo = min(lo, g); hi = max(hi, g); } }
  Serial.printf("Saat digoyang: min %.2f g, maks %.2f g\n", lo, hi);
  bool berubah = hi - lo > 0.3f;
  if (berubah && (diam < 0.85f || diam > 1.15f)) Serial.println("Sensor merespons, tapi skala diam meleset. vest_node mengkalibrasi ini saat boot (batas 0,5-5 g).");
  catat(T_MPU, berubah && diam > 0.5f && diam < 5.0f);
}

// Kalibrasi 6 posisi: taruh papan diam dengan tiap sumbu (+X -X +Y -Y +Z -Z) menghadap atas, urutan bebas.
// Hasil: offset dan skala per sumbu, plus besar percepatan sesudah koreksi di tiap posisi (harus 1,00).
void kalibrasiMpu() {
  Wire.end(); Wire.begin(PIN_SDA, PIN_SCL); Wire.setTimeOut(20);
  if (!mpuTulis(0x6B, 0) || !mpuTulis(0x1C, 0x10)) { Serial.println("MPU tidak menjawab, jalankan tes 2 dulu."); return; }
  delay(100);
  const char *nama[6] = {"-X", "+X", "-Y", "+Y", "-Z", "+Z"};   // indeks = sumbu*2 + (positif ? 1 : 0)
  float pos[6][3]; bool ada[6] = {};
  int jumlah = 0;
  Serial.println("Letakkan papan DIAM dengan satu sisi menghadap atas. Ganti posisi tiap kali ada tulisan 'tercatat'. 3 menit.");
  Serial.println("Datar (komponen di atas) = +Z atas. Tegakkan di tiap sisi untuk X dan Y. Balik (komponen di bawah) = -Z atas.");
  for (uint32_t mulai = millis(); millis() - mulai < 180000 && jumlah < 6; ) {
    float s[3] = {}, lo[3] = {9, 9, 9}, hi[3] = {-9, -9, -9}; int n = 0;
    for (int i = 0; i < 30; i++, delay(10)) {
      uint8_t b[6];
      if (!mpuBaca(0x3B, b, 6)) continue;
      for (int a = 0; a < 3; a++) { float v = (int16_t)(b[2 * a] << 8 | b[2 * a + 1]) / 4096.0f; s[a] += v; lo[a] = min(lo[a], v); hi[a] = max(hi[a], v); }
      n++;
    }
    if (n < 20) continue;
    float m[3], norm = 0; bool diam = true; int ax = 0;
    for (int a = 0; a < 3; a++) { m[a] = s[a] / n; norm += m[a] * m[a]; diam &= hi[a] - lo[a] < 0.08f; if (fabsf(m[a]) > fabsf(m[ax])) ax = a; }
    norm = sqrtf(norm);
    if (!diam || fabsf(m[ax]) / norm < 0.85f) continue;          // masih bergerak atau belum tegak lurus
    int idx = ax * 2 + (m[ax] > 0);
    if (ada[idx]) continue;
    ada[idx] = true; jumlah++;
    for (int a = 0; a < 3; a++) pos[idx][a] = m[a];
    Serial.printf("  %s atas tercatat (%d/6): X=%.3f Y=%.3f Z=%.3f\n", nama[idx], jumlah, m[0], m[1], m[2]);
  }
  if (jumlah < 6) { Serial.println("Belum lengkap 6 posisi, ulangi dengan 'k'."); return; }
  float off[3], skl[3];
  for (int a = 0; a < 3; a++) { off[a] = (pos[a * 2 + 1][a] + pos[a * 2][a]) / 2; skl[a] = 2.0f / (pos[a * 2 + 1][a] - pos[a * 2][a]); }
  Serial.printf("Offset (g): X=%.4f Y=%.4f Z=%.4f\nSkala: X=%.4f Y=%.4f Z=%.4f\n", off[0], off[1], off[2], skl[0], skl[1], skl[2]);
  float mentah = 0, kor = 0, galat = 0;
  for (int p = 0; p < 6; p++) {
    float r = 0, c = 0;
    for (int a = 0; a < 3; a++) { r += pos[p][a] * pos[p][a]; float v = (pos[p][a] - off[a]) * skl[a]; c += v * v; }
    r = sqrtf(r); c = sqrtf(c);
    Serial.printf("  %s atas: besar mentah %.3f g -> sesudah koreksi %.3f g\n", nama[p], r, c);
    mentah = max(mentah, fabsf(r - 1)); kor = max(kor, fabsf(c - 1)); galat += r;
  }
  Serial.printf("Simpangan terburuk dari 1 g: mentah %.3f, sesudah koreksi %.3f\n", mentah, kor);
  Serial.printf("Salin ke catatan:\nconstexpr float MPU_OFF[3] = {%.4ff, %.4ff, %.4ff};\nconstexpr float MPU_SKL[3] = {%.4ff, %.4ff, %.4ff};\n", off[0], off[1], off[2], skl[0], skl[1], skl[2]);
  Serial.println(mentah < 0.05f ? "Mentah sudah rata di semua posisi: cukup skala tunggal (vest_node melakukannya otomatis saat boot)."
                                : "Mentah berubah-ubah menurut posisi: offset per sumbu berguna, bilang kalau mau dipasang di vest_node.");
}

// ---- LoRa ----
uint8_t loraReg(uint8_t alamat, int tulis = -1) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_CS, LOW);
  SPI.transfer(tulis < 0 ? alamat : alamat | 0x80);
  uint8_t v = SPI.transfer(tulis < 0 ? 0 : tulis);
  digitalWrite(PIN_CS, HIGH);
  SPI.endTransaction();
  return v;
}
bool loraMulai() {
  if (loraOk) LoRa.end();
  LoRa.setPins(PIN_CS, PIN_RST, PIN_DIO0);
  pinMode(PIN_DIO0, INPUT);   // pustaka LoRa tidak mengaturnya; tanpa ini digitalRead selalu 0
  loraOk = LoRa.begin(433E6);
  if (loraOk) { LoRa.enableCrc(); LoRa.setSyncWord(PANDU_SYNC_WORD); }
  return loraOk;
}
void tesLora() {
  if (!loraMulai()) {
    Serial.println("LoRa.begin gagal: cek 3V3 pad 3, CS IO5, SCK IO18, MISO IO19, MOSI IO23, RST IO25.");
    catat(T_LORA, false); return;
  }
  uint8_t versi = loraReg(0x42);
  loraReg(0x39, 0xAB);
  uint8_t tulisan = loraReg(0x39);
  uint8_t modeSebelum = loraReg(0x01);           // RegOpMode: bit 7 = mode LoRa (diset oleh LoRa.begin)
  digitalWrite(PIN_RST, LOW); delay(2); digitalWrite(PIN_RST, HIGH); delay(10);
  uint8_t modeSesudah = loraReg(0x01);           // reset mengembalikan ke bawaan 0x09 (FSK), bit 7 = 0
  Serial.printf("RegVersion=0x%02X (harus 0x12), tulis/baca=0x%02X (harus 0xAB), OpMode sebelum reset=0x%02X (bit7=1), sesudah=0x%02X (harus 0x09)\n",
                versi, tulisan, modeSebelum, modeSesudah);
  loraMulai();
  catat(T_LORA, versi == 0x12 && tulisan == 0xAB && (modeSebelum & 0x80) && !(modeSesudah & 0x80));
}
void tesKirim() {
  Serial.println("PASTIKAN ANTENA TERPASANG. Ketik y untuk memancar, huruf lain batal.");
  if (tungguHuruf(15000) != 'y') { Serial.println("Batal."); return; }
  if (!loraMulai()) { catat(T_TX, false); return; }
  int ok = 0;
  for (int i = 1; i <= 5; i++) {
    loraReg(0x12, 0xFF);                         // bersihkan flag IRQ
    loraReg(0x40, 0x40);                         // DIO0 = TxDone
    LoRa.beginPacket(); LoRa.printf("TES PCB1 %d", i); LoRa.endPacket(true);
    uint32_t t = millis(); bool dio = false;
    while (millis() - t < 3000 && !dio) dio = digitalRead(PIN_DIO0);
    bool flag = loraReg(0x12) & 0x08;
    Serial.printf("Paket %d: TxDone chip=%d, pin DIO0=%d\n", i, flag, dio);
    ok += dio && flag;
    delay(1000);
  }
  Serial.println("Kalau Gateway menyala, ia mencatat paket ini sebagai ditolak (tanpa HMAC): itu tanda radio sampai.");
  catat(T_TX, ok == 5);
}
void tesTerima() {
  if (!loraMulai()) { Serial.println("LoRa gagal mulai."); return; }
  Serial.println("Menerima 40 detik (nyalakan Vest/pengirim lain dengan sync word sama)...");
  int n = 0;
  for (uint32_t t = millis(); millis() - t < 40000; delay(5)) {
    int len = LoRa.parsePacket();
    if (!len) continue;
    String s; while (LoRa.available()) s += (char)LoRa.read();
    Serial.printf("[%d] RSSI %d dBm, SNR %.1f: %s\n", ++n, LoRa.packetRssi(), LoRa.packetSnr(), s.c_str());
  }
  Serial.printf("Total paket: %d\n", n);
}

// ---- GPS ----
void tesGps() {
  gpsSerial.end();
  gpsPower(true);
  gpsSerial.begin(9600, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
  Serial.println("GPS dinyalakan, membaca 6 detik...");
  TinyGPSPlus gps; String awal;
  for (uint32_t t = millis(); millis() - t < 6000; delay(2))
    while (gpsSerial.available()) { char c = gpsSerial.read(); gps.encode(c); if (awal.length() < 160) awal += c; }
  Serial.printf("Karakter %lu, kalimat NMEA sah %lu, rusak %lu\n", gps.charsProcessed(), gps.passedChecksum(), gps.failedChecksum());
  Serial.println("Cuplikan:"); Serial.println(awal);
  bool nmea = gps.passedChecksum() > 0;

  // Jalur ESP -> GPS (IO17): minta versi (UBX MON-VER). Hanya informasi; vest_node tidak mengirim apa pun ke GPS.
  while (gpsSerial.available()) gpsSerial.read();
  const uint8_t minta[] = {0xB5, 0x62, 0x0A, 0x04, 0x00, 0x00, 0x0E, 0x34}, kepala[] = {0xB5, 0x62, 0x0A, 0x04};
  gpsSerial.write(minta, sizeof minta);
  size_t cocok = 0;
  for (uint32_t t = millis(); millis() - t < 1500 && cocok < 4; delay(2))
    while (gpsSerial.available() && cocok < 4) { uint8_t c = gpsSerial.read(); cocok = c == kepala[cocok] ? cocok + 1 : (c == kepala[0]); }
  Serial.println(cocok == 4 ? "Jalur IO17 -> RX GPS: modul menjawab." : "Jalur IO17 -> RX GPS: tidak ada jawaban UBX (modul tiruan bisa begitu).");

  // Saklar daya: matikan, harus berhenti mengirim. TX dilepas supaya GPS tidak disuapi daya lewat pin RX-nya.
  gpsSerial.end(); pinMode(PIN_GPS_TX, INPUT); gpsPower(false); delay(1500);
  gpsSerial.begin(9600, SERIAL_8N1, PIN_GPS_RX, -1);
  while (gpsSerial.available()) gpsSerial.read();
  TinyGPSPlus mati;
  for (uint32_t t = millis(); millis() - t < 2500; delay(2)) while (gpsSerial.available()) mati.encode(gpsSerial.read());
  Serial.printf("Saat dimatikan: %lu kalimat NMEA (harus 0)\n", mati.passedChecksum());
  gpsSerial.end();
  catat(T_GPS, nmea && mati.passedChecksum() == 0);
}
void gpsLive() {
  gpsSerial.end(); gpsPower(true);
  gpsSerial.begin(9600, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
  Serial.println("Cari fix (bawa ke luar ruangan). Ketik huruf apa saja untuk berhenti.");
  TinyGPSPlus gps; uint32_t mulai = millis(), cetak = 0;
  while (!tungguHuruf(1)) {
    while (gpsSerial.available()) gps.encode(gpsSerial.read());
    if (millis() - cetak > 2000) {
      cetak = millis();
      Serial.printf("t=%lus sat=%lu %s", (millis() - mulai) / 1000, gps.satellites.isValid() ? gps.satellites.value() : 0, gps.location.isValid() ? "FIX " : "NOFIX\n");
      if (gps.location.isValid()) Serial.printf("%.6f, %.6f\n", gps.location.lat(), gps.location.lng());
    }
  }
  gpsSerial.end(); pinMode(PIN_GPS_TX, INPUT); gpsPower(false);
}

// ---- BLE ----
void tesBle() {
  Serial.println("Scan BLE 10 detik...");
  NimBLEDevice::init("");
  NimBLEScan *scan = NimBLEDevice::getScan();
  scan->setActiveScan(false);
  NimBLEScanResults r = scan->start(10, false);
  bool helm = false;
  for (int i = 0; i < r.getCount(); i++) {
    NimBLEAdvertisedDevice d = r.getDevice(i);
    std::string m = d.getManufacturerData();
    if (m.size() >= 5 && m[2] == 'P' && m[3] == 'H') { helm = true; Serial.printf("Helm PANDU terdengar: dipakai=%d RSSI=%d\n", (uint8_t)m[4], d.getRSSI()); }
  }
  Serial.printf("%d perangkat BLE terdengar%s\n", r.getCount(), helm ? "" : " (helm PANDU tidak ada)");
  int n = r.getCount(); scan->clearResults();
  catat(T_BLE, n > 0);
}

// ---- Tombol ----
bool tungguTombol(int pin, int ditekan) {
  for (uint32_t t = millis(); millis() - t < 10000; delay(5))
    if (digitalRead(pin) == ditekan) { delay(30); if (digitalRead(pin) == ditekan) { while (digitalRead(pin) == ditekan) delay(5); return true; } }
  return false;
}
void tesTombol() {
  bool diamPwr = digitalRead(PIN_PWR_BTN) == HIGH, diamSos = digitalRead(PIN_SOS) == LOW;
  Serial.printf("Tanpa ditekan: IO13=%d (harus 1), IO27=%d (harus 0)\n", digitalRead(PIN_PWR_BTN), digitalRead(PIN_SOS));
  Serial.println("Tekan tombol DAYA (SW1) dalam 10 detik...");
  bool a = tungguTombol(PIN_PWR_BTN, LOW);
  Serial.println(a ? "  terbaca" : "  tidak terbaca");
  Serial.println("Tekan tombol SOS (SW2) dalam 10 detik...");
  bool b = tungguTombol(PIN_SOS, HIGH);
  Serial.println(b ? "  terbaca" : "  tidak terbaca");
  catat(T_TOMBOL, diamPwr && diamSos && a && b);
}

// ---- Sensor air ----
void tesAir() {
  Serial.println("Butuh BATERAI (5 V sensor datang dari boost, bukan dari USB).");
  xkcPower(false); delay(500);
  int mati = analogReadMilliVolts(PIN_WATER);
  xkcPower(true); delay(1000);
  Serial.println("20 detik: tempel sensor ke wadah berisi air, lepas, tempel lagi.");
  int lo = 9999, hi = 0;
  for (uint32_t t = millis(); millis() - t < 20000; delay(500)) {
    int mv = analogReadMilliVolts(PIN_WATER); lo = min(lo, mv); hi = max(hi, mv);
    Serial.printf("  IO34 = %d mV\n", mv);
  }
  xkcPower(false);
  Serial.printf("Sensor dimatikan: %d mV (harus < 300). Min %d, maks %d mV (harus beda > 1000)\n", mati, lo, hi);
  Serial.println("vest_node menganggap BASAH bila > 1000 mV: catat apakah nilai tinggi muncul saat ADA air atau saat kering.");
  catat(T_AIR, mati < 300 && hi - lo > 1000);
}

void ringkasan() {
  Serial.println("\n===== RINGKASAN =====");
  const char *s[] = {"belum dites", "LOLOS", "GAGAL"};
  for (int i = 0; i < N_TES; i++) Serial.printf("  %-16s %s\n", NAMA[i], s[hasil[i]]);
}
void menu() {
  Serial.println("\n== UJI PCB1 VEST ==\n"
                 " a  tes otomatis (baterai, MPU, LoRa tanpa pancar, GPS, BLE)\n"
                 " 1 baterai   2 MPU6050   3 LoRa SPI   4 GPS   5 BLE\n"
                 " k  kalibrasi MPU 6 posisi\n"
                 " b  tombol   w sensor air (perlu baterai)\n"
                 " t  LoRa kirim (ANTENA WAJIB)   r LoRa terima\n"
                 " f  GPS cari fix (luar ruangan)\n"
                 " g / x  nyalakan/matikan daya GPS / sensor air (untuk diukur multimeter)\n"
                 " s  ringkasan   m menu");
}

void setup() {
  Serial.begin(115200);
  gpsPower(false); xkcPower(false);
  pinMode(PIN_PWR_BTN, INPUT_PULLUP);
  pinMode(PIN_SOS, INPUT);       // pull-down R2 di PCB
  pinMode(PIN_WATER, INPUT);
  analogSetPinAttenuation(PIN_WATER, ADC_11db);
  analogSetPinAttenuation(PIN_BAT, ADC_11db);
  delay(500);
  Serial.printf("\nBoot, alasan reset=%d (9 = brownout, daya kurang)\n", (int)esp_reset_reason());
  menu();
}

void loop() {
  static bool gpsOn = false, xkcOn = false;
  char c = tungguHuruf(100);
  switch (c) {
    case 'a': tesBaterai(); tesMpu(); tesLora(); tesGps(); tesBle(); gpsOn = false; ringkasan(); break;
    case '1': tesBaterai(); break;
    case '2': tesMpu(); break;
    case 'k': kalibrasiMpu(); break;
    case '3': tesLora(); break;
    case '4': tesGps(); gpsOn = false; break;
    case '5': tesBle(); break;
    case 'b': tesTombol(); break;
    case 'w': tesAir(); xkcOn = false; break;
    case 't': tesKirim(); break;
    case 'r': tesTerima(); break;
    case 'f': gpsLive(); gpsOn = false; break;
    case 'g': gpsOn = !gpsOn; gpsPower(gpsOn); Serial.printf("Daya GPS %s: ukur pad U9.1 ke GND (%s)\n", gpsOn ? "NYALA" : "MATI", gpsOn ? "sekitar 3,3 V" : "mendekati 0 V"); break;
    case 'x': xkcOn = !xkcOn; xkcPower(xkcOn); Serial.printf("Daya sensor air %s: ukur pad U10.2 ke GND (%s)\n", xkcOn ? "NYALA" : "MATI", xkcOn ? "sekitar 5 V, perlu baterai" : "mendekati 0 V"); break;
    case 's': ringkasan(); break;
    case 'm': menu(); break;
  }
}
