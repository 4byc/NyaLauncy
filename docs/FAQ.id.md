# FAQ (Bahasa Indonesia)

*English version: [FAQ.md](FAQ.md)*

## Umum

**NyaLauncy itu apa?**
Launcher kecil berbasis teks untuk PSP. Isinya daftar game dan homebrew dengan
judul aslinya. Dari situ kamu juga bisa nyalain atau matiin plugin, ngatur file
dan save data, dan ngecek baterai serta sisa memori.

**Bisa jalan di PSP aku?**
Dibuat dan dites di PSP Go (N1000, firmware 6.61, ARK-5). Harusnya bisa juga di
PSP lain yang pakai ARK-4 atau ARK-5, tapi belum dites. Kalau kamu coba,
kabari lewat GitHub.

**Harus pakai CFW?**
Iya, ARK-4 atau ARK-5. NyaLauncy tidak memasang CFW.

**Gratis?**
Gratis dan open source, lisensinya GPL-3.0.

**Sudah termasuk game?**
Tidak, dan memang tidak akan ada. Mainkan backup game yang kamu punya sendiri.

## Keamanan

**Bisa bikin PSP brick?**
Tidak. NyaLauncy tidak pernah menulis ke firmware (flash0). Yang diubah cuma file
di memori, misalnya `SEPLUGINS/PLUGINS.TXT` dan `SETTINGS.TXT` milik ARK, dan
sebelum mengubah selalu dibuat cadangan `.BAK`.

**Layar hitam atau hang setelah ganti plugin.**
Matikan PSP, lalu nyalakan lagi sambil menahan **START**. PSP akan jalan tanpa
plugin. Setelah itu buka NyaLauncy → Plugins dan matikan plugin yang bermasalah.

**NyaLauncy crash waktu dibuka.**
Tahan **R** waktu membukanya (safe start). Kalau pembukaan sebelumnya crash,
NyaLauncy juga masuk safe mode dengan sendirinya.

## Pemakaian

**Game aku tidak muncul di daftar.**
Taruh file `.iso` / `.cso` di folder `ISO` di root memori. Folder di dalam `ISO`
jadi kategori. Game PS1 ditaruh di `PSP/GAME/<nama>/EBOOT.PBP` dan muncul di daftar
game (tab **PS1**). Game PSN dan homebrew juga di `PSP/GAME` dan muncul di menu
**Homebrew**.

**Cara balik ke XMB biasa?**
Menu Power (**START**) → Keluar / Restart ke XMB. Kalau kamu pakai *Boot ke
NyaLauncy*, tahan **SELECT** waktu menyalakan PSP, atau matikan setting itu.

**Cara copy file dari PC?**
Tahan **L+R** sekitar satu detik di layar mana saja untuk menyalakan atau mematikan mode USB. Tekan sebentar tidak berefek apa-apa, jadi kombinasi tombol plugin yang pakai L+R tidak ikut menyalakan USB. Layar Koneksi USB menampilkan status lewat animasi Nya, dan header menampilkan sudah berapa lama PSP terhubung ke PC di semua layar.

**Memory Stick tidak terbaca di PSP Go.**
NyaLauncy me-restart dirinya sekali supaya bisa membaca Memory Stick yang asli.
Kalau masih tidak muncul, cek apakah kartu M2 terpasang dengan benar. Di
beberapa PSP Go yang pernah kena air, Memory Stick hanya terdeteksi kalau tombol
wireless ada di posisi tertentu.

**Pencet kombinasi tombol, tiba-tiba muncul menu aneh di game.**
Itu dari plugin, bukan NyaLauncy. Plugin punya kombinasi tombolnya sendiri
(misalnya menu cheat atau save state). Cek readme plugin itu, atau matikan
lewat NyaLauncy → Plugins. NyaLauncy sendiri tidak menyertakan plugin apa pun.

**Perubahan plugin tidak ada efeknya.**
Perubahan plugin baru berlaku setelah PSP dimatikan total lalu dinyalakan lagi
(tahan tombol power beberapa detik). Sleep saja tidak cukup.

**Tanggal di statistik salah, atau muncul "Jam ter-reset?".**
Jam PSP ter-reset, biasanya karena baterai sempat habis total. Atur ulang
tanggalnya di setting XMB.

**Cara backup atau memulihkan save sebuah game?**
Di **Game**, pilih game-nya lalu tekan **△**. Pilih *Backup save*: save-nya
disalin ke `PSP/SAVEDATA_BACKUP/<ID>_<tanggal-jam>/`. *Pulihkan save dari backup*
menampilkan daftar backup, terbaru dulu; save yang sekarang di-backup dulu
sebelum diganti. Game tanpa ID disk (sebagian file CSO/ZSO) tidak bisa
dicocokkan dengan save-nya.

