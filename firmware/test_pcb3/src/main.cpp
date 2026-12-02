// Uji modul PCB3 (Gateway) lewat serial monitor 115200. Ketik satu huruf untuk menjalankan tes.
// Pin sama dengan firmware/gateway. Radio LoRa HANYA memancar di tes 't' (setelah konfirmasi antena).
// MENIMPA firmware gateway di board: setelah selesai upload ulang firmware/gateway.
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <LoRa.h>
#include "pandu_mac.h"

constexpr int PIN_LORA_CS = 5, PIN_LORA_RST = 14, PIN_LORA_DIO0 = 26;
constexpr int PIN_SD_CS = 33, PIN_SD_SCK = 25, PIN_SD_MISO = 35, PIN_SD_MOSI = 32;
SPIClass sdSpi(HSPI);
bool loraOk = false;

enum Hasil { BELUM, LOLOS, GAGAL };
enum Tes { T_LORA, T_SD, T_TX, N_TES };
const char *NAMA[N_TES] = {"LoRa SPI+RST", "microSD", "LoRa TX+DIO0"};
Hasil hasil[N_TES];
void catat(Tes t, bool ok) { hasil[t] = ok ? LOLOS : GAGAL; Serial.printf(">> %s: %s\n", NAMA[t], ok ? "LOLOS" : "GAGAL"); }

char tungguHuruf(uint32_t ms) {
  for (uint32_t t = millis(); millis() - t < ms; delay(5))
    if (Serial.available()) { char c = Serial.read(); if (c > ' ') return c; }
  return 0;
}

// ---- LoRa ----
uint8_t loraReg(uint8_t alamat, int tulis = -1) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_LORA_CS, LOW);
  SPI.transfer(tulis < 0 ? alamat : alamat | 0x80);
  uint8_t v = SPI.transfer(tulis < 0 ? 0 : tulis);
  digitalWrite(PIN_LORA_CS, HIGH);
  SPI.endTransaction();
  return v;
}
bool loraMulai() {
  if (loraOk) LoRa.end();
  LoRa.setPins(PIN_LORA_CS, PIN_LORA_RST, PIN_LORA_DIO0);
  pinMode(PIN_LORA_DIO0, INPUT);   // pustaka LoRa tidak mengaturnya; tanpa ini digitalRead selalu 0
  loraOk = LoRa.begin(433E6);
  if (loraOk) { LoRa.enableCrc(); LoRa.setSyncWord(PANDU_SYNC_WORD); }
  return loraOk;
}
void tesLora() {
  if (!loraMulai()) {
    Serial.println("LoRa.begin gagal: cek 3V3 (U1 pad 3), CS IO5, SCK IO18, MISO IO19, MOSI IO23, RST IO14.");
    catat(T_LORA, false); return;
  }
  uint8_t versi = loraReg(0x42);
  loraReg(0x39, 0xAB);
  uint8_t tulisan = loraReg(0x39);
  uint8_t modeSebelum = loraReg(0x01);           // RegOpMode: bit 7 = mode LoRa (diset oleh LoRa.begin)
  digitalWrite(PIN_LORA_RST, LOW); delay(2); digitalWrite(PIN_LORA_RST, HIGH); delay(10);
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
    loraReg(0x12, 0xFF);
    loraReg(0x40, 0x40);                         // DIO0 = TxDone
    LoRa.beginPacket(); LoRa.printf("TES PCB3 %d", i); LoRa.endPacket(true);
    uint32_t t = millis(); bool dio = false;
    while (millis() - t < 3000 && !dio) dio = digitalRead(PIN_LORA_DIO0);
    bool flag = loraReg(0x12) & 0x08;
    Serial.printf("Paket %d: TxDone chip=%d, pin DIO0=%d\n", i, flag, dio);
    ok += dio && flag;
    delay(1000);
  }
  catat(T_TX, ok == 5);
}
void tesTerima() {
  if (!loraMulai()) { Serial.println("LoRa gagal mulai."); return; }
  Serial.println("Menerima 40 detik. Di Vest (test_pcb1) ketik t lalu y...");
  int n = 0;
  for (uint32_t t = millis(); millis() - t < 40000; delay(5)) {
    if (!LoRa.parsePacket()) continue;
    String s; while (LoRa.available()) s += (char)LoRa.read();
    Serial.printf("[%d] RSSI %d dBm, SNR %.1f: %s\n", ++n, LoRa.packetRssi(), LoRa.packetSnr(), s.c_str());
  }
  Serial.printf("Total paket: %d\n", n);
}

// ---- microSD (bus SPI sendiri, terpisah dari LoRa) ----
void tesSd() {
  Serial.printf("Level diam MISO(IO35) dengan pull-down: ");
  pinMode(PIN_SD_MISO, INPUT_PULLDOWN); delay(5);
  Serial.printf("%d (modul SD punya pull-up: 1 = modul bertenaga dan tersambung)\n", digitalRead(PIN_SD_MISO));
  SD.end();
  sdSpi.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  if (!SD.begin(PIN_SD_CS, sdSpi, 4000000)) {
    Serial.println("SD.begin gagal. Cek: kartu terpasang dan FAT32, 5 V di H1 pad 2, CS IO33, SCK IO25, MOSI IO32, MISO IO35.");
    catat(T_SD, false); return;
  }
  const char *jenis[] = {"tidak ada", "MMC", "SD", "SDHC", "?"};
  Serial.printf("Kartu: %s, %llu MB\n", jenis[min((int)SD.cardType(), 4)], SD.cardSize() / (1024 * 1024));
  const char *isi = "PANDU gateway tes SD 0123456789";
  File f = SD.open("/tes_pcb3.txt", FILE_WRITE);
  bool tulis = f && f.print(isi) == strlen(isi);
  if (f) f.close();
  f = SD.open("/tes_pcb3.txt", FILE_READ);
  String baca = f ? f.readString() : "";
  if (f) f.close();
  SD.remove("/tes_pcb3.txt");
  Serial.printf("Tulis=%d, baca balik %s\n", tulis, baca == isi ? "sama" : "BEDA");
  catat(T_SD, tulis && baca == isi);
}

void ringkasan() {
  Serial.println("\n===== RINGKASAN =====");
  const char *s[] = {"belum dites", "LOLOS", "GAGAL"};
  for (int i = 0; i < N_TES; i++) Serial.printf("  %-16s %s\n", NAMA[i], s[hasil[i]]);
}
void menu() {
  Serial.println("\n== UJI PCB3 GATEWAY ==\n"
                 " a  otomatis (LoRa SPI, microSD)\n"
                 " 1 LoRa SPI+RST   2 microSD\n"
                 " t  LoRa kirim (ANTENA WAJIB)   r LoRa terima\n"
                 " s  ringkasan   m menu");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("\nBoot, alasan reset=%d (9 = brownout, daya kurang)\n", (int)esp_reset_reason());
  menu();
}

void loop() {
  switch (tungguHuruf(100)) {
    case 'a': tesLora(); tesSd(); ringkasan(); break;
    case '1': tesLora(); break;
    case '2': tesSd(); break;
    case 't': tesKirim(); break;
    case 'r': tesTerima(); break;
    case 's': ringkasan(); break;
    case 'm': menu(); break;
  }
}
