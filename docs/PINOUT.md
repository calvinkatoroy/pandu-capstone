# Pinout PCB1 (Vest), PCB2 (Helm), PCB3 (Gateway)

Per 1 Desember 2026.

- **TERBUKTI (dari file):** posisi pad, nomor pad, dan net diambil dari Gerber yang dipesan (`hardware/jlcpcba/2026-11-23/`). Nama GPIO cocok dengan `hardware/netlist/check_netlist.py`.
- **BELUM DICEK:** urutan pin di modul fisik. **Sambung menurut tulisan di modul**, bukan menurut posisi.
- Gambar dibuat ulang dengan `python docs/pinout/buat_pinout.py`.

**Cara membaca gambar:** dilihat dari sisi atas. Samakan arah papan dengan gambar lewat posisi tombol dan deretan lubang modul. Kalau papan dibalik untuk menyolder, kiri-kanan terbalik.

**Sebelum menyolder, tes GND:** multimeter mode bunyi, satu probe di pad GND DevKit/SuperMini, probe lain di pad yang di gambar berwarna hitam. Harus bunyi.

## PCB3 Gateway

![PCB3](pinout/PCB3.png)

### microSD (H1)

Pad **1 (GND) berbentuk kotak**, lima lainnya bulat. Kalau DevKit ada di sebelah kanan H1, GND paling bawah dan CS paling atas.

| Pad H1 | Fungsi | GPIO ESP32 | Tulisan yang mungkin ada di modul SD |
|---|---|---|---|
| 1 (kotak) | GND | GND | GND |
| 2 | 5 V | 5V | VCC, 5V |
| 3 | MISO | IO35 | MISO, DO |
| 4 | MOSI | IO32 | MOSI, DI |
| 5 | SCK | IO25 | SCK, CLK |
| 6 | CS | IO33 | CS, SS |

⚠️ H1 mengeluarkan **5 V**. Pakai modul SD yang punya regulator (menerima 5 V). Modul yang hanya 3,3 V bisa rusak.

### LoRa Ra-02 (U1)

Lihat tabel LoRa di bawah. CS = IO5, RST = **IO14**, DIO0 = IO26.

### DevKitC 38 pin (U5)

Pad kotak = **3V3**. USB DevKit menghadap sisi bawah gambar (ujung 5V), cocokkan dengan tulisan di modul (DUGAAN). Pin yang dipakai ada di gambar. DevKit 30 pin **tidak cocok** di papan ini.

## PCB1 Vest

![PCB1](pinout/PCB1.png)

DevKit V1: USB menghadap sisi bawah gambar (ujung VIN dan 3V3). Cocokkan dengan tulisan di modul (DUGAAN).

| Modul | Pad: fungsi (GPIO) |
|---|---|
| U8 GY-521 | 8 VCC 3V3, 7 GND, 6 SCL (IO22), 5 SDA (IO21), 1-4 kosong |
| U9 GPS | 1 VCC (lewat saklar IO4), 2 RX modul (dari IO17), 3 TX modul (ke IO16), 4 GND |
| U10 sensor air | 1 sinyal (ke IO34 lewat pembagi), 2 VCC 5 V (saklar IO32), 3 GND, 4 kosong |
| U7 TP4056 (sisi bawah) | 1 OUT+, 2 B+, 3 B-, 4 OUT-, 5 IN+ (kosong), 6 IN- |
| U2 MT3608 | 1 VIN+, 2 VIN-, 3 VOUT-, 4 VOUT+ (**setel 5,0 V sebelum DevKit dipasang**) |
| BT1 holder | 1 plus, 2 minus |

Kabel XKC menurut catatan tim (**belum diukur**): kuning = sinyal (1), coklat = VCC (2), biru = GND (3), hitam = 4.

## PCB2 Helm

![PCB2](pinout/PCB2.png)

| Modul | Pad: fungsi |
|---|---|
| U1 SuperMini | 13 GPIO4 (tombol), 14 3V3, 15 GND, 16 5V; pad 1-12 tidak tersambung |
| U7 TP4056 | 1 OUT+, 2 B+, 3 B-, 4 OUT-, 6 IN- |
| H2 holder (sisi bawah) | 1 plus, 2 minus |

Cocokkan pad 16 dengan pin **5V** di SuperMini fisik sebelum menyolder (USB-C di sisi atas gambar, DUGAAN).

## LoRa Ra-02 (PCB1 U6 dan PCB3 U1)

| Pad | Label | PCB1 | PCB3 |
|---|---|---|---|
| 1, 2, 9, 16 | GND | GND | GND |
| 3 | 3.3V (jangan 5 V) | 3V3 | 3V3 |
| 4 | RST | IO25 | IO14 |
| 5 | DIO0 | IO26 | IO26 |
| 12 | SCK | IO18 | IO18 |
| 13 | MISO | IO19 | IO19 |
| 14 | MOSI | IO23 | IO23 |
| 15 | NSS (CS) | IO5 | IO5 |
| 6-8, 10-11 | DIO1-5 | kosong | kosong |

Pasang antena sebelum radio menyala.

## Awas: B- bukan GND

Minus baterai (pad **2 holder** dan **B-** TP4056, warna oranye di gambar) tidak boleh tersambung ke GND. Kalau disambung, proteksi baterai terlewati.
