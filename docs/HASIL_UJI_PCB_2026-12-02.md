# Hasil uji PCB1 (Vest) dan PCB3 (Gateway), 2 Desember 2026

Diuji di meja, jarak dekat, kunci bawaan (`PANDU_KEY` dev) di kedua sisi. Label: **TERBUKTI** (ada log serial), **BELUM DICEK**.

## PCB1 Vest (COM7)

| Modul | Hasil | Catatan |
|---|---|---|
| Baterai (IO35) | TERBUKTI | 3822 mV, bandingkan dengan multimeter |
| MPU6050 | TERBUKTI | chip MPU6500 (WHO 0x70), diam 0,82 g, `vest_node` mengkalibrasi jadi 1,00 g |
| LoRa SPI, RST, DIO0, kirim | TERBUKTI | RegVersion 0x12, reset ok, 5/5 paket TxDone dan DIO0=1 |
| GPS | TERBUKTI | u-blox, 43 kalimat NMEA sah, 0 rusak, mati bersih saat dimatikan |
| GPS fix | BELUM DICEK | di dalam ruangan NOFIX, perlu luar ruangan |
| BLE | TERBUKTI | 8 perangkat terdengar; helm PANDU tidak ada (helm belum dinyalakan) |
| Tombol daya dan SOS | TERBUKTI (uji sebelumnya) | keduanya terbaca |
| Sensor air | TERBUKTI (uji sebelumnya) | kering 142 mV, ada air 3150 mV; uji lagi dengan air ditahan beberapa detik |

## PCB3 Gateway (COM8)

| Modul | Hasil | Catatan |
|---|---|---|
| LoRa SPI dan RST | TERBUKTI | sama seperti Vest |
| microSD | TERBUKTI | SDHC 30528 MB, tulis dan baca balik sama |
| LoRa terima | TERBUKTI | 5/5 paket tes, RSSI sekitar -62 dBm, SNR 9 |
| DIO0 sisi Gateway | BELUM DICEK | Gateway belum memancar |
| Folder `/Pandu` di SD | BELUM DICEK | boot tanpa error, isi kartu belum dibaca |
| WiFi | BELUM DICEK | kadang nyambung (`wifi:1` di uji sebelumnya), pada uji akhir tetap 0 selama sekitar 25 detik |

## Tautan Vest ke Gateway (paket asli `vest_node`)

| Cek | Hasil |
|---|---|
| Heartbeat HB dikirim tiap 30 s | TERBUKTI, seq 52535 dan 52536 |
| Gateway menerima dan **tidak menolak** (HMAC cocok) | TERBUKTI, vest_id 1, bat 3816 mV, RSSI -66 dBm, SNR 9,5 |
| Skala g di `vest_node` | TERBUKTI, g = 1,00 saat diam, `sens` = 0 |

## Belum diuji

- SOS, FALL, MOB lewat paket asli (butuh tombol dan jatuhan fisik)
- Unggah ke dashboard
- Jarak 10, 50, 100 m
- Helm PANDU (BLE)
- Kunci `PANDU_KEY` sendiri (sekarang kunci bawaan)
- Dioda D1 dan arus bocor USB-baterai

Kondisi akhir: Vest berisi `vest_node`, Gateway berisi `gateway`.
