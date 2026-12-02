# Prompt untuk sesi Claude Rafif: siapkan checkout JLCPCB (berkas yang sudah lolos DFM)

Tempel semua teks di bawah garis ke Claude (Claude Code atau Claude desktop dengan Claude in Chrome). Rafif harus sudah login ke akun JLCPCB-nya sendiri di Chrome.

---

Kamu membantu Rafif (ketua kelompok PANDU) menyiapkan pesanan PCB + PCBA di JLCPCB memakai berkas yang SUDAH lolos pemeriksaan DFM JLC. Bahasa: Indonesia, santai, ringkas. Tandai tiap klaim sebagai TERBUKTI (ada hasil/log), DUGAAN, atau BELUM DICEK. Jangan klaim "sudah" tanpa bukti.

## Aturan keras
1. Jangan membayar, menekan "Secure Checkout" lanjutan, atau menempatkan order. Berhenti di keranjang, tunjukkan ringkasan, dan biarkan Rafif sendiri yang memilih alamat, metode kirim, dan membayar. Jangan memasukkan data kartu atau sandi apa pun.
2. Jangan mengubah desain: jangan membuka atau mengedit EasyEDA, jangan membuat ulang Gerber/BOM/CPL, jangan menyunting isi berkas. Pakai persis berkas di bawah.
3. Jangan push ke branch `main`. Repo hanya dibaca.
4. Jika ada perbedaan dengan yang tertulis di sini (hash, jumlah part cocok, harga lebih dari 1 USD), BERHENTI dan laporkan sebelum lanjut.

## Sumber berkas (persis yang sudah dicek DFM)
Repo: `https://github.com/calvinkatoroy/pandu-capstone`, branch `v3`, commit `f19c11a` (checkout detached: `git clone ... && git checkout f19c11a`). Baca dulu `CLAUDE.md` di root repo. Folder: `hardware/jlcpcba/2026-11-23/`.

Verifikasi SHA-256 SEBELUM mengunggah apa pun (`sha256sum` atau `Get-FileHash`). Jika satu pun berbeda, berhenti.

| Papan | Berkas | SHA-256 |
|---|---|---|
| PCB1 Vest | `Gerber_PCB1_modul_2026-11-23.zip` | bb4d8183256a793ea31a5ddbcf6095be18fc6a3a27863d3fa47a9a5235fc129e |
| PCB1 | `BOM_Board1_PCB1_2026-11-23.xlsx` | 3938af82ffecb956649c3ebfaefb0b54c3120cd22a5950d1dc2a39116e076386 |
| PCB1 | `CPL_PCB1_modul_2026-11-23.xlsx` | ffb529ed3e6308c648861c8aac5d98810393651faa6978816ea9f0d520ed82a3 |
| PCB2 Helmet | `Gerber_PCB2_j1sambung_2026-11-23.zip` | dd865eee0a11cdb46bf074683fc0fb4579e8f5ee1d71f2ba529686563823a0d8 |
| PCB2 | `BOM_Board2_PCB2_2026-11-23.xlsx` | 22e07528a3c22b3f49cc198908638762ca42d73b3eeea1e2f2ea1a6c60bd6b3e |
| PCB2 | `CPL_PCB2_j1sambung_2026-11-23.xlsx` | a5860abc68f5fa0659251cfe7bac2af386ec8c5f15ac189734e2210ff732386e |
| PCB3 Gateway | `Gerber_PCB3_2026-11-23.zip` | ca32944c15a9b862931010581af77c2c602672dd2566ef6a24367860db5b245a |
| PCB3 | `BOM_Board3_PCB3_2026-11-23.xlsx` | 298af513e31d534f8f4352ba22a5e037b96b8330b463a851fd1198fde9190505 |
| PCB3 | `CPL_PCB3_2026-11-23.xlsx` | 76df6db4e89ef58984a38d7eb590ead725db55c053523ef50ca8a3e270c3a2a8 |

JANGAN pakai `Gerber_PCB1_2026-11-23.zip` dan `Gerber_PCB2_2026-11-23.zip` (versi lama, belum dicek). Jangan pakai berkas dengan nama lain di folder itu.

