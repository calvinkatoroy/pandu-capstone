# Panduan solder mandiri: PCB1 (Vest), PCB2 (Helmet), PCB3 (Gateway)

Per 26 November 2026. Jumlah di bawah untuk **satu unit per papan**.

Sumber dan tingkat keyakinan:
- **TERBUKTI**: netlist `hardware/netlist/PCB1-3.tel` dan BOM/CPL pesanan `hardware/jlcpcba/2026-11-23/`.
- **DUGAAN**: sisi dan tinggi pemasangan dari model 3D casing, ukuran dari listing toko.
- **BELUM DICEK**: semua urutan pin di modul fisik. Cocokkan dengan tulisan di modul sebelum menyolder.

## 0. Sudah dipasang pabrik (JLC), jangan disolder lagi, cukup diperiksa

| Papan | Komponen | Fungsi |
|---|---|---|
| PCB1 | C1 100 uF, C2 100 nF | penstabil 3V3 dan pembacaan baterai |
| PCB1 | D1 SS14 | mencegah arus USB DevKit balik ke boost |
| PCB1 | Q1, Q2 AO3401A; Q5 2N7002 | saklar daya GPS dan sensor air |
| PCB1 | R2, R8 10 k; R3-R7 100 k; R9 20 k | pull-up/pull-down dan pembagi tegangan |
| PCB1 | SW1 (daya), SW2 (SOS) | tombol 6x6 |
| PCB2 | C1 10 uF, C2 100 uF, R1 100 k, SW1 | penstabil daya dan tombol on/off |
| PCB3 | R2 10 k | pull-up CS kartu SD |

Saat papan tiba: bandingkan dengan tabel ini, cek D1 dan C1 (berpolaritas) terhadap silkscreen, dan cari solderan yang menjembatani.

## 1. PCB1 Vest: disolder sendiri

"Atas" = sisi tombol (menghadap tutup casing). "Bawah" = sisi sebaliknya (menghadap lantai).

| Ref | Bagian | Pin | Sisi (DUGAAN) | Fungsi | Cara pasang |
|---|---|---|---|---|---|
| U7 | Modul TP4056 berproteksi (HW-373) | 6 pad | **bawah** | proteksi baterai (cas USB tidak dipakai di casing) | rata menempel papan, pakai potongan kaki sebagai penghubung |
| U2 | Boost MT3608 | 4 pad | atas | menaikkan baterai ke 5,0 V | rata, kaki tembus. **Setel 5,0 V dulu** |
| U3 | ESP32 DevKit V1 **30 pin** | 15 + 15 | atas | otak Vest | **disolder langsung, tanpa socket** (casing tidak muat) |
| U8 | GY-521 (MPU6050) | header 1x8 | atas | deteksi jatuh | header pin biasa, tanpa socket |
| U9 | GPS NEO-6M (GY-NEO6MV2) + antena | header 1x4 | atas | posisi | header pin; antena menghadap tutup |
| U6 | Breakout LoRa Ra-02 433 MHz (28x20 mm) | 2 x 1x8, jarak deret 25,4 | atas | radio ke Gateway | boleh female header di PCB (bisa dilepas); antena U.fl |
| U10 | Header 4x1 male (footprint JST XH) | 4 | atas | colokan sensor air XKC-Y25-V | pitch 2,54 di footprint 2,5: pas agak longgar |
| BT1 | Holder 18650 | 2 | atas | baterai | **terakhir**. Pin 74,3 mm vs pad 70,0 mm: ditekuk |

### Pad ke label modul (TERBUKTI dari netlist)
| Modul | Nomor pad = fungsi |
|---|---|
| U7 TP4056 | 1 OUT+, 2 B+, 3 B-, 4 OUT-, 5 IN+ (tidak tersambung), 6 IN- |
| U2 MT3608 | 1 VIN+, 2 VIN-, 3 VOUT-, 4 VOUT+ |
| U8 GY-521 | **8 VCC (3V3)**, 7 GND, 6 SCL, 5 SDA, 1-4 tidak tersambung |
| U9 GPS | 1 VCC, 2 RX modul, 3 TX modul, 4 GND |
| U10 sensor air | **1 sinyal, 2 VCC 5 V, 3 GND**, 4 kosong |
| BT1 | 1 plus, 2 minus (**bukan GND**, lewat B- TP4056) |

**Awas sensor air:** menurut catatan tim, kabel XKC: coklat VCC, kuning sinyal, biru GND, hitam opsi (belum diukur). Jadi urutan ke pad adalah **kuning, coklat, biru, hitam**. Urutan di housing konektor bawaan bisa berbeda; susun ulang menurut warna. Salah pasang bisa merusak sensor atau pin ESP32.

