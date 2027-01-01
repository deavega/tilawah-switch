# Tilawah Switch

<img src="docs/ikon.png" width="96" alt="Ikon Tilawah Switch">

Pembaca Al-Qur'an luring untuk **Nintendo Switch**, dengan terjemahan Kemenag, tajwid berwarna, murotal, **jadwal salat**, dan **arah kiblat**. Mushaf di kiri, terjemahan di kanan.

<p align="center"><img src="docs/mock.png" width="760" alt="Tilawah di Nintendo Switch"></p>

![Tampilan](docs/tampilan.png)

> Ada masalah? Laporkan lewat [issue](https://github.com/deavega/tilawah-switch/issues) dengan menyebut model konsol.

Versi lain: [PSP dan PS Vita](https://github.com/deavega/tilawah) · [Nintendo DS](https://github.com/deavega/tilawah-ds) · [Nintendo 3DS](https://github.com/deavega/tilawah-3ds)

## Fitur

- Teks Mushaf Standar Indonesia dengan huruf LPMQ Isep Misbah, mengalir seperti mushaf
- Dua tampilan bacaan: mushaf dan terjemahan berdampingan, atau mushaf selebar layar
- Terjemahan Kemenag Edisi Penyempurnaan 2019, catatan kaki, dan transliterasi
- Tajwid berwarna; tiap ayat bisa dibuka hukum bacaannya beserta alasannya, plus 35 materi tajwid; 151 contoh bisa didengar langsung di kata yang dimaksud, tanpa perlu paket murotal (X)
- Cari `yasin`, `2:255`, `baqarah 255`, `juz 30`, atau kata terjemahan
- Murotal Syekh Mahmud Khalil Al-Husary per ayat, dengan pengulangan untuk hafalan
- Jadwal salat sebulan untuk 514 kabupaten/kota di Indonesia, tanpa internet
- Arah kiblat dengan posisi matahari dan sensor gerak konsol
- Posisi baca tersimpan otomatis, penanda, 4 tema, 3 ukuran huruf; 720p di genggaman dan 1080p di dok

## Unduh

| Berkas | Isi | Ukuran |
|---|---|---|
| [Tilawah-Switch.zip](https://github.com/deavega/tilawah-switch/releases/latest/download/Tilawah-Switch.zip) | aplikasi (`.nro`) | 8 MB |
| [murotal-juz30.zip](https://github.com/deavega/tilawah/releases/download/v1.2/murotal-juz30.zip) | suara Al-Fatihah + Juz 30 (opsional) | 42 MB |
| [murotal-30juz.zip](https://github.com/deavega/tilawah/releases/download/v1.2/murotal-30juz.zip) | suara lengkap 114 surah (opsional) | 1,2 GB |

## Pasang

Perlu custom firmware (Atmosphère) dan menu homebrew. Ekstrak `Tilawah-Switch.zip`, salin folder `switch` ke akar kartu SD, lalu buka Tilawah dari menu homebrew. Untuk suara, ekstrak salah satu zip murotal, lalu salin folder `murotal` ke `/switch/Tilawah/`.

```
Kartu SD
└── switch/
    └── Tilawah/
        ├── Tilawah.nro
        ├── save.dat        (dibuat otomatis: posisi baca, penanda)
        ├── salat.dat       (dibuat otomatis: kota jadwal salat)
        └── murotal/        (opsional)
            ├── 001.mur
            ├── ...
            └── 114.mur
```

Pastikan tidak bertumpuk menjadi `murotal/murotal/001.mur`.

## Ikon di menu utama (opsional)

Berkas `.nro` hanya muncul di menu homebrew. Supaya ikon Tilawah tampil di menu utama (HOME) Switch, pasang *forwarder*: pintasan kecil yang membuka `Tilawah.nro` di kartu SD. Cara termudah lewat [Sphaira](https://github.com/ITotalJustice/sphaira):

1. Pastikan Tilawah sudah terpasang di `/switch/Tilawah/Tilawah.nro` dan bisa dibuka dari menu homebrew.
2. Unduh Sphaira dari [halaman rilisnya](https://github.com/ITotalJustice/sphaira/releases), salin ke kartu SD, lalu buka dari menu homebrew.
3. Sorot **Tilawah**, tekan **X** (Options), lalu pilih **Install Forwarder**.
4. Jika Sphaira meminta izin memasang aplikasi, setujui. Pengaturannya ada di **Y** (Menu) → **Advanced Options** → **Install options**.
5. Periksa nama dan ikonnya, lalu pilih **Create**. Setelah selesai, ikon Tilawah muncul di menu utama.

Yang perlu diperhatikan:

- Forwarder memerlukan *sigpatches*. Tanpa itu, pemasangan atau pembukaannya gagal.
- Memasang aplikasi tidak resmi menambah risiko konsol diblokir (*ban*) oleh Nintendo. Sebaiknya pasang di emuMMC yang tidak tersambung ke layanan Nintendo.
- Jangan memindahkan atau mengganti nama `Tilawah.nro`, karena forwarder mencarinya di lokasi yang sama. Untuk memperbarui Tilawah, cukup timpa berkasnya.
- Forwarder tidak wajib. Semua fitur Tilawah tetap jalan dari menu homebrew.

## Tombol saat membaca

| Tombol | Fungsi |
|---|---|
| R / L | halaman mushaf berikut / sebelumnya |
| Atas / Bawah | gulir terjemahan, lalu pindah ayat |
| Kiri / Kanan | surah sebelumnya / berikutnya |
| A | menu |
| B | kembali / hentikan murotal |
| X | tajwid ayat ini |
| Y | simpan / hapus penanda |
| − | putar / jeda murotal |
| + | pengaturan (di beranda: keluar) |
| Tekan stik | mushaf layar penuh / dua panel |

Semua layar bisa disentuh. Ketuk ayat di mushaf untuk memilihnya; geser mushaf ke kanan untuk halaman berikutnya.

![Mushaf layar penuh](docs/layar-penuh.png)

## Jadwal salat

Dihitung di konsol dengan kriteria Kemenag: Subuh 20°, Isya 18°, Asar bayangan satu kali, ihtiyat 2 menit (Zuhur 3), imsak 10 menit sebelum Subuh, dan ketinggian tempat untuk terbit dan Magrib.

Contoh 40 hari jadwal Kemenag 2026 di 6 kota (Jakarta, Bekasi, Wonosobo, Makassar, Jayapura, Banda Aceh) berselisih paling banyak 1 menit dengan hitungan aplikasi; ujinya ada di `uji/uji_salat.py`. Bila berbeda dengan jadwal setempat, ikuti jadwal setempat. Jam dan zona waktu konsol harus benar.

## Arah kiblat

Switch tidak punya kompas seperti HP, jadi arah awalnya dikunci dulu. Setelannya cukup sekali di awal:

- **Kota:** dipilih sekali, tersimpan terus.
- **Arah:** dikunci sekali tiap membuka aplikasi. Jarumnya lalu mengikuti putaran konsol sendiri.

![Panduan kiblat](docs/panduan-kiblat.png)

1. **Siang, pakai matahari:** letakkan konsol mendatar, sejajar dengan bayangan pensil tegak, sisi atas ke arah matahari. Tekan A.
2. **Malam, pakai kompas HP:** sejajarkan sisi atas konsol dengan utara di kompas HP (beri jarak sekitar 30 cm). Tekan X.
3. **Putar konsol** sampai lambang Ka'bah berada di atas.

Panduan bergambar ini tampil saat pertama membuka layar kiblat; tekan Y untuk membukanya lagi. Kunci lepas bila konsol tidur, masuk dok, atau tombol HOME ditekan. Sensor gerak bergeser perlahan, jadi kunci ulang bila sudah beberapa menit. Ketelitiannya bergantung pada patokan awal.

Tanpa mengunci pun, layar ini menunjukkan berapa derajat badan harus diputar dari arah matahari, dan jam saat bayangan benda tegak jatuh tepat ke arah kiblat. Jangan menatap matahari.

## Bangun sendiri

Perlu devkitA64 dan libnx (devkitPro):

```
make
```

- `src/app.c`: aplikasi; `src/salat.c`: waktu salat dan kiblat; `src/main.c`: layar, sensor, dan suara; `src/gambar.c`: perender
- `src/host.c` dan `sim.sh`: simulator desktop untuk pengujian
- `tools/build.py`: membuat `romfs/quran.dat` dari `quran.json` dan `wilayah_level_1_2.sql` milik dataset di bawah (`QURAN_JSON=… WILAYAH_SQL=… python3 build.py`)

## Kredit dan sumber data

| Bagian | Sumber |
|---|---|
| Teks Arab, terjemahan, transliterasi, catatan kaki | Kementerian Agama RI, *Al-Qur'an dan Terjemahannya*, Edisi Penyempurnaan 2019 ([quran.kemenag.go.id](https://quran.kemenag.go.id)) |
| Dataset JSON | [haidarhafiz21/alquran-terjemahan](https://github.com/haidarhafiz21/alquran-terjemahan) |
| Koordinat, ketinggian, dan peta wilayah | [cahyadsn/wilayah](https://github.com/cahyadsn/wilayah) (MIT) |
| Contoh jadwal untuk pengujian | jadwal Kemenag lewat [api.myquran.com](https://api.myquran.com) |
| Murotal | Syekh Mahmud Khalil Al-Husary, rekaman per ayat dari [EveryAyah.com](https://everyayah.com) |
| Huruf Arab | LPMQ Isep Misbah, © Lajnah Pentashihan Mushaf Al-Qur'an, Kementerian Agama RI |
| Huruf Latin | [Inter](https://github.com/rsms/inter) oleh Rasmus Andersson (SIL OFL 1.1) |
| Data pembanding tajwid | [cpfair/quran-tajweed](https://github.com/cpfair/quran-tajweed) (CC BY 4.0) |
| Waktu tiap kata untuk suara contoh tajwid | [cpfair/quran-align](https://github.com/cpfair/quran-align) (CC BY 4.0); potongan suara dari murotal Al-Husary, everyayah.com |
| Pemutar MP3 | [minimp3](https://github.com/lieff/minimp3) oleh lieff (CC0) |
| SDK | [libnx](https://github.com/switchbrew/libnx) dan alat devkitPro |

Hak atas teks, terjemahan, huruf, dan rekaman tetap pada pemiliknya masing-masing. Bila Anda pemilik hak dan berkeberatan, silakan buka [issue](https://github.com/deavega/tilawah-switch/issues).

## Catatan

- Aplikasi ini **bukan produk resmi** Kementerian Agama dan **belum ditashih** LPMQ.
- Sebagian spasi yang salah ketik di sumber dirapikan tanpa mengubah huruf atau harakat; daftarnya ada di `tools/source.py`.
- Tajwid dihitung otomatis dan materinya ditulis sebagai ringkasan. Untuk belajar tajwid, talaqqi dengan guru tetap yang utama.
