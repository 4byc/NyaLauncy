# FAQ (Bahasa Indonesia)

*English version: [FAQ.md](FAQ.md)*

Santai aja, bacanya sambil ngopi. ☕

## Umum

**NyaLauncy itu apa sih?**
Launcher kecil bergaya teks buat PSP. Isinya daftar game dan homebrew lengkap
dengan judul aslinya, plus bisa nyalain/matiin plugin, ngurus file dan save
data, sampai ngecek baterai dan memori. Semua dari satu tempat, nggak perlu
bolak-balik XMB.

**Bisa di PSP aku nggak?**
Dibuat dan dites di PSP Go (N1000, firmware 6.61, ARK-5). Harusnya jalan juga
di PSP lain yang pakai ARK-4 atau ARK-5, tapi belum dites. Kalau kamu coba,
kabarin ya!

**Harus pakai CFW?**
Iya, wajib ARK-4 atau ARK-5. NyaLauncy nggak masang CFW sendiri.

**Bayar nggak?**
Gratis, open source (GPL-3.0). Nggak ada biaya admin, nggak ada "isi pulsa dulu".

**Ada game-nya sekalian?**
Nggak ada, dan nggak akan pernah ada. Mainkan backup game yang kamu punya
sendiri ya.

## Keamanan

**Bisa bikin PSP brick nggak?**
Tenang, nggak. NyaLauncy nggak pernah nyentuh firmware (flash0). Yang diubah
cuma file di memori, kayak `SEPLUGINS/PLUGINS.TXT` dan `SETTINGS.TXT` punya ARK,
dan sebelum ngubah selalu bikin cadangan `.BAK` dulu. Jadi nggak usah panik
kayak lupa matiin kompor.

**Layar hitam / nge-hang habis ganti plugin.**
Matikan PSP, lalu tahan **START** sambil nyalain. PSP bakal jalan tanpa plugin,
terus buka NyaLauncy → Plugins dan matikan plugin yang bikin ulah.

**NyaLauncy-nya crash pas dibuka.**
Tahan **R** waktu membukanya (safe start). Kalau sebelumnya crash, dia juga
otomatis masuk safe mode sendiri.

## Pemakaian

**Game aku nggak muncul di daftar.**
Taruh file `.iso` / `.cso` di folder `ISO` di root memori. Folder di dalam
`ISO` otomatis jadi kategori. Game PS1, game PSN dan homebrew ditaruh di
`PSP/GAME` dan muncul di menu **Homebrew**.

**Gimana balik ke XMB biasa?**
Menu Power (**START**) → Keluar / Restart ke XMB. Kalau pakai *Boot ke
NyaLauncy*, tahan **SELECT** waktu nyalain PSP, atau matikan setting itu.

**Gimana copy file dari PC?**
Tekan **L+R** di layar mana aja buat nyalain/matiin mode USB.

**Memory Stick nggak kebaca di PSP Go.**
NyaLauncy restart sekali sendiri biar bisa baca Memory Stick yang asli. Kalau
masih nggak muncul, cek kartu M2-nya udah masuk bener atau belum. Di beberapa
PSP Go yang pernah kena air, Memory Stick cuma kedeteksi kalau tombol wireless
di posisi tertentu. Aneh tapi nyata.

**Ganti plugin kok nggak ngefek?**
Perubahan plugin baru jalan setelah PSP dimatikan total lalu dinyalakan lagi
(tahan tombol power beberapa detik). Sleep doang nggak cukup, ibarat
"restart" cuma dengan merem sebentar.

**Tanggal di statistik ngaco / muncul "Jam ter-reset?".**
Jam PSP ke-reset, biasanya gara-gara baterai habis total. Atur lagi
tanggalnya di setting XMB.

**Layar PSP bisa ditampilin di PC?**
Bisa, lewat USB pakai plugin RemoteJoyLite. Lihat [MIRRORING.md](MIRRORING.md)
(bahasa Inggris). Kalau gambar di PC freeze waktu pindah game, tutup dan buka
lagi aplikasinya di PC. PSP-nya sendiri aman.

## Bahasa

**Bisa ganti bahasa?**
Bisa: **Pengaturan → Bahasa** buat pindah antara English dan Bahasa Indonesia.

## Bantuan

**Nemu bug atau punya ide.**
Buka issue di [halaman GitHub](https://github.com/4byc/NyaLauncy/issues).
Tulis model PSP, firmware dan versi ARK-mu, plus apa yang kamu lakukan
sebelum masalahnya muncul. Boleh pakai Bahasa Indonesia, santai aja.

**Kenapa namanya NyaLauncy?**
Karena ada kucing (Nya the NerdCat) dan dia launcher. Udah, gitu aja. 🐱