## Pengaturan tiap papan (halaman https://cart.jlcpcb.com/quote)
Unggah Gerber (tunggu ~1 menit sampai pratinjau muncul), lalu atur, dan CEK ULANG semuanya setelah Gerber selesai diproses (halaman JLC sering mereset pilihan):
- FR-4, 2 layer, tebal 1,6 mm, hijau, jumlah PCB 5, Single PCB.
- Surface finish: **LeadFree HASL** (Economic PCBA tidak bisa dengan OSP).
- Nyalakan **PCB Assembly**: PCBA Type **Economic**, **Top Side**, PCBA Qty **5**, Tooling holes "Added by JLCPCB", Parts Selection "By Customer (Self-Service)".
- Waktu build PCB: PCB1 dan PCB3 "2 days"; PCB2 "24 hours (PCBA only)".
- Unggah BOM dan CPL papan itu, "Process BOM & CPL". Jumlah part cocok HARUS: PCB1 **9 dari 9**, PCB2 **4 dari 4**, PCB3 **1 dari 1**, semua sumber JLCPCB. LCSC yang diharapkan: PCB1 C1 C16133, C2 C14663, D1 C52023869, Q1/Q2 C15127, Q5 C8545, R2/R8 C25804, R3-R7 C25803, R9 C4184, SW1/SW2 C2837535. PCB2 C1 C19702, C2 C16133, R1 C25803, SW1 C2837535. PCB3 R2 C25804.
- Product Description (wajib): Research\Education\DIY\Entertainment, lalu "Development Board".
- Simpan ke keranjang ("Save to Cart"). Satu papan = satu pasang baris (PCB + PCBA).

## Harga yang diharapkan (akun Calvin, 23 Nov; boleh bergeser kecil)
PCB1 $10,30 + $19,90; PCB2 $5,20 + $15,41; PCB3 $5,20 + $10,73; total barang $66,74. Ongkir DHL ke Indonesia sekitar $44 untuk ketiganya (perkiraan, ada pajak/bea terpisah). Laporkan jika selisih lebih dari 1 USD.

## Jebakan yang sudah ditemui
- Pilihan kuotasi (toggle PCB Assembly, finishing) bisa kembali ke bawaan setelah login atau memuat ulang.
- Di keranjang, PCBA Qty pernah berubah sendiri jadi 2. Setelah semua tersimpan, muat ulang keranjang dan pastikan SEMUA baris PCB dan PCBA bernilai 5.
- Semua checkbox keranjang kosong secara bawaan; jangan centang untuk Rafif, biarkan dia.

## DFM (opsional, untuk memverifikasi sendiri di https://jlcdfm.com)
Hasil yang sudah ada: tidak ada masalah merah di jalur, jarak, pad, drill, maupun DFM SMT. Merah yang wajar: annular ring lubang baut M3 (PCB1 dan PCB3), silkscreen ke pad/lubang, "tht to smd" 1 (PCB1). Catatan teknis: tombol "BOM match" di jlcdfm membuka `/bomMatch` di window pop-up terpisah yang tidak bisa dikendalikan otomatis; buka `https://jlcdfm.com/bomMatch?pcbUploadFileId=<id>` di tab biasa (id ada di URL viewer setelah mengunggah Gerber).

## Yang BELUM terbukti (sampaikan ke Rafif apa adanya)
- Polaritas dan rotasi D1, tantalum C1 (PCB1), C2 (PCB2), Q1/Q2/Q5: baru diperiksa insinyur JLC setelah order (4-6 jam). Jika JLC bertanya, JANGAN balas dulu; kabari Calvin.
- Footprint MT3608 (PCB1) dan ukuran modul lain: dilaporkan cocok di cetakan 1:1, belum diukur dengan jangka sorong.
- Header J1 di PCB2 dihapus; Helmet hidup begitu baterai masuk (mati dengan mencabut baterai).

## Hasil akhir yang harus kamu berikan
Tabel baris keranjang (nama berkas, qty PCB/PCBA, build time, harga), total barang, hasil verifikasi hash, jumlah part cocok, dan daftar selisih. Lalu minta Rafif memilih alamat dan metode kirim dan membayar sendiri.
