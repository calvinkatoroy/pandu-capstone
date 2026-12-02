# Uji modul PCB1 (Vest)

Firmware tes lewat serial monitor 115200. Sudah lolos kompilasi; **belum diuji di papan**.

## 0. Sebelum diberi daya
1. **MT3608 harus sudah disetel 5,0 V.** Kalau belum atau ragu, **jangan pasang baterai**: keluarannya tersambung ke VIN DevKit lewat D1. Cara menyetel setelah DevKit terpasang: angkat satu kaki D1, pasang baterai, ukur sisi MT3608 (VOUT+) ke GND, putar trimmer sampai 5,0 V, cabut baterai, solder D1 lagi.
2. Tanpa baterai dan USB, pastikan **tidak** bunyi antara: 3V3-GND, 5V-GND, B+ dan B-, B- dan GND.
3. **Antena LoRa terpasang.**

## 1. Upload
Tutup serial monitor lain, lalu dari folder `pandu-capstone/firmware/test_pcb1`:

```powershell
pio run -t upload --upload-port COM7
```

```powershell
pio device monitor --port COM7
```

## 2. Urutan tes

| Langkah | Daya | Ketik | Lolos kalau |
|---|---|---|---|
| Otomatis | USB | `a` | MPU, LoRa, GPS, BLE LOLOS (baterai GAGAL itu wajar tanpa baterai) |
| Tombol | USB | `b` | kedua tombol terbaca |
| GPS fix | USB, di luar ruangan | `f` | muncul FIX dan koordinat (bisa beberapa menit) |
| LoRa kirim | USB | `t` lalu `y` | 5 paket: TxDone=1, DIO0=1 |
| Baterai | baterai | `1` | 3000-4300 mV dan dekat dengan multimeter |
| Sensor air | baterai + USB | `w` | mV berubah > 1000 antara kering dan basah |
| Ringkasan | | `s` | |

## 3. Ukur tegangan (multimeter, hitam ke GND)

| Titik | Harapan | Cara |
|---|---|---|
| U8.8 (VCC GY-521) | 3,2-3,4 V | langsung |
| U2 VOUT+ | 4,9-5,1 V | dengan baterai |
| U9.1 (VCC GPS) | 3,3 V / 0 V | tekan `g` untuk nyala/mati |
| U10.2 (VCC sensor air) | 5 V / 0 V | tekan `x`, perlu baterai |

## Kalau gagal

| Gejala | Cek |
|---|---|
| `alasan reset=9` atau restart saat `t` | daya kurang: kabel/port USB lain, atau pasang baterai |
| MPU: tidak ada alamat I2C | U8 pad 8 = 3V3, SDA IO21, SCL IO22, arah modul tidak terbalik |
| LoRa.begin gagal | pad 3 = 3V3, CS IO5, SCK 18, MISO 19, MOSI 23, RST 25 |
| TxDone=1 tapi DIO0=0 | jalur DIO0 (U6.5 ke IO26) |
| GPS 0 karakter | TX modul ke IO16 (pad U9.3), VCC saat dinyalakan |
| GPS masih mengirim saat dimatikan | Q1 / R3, atau modul mendapat daya dari jalur lain |

Setelah semua lolos, upload `firmware/vest_node`.
