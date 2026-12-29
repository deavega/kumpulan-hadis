# Kumpulan Hadis

Pembaca hadis luring untuk **PSP** (semua model, termasuk PSP Go), dengan teks Arab, terjemahan Indonesia, pencarian, dan penanda. Saudara dari [Tilawah](https://github.com/deavega/tilawah).

![Tampilan](docs/tampilan.png)

## Isi

38.102 hadis dari sembilan kitab, semuanya dengan teks Arab dan terjemahan Indonesia. Sumber datanya belum memuat semua nomor:

| Kitab | Hadis tersedia | Nomor terakhir |
|---|---|---|
| Shahih Bukhari | 6.638 | 7.008 |
| Shahih Muslim | 4.930 | 5.362 |
| Sunan Abu Dawud | 4.419 | 4.590 |
| Jami' at-Tirmidzi | 3.625 | 3.891 |
| Sunan an-Nasa'i | 5.364 | 5.662 |
| Sunan Ibnu Majah | 4.285 | 4.331 |
| Muwaththa' Malik | 1.587 | 1.594 |
| Musnad Ahmad (sebagian) | 4.305 | 26.363 |
| Sunan ad-Darimi | 2.949 | 3.367 |

## Fitur

- Cari dengan kata terjemahan atau nomor hadis, lengkap dengan saran kata. Ejaan disatukan: sholat = shalat, wudhu = wudlu
- Nama perawi berwarna, dan derajat hadis menurut beberapa ulama (tidak tersedia untuk Bukhari, Muslim, Ahmad, dan Darimi)
- Nomor Indonesia dan nomor internasional
- Posisi baca tersimpan otomatis, 300 penanda, hadis acak, 4 tema, 3 ukuran huruf
- Ringan: data di RAM sekitar 0,9 MB saat membaca dan 1,5 MB saat mencari

## Unduh dan pasang

1. Unduh `Kumpulan-Hadis-PSP.zip` dari halaman [Releases](https://github.com/deavega/kumpulan-hadis/releases/latest), tidak perlu git.
2. Ekstrak, lalu salin folder `KumpulanHadis` ke `PSP/GAME/` di Memory Stick (PSP Go: memori internal atau M2). Perlu custom firmware dan ruang 22 MB.

```text
PSP/
└── GAME/
    └── KumpulanHadis/
        ├── EBOOT.PBP
        ├── hadis.dat
        └── save.dat    (dibuat otomatis: posisi baca, penanda)
```

Kalau PSP macet saat aplikasi dibuka, coba nonaktifkan plugin untuk game, terutama CWCheat.

## Tombol

| Tombol | Saat membaca | Di daftar |
|---|---|---|
| L / R | Balik halaman | Loncat |
| Kiri / Kanan | Hadis sebelumnya / berikutnya | Saring kitab (hasil cari) |
| Atas / Bawah / analog | Gulir | Pilih |
| Kotak | Tandai | Ke nomor (daftar bab), hapus (penanda) |
| Segitiga | Tampilan | Cari |
| START | Pengaturan | Pengaturan |
| Bulat | Kembali | Kembali |

## Sumber data dan hak cipta

- Arab dan terjemahan: [gadingnst/hadith-api](https://github.com/gadingnst/hadith-api). Naskah terjemahannya tampak sama dengan Ensiklopedi Hadits 9 Imam dari Lidwa Pusaka. Hak atas terjemahan tetap pada pemiliknya, dan repo ini tidak memberi lisensi atas teks itu.
- Derajat, bab, dan nomor internasional: [fawazahmed0/hadith-api](https://github.com/fawazahmed0/hadith-api); bab Darimi: [AhmedBaset/hadith-json](https://github.com/AhmedBaset/hadith-json). Ditautkan otomatis lewat kecocokan teks Arab, jadi mungkin ada yang meleset. Judul bab diterjemahkan dari bahasa Inggris.
- Huruf Scheherazade New (SIL) dan Inter, keduanya berlisensi OFL.

## Catatan

- Isi terjemahan tidak diubah, hanya spasi dan tanda baca. 19 teks Arab dan 7 terjemahan yang sangat panjang terpotong di sumber dan diberi catatan di aplikasi.
- Belum ditashih lembaga mana pun. Untuk dalil dan hukum, rujuk kitab aslinya dan bertanyalah kepada ahlinya.

## Bangun ulang

`make` dengan [pspdev](https://github.com/pspdev/pspdev). Untuk membuat ulang `hadis.dat`, arahkan variabel `UTAMA`, `HADIS`, dan `DARIMI` ke data di atas, lalu jalankan `cd tools && python3 build.py`.
Uji di komputer: `gcc -include malloc.h -o host tools/host.c src/app.c -lz`.