**Game bisa dipindah antara memori internal dan Memory Stick?**
Bisa: **△** pada game, lalu *Salin* atau *Pindahkan*. NyaLauncy mengecek ruang
kosong dan baterai (minimal 20% atau sedang dicas) dulu, dan bisa dibatalkan
dengan **O**. Salinan dicek ukurannya, dan saat memindahkan, file asli baru
dihapus setelah pengecekan itu.

**Satu game bisa pakai kecepatan CPU sendiri?**
Bisa: **△** pada game, lalu *Kecepatan CPU*. Disimpan di `SETTINGS.TXT` ARK
khusus untuk game itu, jadi tetap berlaku walau game dibuka dari XMB.

**Layar PSP bisa ditampilkan di PC?**
Bisa, lewat USB dengan plugin RemoteJoyLite. Panduannya ada di
[MIRRORING.md](MIRRORING.md) (bahasa Inggris). Kalau gambar di PC berhenti waktu
pindah game, tutup lalu buka lagi aplikasinya di PC. PSP-nya tetap jalan normal.

**Kucing di beranda itu siapa?**
Itu Nya, maskot NyaLauncy. Tiap tema memberinya karakter sendiri: Professor
Nya (Classic), Dreamer Nya (Midnight), Tea Nya (Sakura), dan Hacker Nya
(Matrix). Kalau PSP-nya kelamaan dianggurin, dia pindah ke Nerd Mode dan
ketiduran di sebelah jam.

**File musik apa yang bisa diputar?**
MP3 di folder `MUSIC` di memori internal atau Memory Stick (sampai dua folder
ke dalam). Supaya piringan di Nerd Mode bergambar, pakai MP3 yang punya sampul
di tag-nya, atau taruh `cover.jpg` (atau `folder.jpg`) di folder lagunya.

**Cara nonton ISO UMD Video? / Memori internal hilang setelah nonton film.**
Taruh ISO UMD Video di `ISO/VIDEO`, lalu buka **Video** di Home. Kalau *Boot ke
NyaLauncy* aktif, PSP restart sekali ke XMB; buka filmnya dari kolom **Video**.
ARK lalu me-restart XMB dengan film di drive UMD virtual dan memutarnya. Selama
film ada di sana, XMB menyembunyikan memori internal, jadi NyaLauncy tidak bisa
dibuka. Untuk kembali: tahan POWER ke atas beberapa detik sampai PSP mati
(jangan Shutdown dari menu SELECT, bisa freeze saat film terpasang), nyalakan lagi, lalu buka **Game > System Storage > NyaLauncy** sekali. Itu juga
mengaktifkan lagi *Boot ke NyaLauncy* untuk start berikutnya.

**Cara ambil screenshot?**
Di NyaLauncy: **L+R+SELECT** (tersimpan di `PSP/SCREENSHOT/NyaLauncy/`). Di
game dan XMB perlu plugin seperti PRXshot.

**Analog tidak bergerak sama sekali, di game juga.**
Matikan PSP sepenuhnya (tahan tombol power 5 detik, bukan mode tidur), tunggu
semenit, lalu nyalakan lagi. Restart biasa tidak me-reset chip yang membaca
analog. *Pengaturan → Sistem → Info Sistem* menampilkan nilai yang terbaca.

## Bahasa

**Bisa ganti bahasa?**
Bisa, lewat **Pengaturan → Tampilan → Bahasa**. Pilihannya English dan Bahasa Indonesia.

## Bantuan

**Nemu bug atau punya ide.**
Buka issue di [halaman GitHub](https://github.com/4byc/NyaLauncy/issues).
Tulis model PSP, versi firmware dan ARK, dan apa yang kamu lakukan sebelum
masalahnya muncul. Boleh pakai Bahasa Indonesia.

**USB muncul "Gagal menyalakan USB" (USB ERROR).**
Biasanya ada plugin lain yang sedang memakai USB, paling sering RemoteJoyLite
(mirroring layar). Matikan di NyaLauncy → Plugins, restart PSP, lalu coba lagi.
Nyalakan lagi hanya kalau mau mirroring.

**"Muat ulang NyaLauncy" ke mana?**
Opsi itu untuk tes build baru, jadi sekarang cuma muncul di Mode Developer:
Pengaturan → Sistem → Mode Developer.