### Urutan kerja PCB1
1. Tanpa baterai. Periksa komponen JLC.
2. Flash firmware `vest_node` ke DevKit **sebelum** disolder, dan tes dengan USB (lubang USB casing sudah ditutup).
3. Solder U7 (bawah), lalu U2.
4. Cek tidak ada hubungan singkat: `VBAT_RAW`-GND, 5V-GND.
5. Beri 3,7 V dari power supply terbatas arus, putar trimmer MT3608 sampai keluaran **5,0 +/- 0,1 V**. **Wajib sebelum DevKit disolder.**
6. Solder DevKit. Cek kontinuitas: katoda D1 ke pin **VIN** DevKit, kaki 3V3 ke jalur 3V3. Potong kaki yang menonjol di bawah (maksimal sekitar 3 mm dari papan; di model cuma 0,5 mm dari lantai casing).
7. Solder U8, U9, U6, U10.
8. Pasang antena LoRa **sebelum** radio menyala.
9. Solder holder. Cek polaritas dengan multimeter sebelum memasukkan sel.
10. Uji menurut `CHECKLIST_UJI_RAKIT.md` bagian 1 dan 2.

## 2. PCB2 Helmet: disolder sendiri

| Ref | Bagian | Pin | Sisi (DUGAAN) | Fungsi | Cara pasang |
|---|---|---|---|---|---|
| U7 | Modul TP4056 berproteksi | 6 pad | atas (sisi tombol) | proteksi baterai | rata |
| U1 | ESP32-C3 SuperMini | 8 + 8 | atas | menyiarkan beacon BLE helm | solder ke pad (minimal pad 13-16, sebaiknya semua) |
| H2 | Holder 18650 | 2 | **bawah** (menghadap lantai casing) | baterai | terakhir; pin ditekuk |

| Pad | Fungsi (TERBUKTI) |
|---|---|
| U1.13 | tombol on/off |
| U1.14 | 3V3 |
| U1.15 | GND |
| U1.16 | pin **5V** SuperMini, dari `VBAT_RAW` |
| U7 | 1 OUT+, 2 B+, 3 B-, 4 OUT-, 6 IN- |
| H2 | 1 plus, 2 minus |

Urutan: flash `helmet_node` lewat USB SuperMini, solder U7, U1, lalu holder. **Cocokkan pad 16 dengan pin 5V di modul fisik** (kalau masuk ke 3V3, modul bisa rusak). Holder di sisi bawah: pastikan ujung plus benar-benar ke pad 1. Tidak ada saklar: helm menyala begitu sel masuk.

## 3. PCB3 Gateway: disolder sendiri

| Ref | Bagian | Pin | Fungsi |
|---|---|---|---|
| U5 | ESP32 DevKitC **38 pin** (19 + 19) | 38 | otak Gateway |
| U1 | Breakout LoRa Ra-02 433 MHz | 2 x 1x8 | menerima paket Vest |
| H1 | Header 1x6 ke modul microSD (di luar papan, pakai kabel pendek) | 6 | penyimpanan log |

**Cek dulu:** footprint U5 di netlist adalah DevKitC **38 pin**. DevKit V1 30 pin **tidak cocok** di PCB3.

H1 (TERBUKTI): 1 GND, 2 5V, 3 MISO, 4 MOSI, 5 SCK, 6 CS. Sambung ke modul menurut **label**, bukan posisi.

## Pad LoRa Ra-02 (PCB1 U6, PCB3 U1)
| Pad | Label breakout | Pad | Label breakout |
|---|---|---|---|
| 1 | GND | 16 | GND |
| 2 | GND | 15 | NSS |
| 3 | 3.3V | 14 | MOSI |
| 4 | RST | 13 | MISO |
| 5 | DIO0 | 12 | SCK |
| 6-8 | DIO1-3 (tidak dipakai) | 10-11 | DIO4-5 (tidak dipakai) |
| | | 9 | GND |

Hanya 3,3 V. Jangan transmit tanpa antena. Foto pinout dari produk: cocokkan dengan modul fisik.

## Belanja pendukung (tiga papan)
| Barang | Jumlah |
|---|---|
| ESP32 DevKit V1 30 pin / DevKitC 38 pin / SuperMini C3 | 1 / 1 / 1 |
| TP4056 berproteksi (versi dengan B+ B- OUT+ OUT-) | 2 |
| MT3608, GY-521, GPS NEO-6M, XKC-Y25-V | 1 masing-masing |
| Breakout Ra-02 433 MHz + antena U.fl | 2 + 2 |
| Holder 18650 + sel 18650 | 2 + 2 |
| Modul microSD + kartu FAT32 | 1 |
| Header male 2,54 mm (strip 40 pin) | 2 strip |
| Header female 1x8 (opsional, untuk Ra-02) | 4 |
| Timah, flux, kawat kecil, heat shrink, tang potong, multimeter | |

## Aturan aman
- Jangan menyolder dengan sel terpasang. Sel 18650 yang terhubung singkat bisa terbakar.
- Sebelum daya pertama: ukur hubungan singkat tiap jalur daya ke GND.
- Setelah menyolder holder, ukur polaritas di pad sebelum memasukkan sel.
- Daya pertama dengan power supply terbatas arus kalau ada.
