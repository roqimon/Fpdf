# PRD — Redesign Visual, UI, dan UX Fpdf

Versi 1.0 · 11 Desember 2026 · Status: rancangan untuk ditinjau sebelum implementasi

## 1. Ringkasan produk

Fpdf adalah pembaca PDF desktop Windows untuk pengguna umum. Redesign harus membuat dokumen cepat dibuka, mudah dinavigasi, nyaman dibaca, dan memiliki tampilan modern serta bersih tanpa menghilangkan kemampuan aplikasi saat ini.

Hasil utama adalah pengalaman membaca yang konsisten: pengguna dapat membuka dokumen, berpindah antara seleksi teks dan menggeser halaman, memperbesar area tertentu, mencari isi, serta mencetak melalui kontrol yang mudah ditemukan.

Dokumen ini mengacu pada audit sumber `src/main.cpp`, `src/pdfium_api.h`, [pemetaan fitur](feature-map.md), dan lima gambar konsep di folder [screens](screens/). Audit kode membuktikan keberadaan implementasi, bukan keberhasilan semua fitur pada setiap jenis PDF. Kinerja belum diukur dengan benchmark.

## 2. Masalah yang diselesaikan

1. Toolbar padat dengan singkatan yang membutuhkan tebakan, seperti Out, Rec, Rot, dan Fit H.
2. Mode Pilih teks, Tangan, dan Area zoom belum memiliki hierarki serta penjelasan yang konsisten.
3. Pencarian berbenturan dengan toolbar; opsi dan daftar hasil yang sudah memiliki logika belum tampil secara berguna.
4. Beberapa perintah sudah memiliki handler tetapi tidak memiliki akses UI yang jelas, termasuk snapshot dan pengaturan default.
5. Tab menampilkan simbol × tetapi audit belum menemukan handler klik tutup tab.
6. Render sinkron di UI, worker pencarian terlepas, dan alokasi bitmap perlu diperbaiki agar visual baru tetap responsif.
7. Dark mode membalik warna dokumen, termasuk gambar, tanpa pilihan tema aplikasi yang terpisah.

## 3. Pengguna dan pekerjaan utama

| Pengguna | Kebutuhan |
|---|---|
| Pengguna umum | Membuka lampiran PDF, membaca, mencari kata, mencetak |
| Pelajar dan pembaca dokumen panjang | Daftar isi, salin teks, kembali ke posisi baca |
| Pengguna laporan, tabel, dan gambar teknis | Mode tangan, area zoom, zoom akurat, rotasi |
| Pengguna keyboard atau layar dengan scaling | Fokus jelas, shortcut, kontrol terbaca dan dapat diakses |

Platform utama adalah Windows dengan mouse/trackpad dan keyboard. Versi Windows dan arsitektur distribusi yang didukung harus dinyatakan sesuai lingkungan build yang benar-benar diuji. Redesign tidak memerlukan akun atau layanan cloud.

## 4. Sasaran dan batas scope

### Rilis R1 — redesign inti dan keandalan

Wajib mempertahankan seluruh alur yang sudah ada, memberikan akses pada perintah tersembunyi, dan menyelesaikan risiko interaksi yang langsung menghambat pembacaan. Kelima gambar menjadi acuan utama struktur dan bahasa visual.

Termasuk: shell modern, tab, tiga mode alat, navigasi halaman, zoom/fit, daftar isi, pencarian lengkap, clipboard, rotasi, fullscreen, tema, file terbaru, posisi baca, password, cetak native, error state, DPI, keyboard, serta perbaikan lifecycle render/pencarian.

### Rilis R2 — peningkatan navigasi pengguna umum

Thumbnail sesuai kebutuhan, hyperlink internal/web, beranda file terbaru, pemulihan sesi seluruh tab, dan distribusi melalui installer/Open with. Fitur ini tidak boleh menunda stabilitas R1.

### Setelah R2

Bookmark pribadi, dua halaman, riwayat navigasi back/forward, highlight/catatan tersimpan, dukungan form PDF, dan OCR opsional memerlukan scope tersendiri. Deklarasi state/ID di kode tidak cukup untuk menyebut dua halaman atau riwayat navigasi sebagai fitur yang sudah selesai.

Di luar PRD ini: AI chat, konversi Office, cloud sync, editor PDF penuh, dan fitur berbayar/akun.

## 5. Acuan visual dan aturan interpretasi

| Screen | File | Isi dan cakupan |
|---|---|---|
| 01 | [Membaca dan mode tangan](screens/01-reader-hand.png) | Tab, navigasi, daftar isi, Tangan aktif, hint pan |
| 02 | [Seleksi teks](screens/02-text-selection.png) | Pilih teks aktif, seleksi sementara, menu salin/pilih semua halaman |
| 03 | [Area zoom](screens/03-area-zoom.png) | Marquee, crosshair, instruksi pelepasan drag |
| 04 | [Pencarian](screens/04-search.png) | Query, filter, hasil, cuplikan, highlight aktif dan lainnya |
| 05 | [Mode gelap dan menu](screens/05-dark-view-menu.png) | Menu fit, rotasi, fullscreen, salin teks, snapshot, recent |

Gambar menjadi referensi komposisi, bukan spesifikasi piksel yang harus disalin tanpa penyesuaian. PRD menjadi acuan perilaku jika gambar memiliki ketidakkonsistenan. Koreksi yang wajib diterapkan:

- Screen 01 menampilkan nomor cetak dokumen 03 sementara navigasi 4/24. Nomor cetak PDF boleh berbeda dari urutan halaman, tetapi data UI harus berasal dari dokumen, bukan angka mockup.
- Screen 04 memperlihatkan cuplikan terpilih yang berbeda dari occurrence headline aktif. Pada aplikasi, hasil terpilih, penghitung, posisi scroll, dan highlight aktif wajib merujuk occurrence yang sama.
- Caption “Konsep 01–05” dan penjelasan audit bukan bagian antarmuka produksi.
- “Buka folder” pada gambar diganti menjadi **Buka PDF**; tombol membuka pemilih file, bukan folder.
- Pada R1, tema UI dan inversi halaman dipisahkan; screen gelap memperlihatkan salah satu kombinasi, bukan satu-satunya perilaku.
- Beranda, dialog cetak baru, dan dialog password baru belum memiliki gambar konsep. Kebutuhannya didefinisikan dalam teks; tidak ada kewajiban membuat gambar tambahan.

## 6. Struktur antarmuka

1. **Baris judul/tab:** identitas Fpdf, tab dokumen, × tutup tiap tab, + buka dokumen, kontrol jendela Windows.
2. **Toolbar utama:** Buka PDF; panel navigasi; halaman sebelumnya/nomor/total/berikutnya; Pilih teks/Tangan/Area zoom; zoom -/persentase/+; Sesuaikan; Cari; Cetak; menu lainnya.
3. **Sidebar:** daftar isi atau hasil pencarian. Satu panel utama pada satu waktu. R2 menambah thumbnail dalam area yang sama.
4. **Canvas:** area baca terbesar, latar abu lembut, halaman PDF dengan bayangan tipis, scrollbar sesuai kebutuhan.
5. **Status bar:** nomor halaman, zoom aktual, mode/hint kontekstual. Jangan memenuhi status bar dengan informasi permanen yang tidak membantu tindakan.

Menu lainnya berisi kelompok Tampilan, Salin, File terbaru, Pengaturan aplikasi default, dan Bantuan shortcut. Opsi Sesuaikan menggunakan perintah yang sama dengan menu Tampilan; tidak membuat dua sumber state.

## 7. Spesifikasi visual

Ukuran berikut adalah target awal dalam DIP/logical pixel; validasi keterbacaan dan layout lebih penting daripada meniru ukuran bitmap.

| Elemen | Spesifikasi |
|---|---|
| Font | Segoe UI; fallback sistem Windows |
| Teks kontrol | 13–14 DIP; label sekunder 12–13 DIP |
| Baris judul/tab | 40–44 DIP |
| Toolbar | 48–56 DIP; target klik kontrol minimal 32 × 32 DIP |
| Ikon | 18–20 DIP, satu gaya outline dan bobot konsisten |
| Spacing | Kelipatan 4 DIP, gap kelompok 12–16 DIP |
| Sidebar | Default 260 DIP, dapat diubah 220–360 DIP selama canvas tetap layak |
| Status bar | 26–30 DIP |
| Radius | 4–6 DIP pada kontrol; hindari kapsul berlebihan |
| Tema terang | Permukaan #FFFFFF, canvas #E8ECF1, teks #20242C, border #D8DEE7 |
| Tema gelap | Permukaan #202226, canvas #15171B, teks #ECEFF4, border #3B4049 |
| Aksen | Biru #2563EB untuk mode aktif dan fokus |
| Seleksi teks | Biru transparan; teks tetap terbaca |
| Hasil pencarian | Kuning lembut; occurrence aktif jingga dengan outline tambahan |

Tidak menggunakan gradien dekoratif, bayangan berat, panel berlapis yang tidak diperlukan, atau animasi yang memperlambat interaksi. Warna bukan satu-satunya penanda state: gunakan border, ikon, checkmark, atau label. Tombol memiliki state normal, hover, pressed, focused, active, dan disabled.

## 8. Perilaku adaptif dan aksesibilitas

- Pada lebar ≥1200 DIP, tampilkan label ketiga alat seperti gambar. Lebar 900–1199 DIP boleh memakai ikon dengan tooltip untuk alat; mode aktif tetap jelas. Di bawah 900 DIP, pindahkan Cetak dan perintah sekunder ke menu, tampilkan tombol mode aktif dengan dropdown yang memuat ketiga alat. Navigasi halaman dan Cari tetap mudah dicapai.
- Sidebar menjadi overlay yang dapat ditutup pada jendela sempit. Membuka panel tidak menyebabkan toolbar tertutup atau dokumen bergeser tanpa penyesuaian fit.
- Ukuran minimum jendela target 640 × 420 DIP. Popup tetap di dalam work area; menu panjang dapat discroll.
- Perpindahan monitor/scaling memperbarui ukuran kontrol, font, hit target, dan bitmap. Uji scaling 100%, 125%, 150%, dan 200%.
- Semua tombol mempunyai nama aksesibilitas; ketiga mode menyatakan state aktif. Tooltip menampilkan fungsi dan shortcut jika ada.
- Tab/Shift+Tab mencapai kontrol secara logis; fokus terlihat. Popup/dialog mengelola fokus dan mengembalikannya ke pemicu saat ditutup.
- Accessibility R1 mencakup chrome dan kontrol aplikasi. Pembacaan semantik seluruh isi PDF oleh screen reader bukan klaim R1; membutuhkan dukungan text/tagged document tersendiri.

## 9. Kebutuhan fungsional dan kriteria penerimaan

### FR-01 — Membuka dokumen dan tab [R1]

- Buka PDF, Ctrl+O, dan + membuka pemilih PDF. Drop satu/beberapa file membuka tab sesuai urutan. Pembukaan lewat path eksternal tetap berfungsi.
- Dokumen yang sudah terbuka diaktifkan, bukan digandakan, setelah normalisasi path yang didukung.
- Nama tab dipotong dengan ellipsis; tooltip menampilkan path penuh. × benar-benar menutup tab; Ctrl+W tetap bekerja. Tab banyak dapat discroll tanpa menutup kontrol jendela.
- Menutup tab aktif memilih tab terdekat. Menutup tab tidak aktif mempertahankan tab aktif. Menutup tab terakhir menampilkan empty state.
- Kegagalan membuka file baru tidak menutup atau merusak dokumen yang sedang dibaca.
- Tidak ada prompt simpan karena R1 tidak mengubah isi PDF.

**Diterima jika:** 10 tab dapat dibuka, dipindah, dan ditutup melalui mouse maupun keyboard tanpa state dokumen tertukar atau crash.

### FR-02 — Navigasi dan daftar isi [R1]

- Tombol kiri/kanan berarti halaman sebelumnya/berikutnya, bukan riwayat navigasi.
- Nomor halaman 1–N dapat diketik. Enter berpindah; input di luar rentang menampilkan validasi singkat dan kembali ke nomor sah. Tombol batas awal/akhir disabled.
- Klik entri daftar isi berpindah ke tujuan; hierarki dapat expand/collapse. Tanpa outline tampilkan “Dokumen ini tidak memiliki daftar isi.”
- Simpan posisi per dokumen. Target penyimpanan menggunakan indeks halaman, posisi relatif, zoom/fit, rotasi, dan mode alat; migrasi state lama tetap dapat membaca offset/zoom sebelumnya.

**Diterima jika:** indikator, posisi baca, outline, dan state per tab tetap konsisten setelah resize, rotasi, dan pindah tab.

### FR-03 — Pilih teks, Tangan, dan Area zoom [R1]

Ketiga mode merupakan satu pilihan eksklusif. Default dokumen baru adalah Pilih teks; mode tersimpan dipulihkan bila tersedia. Memilih mode baru membatalkan drag yang belum selesai dan memperbarui cursor serta status.

| Mode | Cursor dan tindakan | Umpan balik |
|---|---|---|
| Pilih teks | I-beam di teks; drag memilih rentang pada satu halaman | Seleksi biru; klik kanan membuka Salin teks / Pilih semua di halaman |
| Tangan | Tangan terbuka; drag menggeser; saat drag tampil closed-hand/pan cursor | Tombol aktif dan hint seret |
| Area zoom | Crosshair; drag membuat marquee | Border putus-putus; lepas memperbesar area dengan rasio tetap |

- Space+drag mengaktifkan pan sementara hanya di canvas; pelepasan kembali ke mode sebelumnya. Tombol tengah dan drag kanan mempertahankan kemampuan pan yang sudah ada.
- Shift+drag di canvas adalah area zoom sementara. Prioritas gesture: Shift area zoom, lalu Space pan, lalu mode aktif. Gesture tidak berlaku saat mengetik dalam field.
- Seleksi sangat kecil tidak mengubah zoom. Escape saat drag membatalkan operasi; area zoom tetap mengikuti batas zoom.
- Klik kanan tanpa drag membuka menu konteks. Setelah drag kanan tidak membuka menu tanpa sengaja.
- Seleksi R1 tidak melintasi halaman; jangan memberi kesan fitur seleksi lintas halaman sudah tersedia.

**Diterima jika:** perpindahan ketiga mode tidak menyisakan cursor, capture mouse, marquee, atau state aktif yang salah.

### FR-04 — Clipboard dan snapshot [R1]

- Ctrl+C di canvas menyalin seleksi; tanpa seleksi menyalin teks halaman aktif. Di field, shortcut berlaku pada field.
- Ctrl+A di canvas memilih seluruh teks halaman aktif; label menu menjelaskan cakupan halaman.
- “Salin tampilan sebagai gambar” menyalin area canvas yang terlihat ke clipboard. Bukan seluruh dokumen, bukan ekspor PDF, dan bukan screenshot seluruh aplikasi.
- Konfirmasi clipboard menggunakan pesan ringan yang hilang sendiri. Kegagalan clipboard menampilkan pesan yang dapat dipahami.
- PDF scan tanpa text layer memberikan pesan “Tidak ada teks yang dapat disalin pada halaman ini.” Tidak menghasilkan teks buatan.

### FR-05 — Zoom, fit, rotasi, dan fullscreen [R1]

- Zoom 25–800%, tombol +/-, preset 50/75/100/125/150/200/300/400/800%, Ctrl+wheel berpusat di titik kursor, Ctrl+1 untuk 100%.
- Sesuaikan lebar/halaman/tinggi adalah tiga pilihan jelas dengan checkmark pada pilihan aktif. Ctrl+0 tetap fit halaman.
- Dokumen campuran ukuran halaman boleh memakai skala fit per halaman; status harus menampilkan persentase halaman aktif, bukan persentase global yang tidak sesuai rendering.
- Rotasi 90° searah jarum jam; ukuran canvas, hit-test seleksi, hasil pencarian, dan fit mengikuti orientasi baru.
- Fullscreen menggunakan monitor aktif, F11 keluar/masuk; Escape keluar jika tidak sedang menutup interaksi yang lebih lokal. Toolbar tetap dapat digunakan. Mode fokus tanpa toolbar merupakan scope terpisah.
- Mode fit menghitung ulang saat ukuran canvas berubah; zoom manual mempertahankan titik baca yang masuk akal.

### FR-06 — Pencarian [R1]

- Cari/Ctrl+F membuka sidebar pencarian dan memfokuskan query. Sidebar menggantikan daftar isi; setelah ditutup panel sebelumnya dipulihkan.
- Tampilkan query, Cocokkan huruf besar/kecil, Kata utuh, penghitung, navigasi, dan daftar cuplikan bernomor halaman.
- Debounce input target 200 ms. Pencarian dibatalkan/diganti saat query, opsi, dokumen, atau lifecycle berubah. State pekerjaan terikat identitas dokumen dan query.
- Hasil dapat muncul bertahap. Status “Mencari…” berbeda dari “Tidak ditemukan”. Query kosong menghapus hasil dan tidak menjalankan pekerjaan.
- Klik hasil berpindah ke occurrence yang sama dengan highlight aktif dan penghitung. Enter/Shift+Enter berpindah maju/mundur dan wrap konsisten.
- Tutup panel membatalkan pekerjaan, menghapus highlight pencarian, dan mengembalikan fokus ke canvas. Hasil lama tidak boleh masuk ke dokumen baru.
- Scan tanpa text layer tidak dipresentasikan sebagai pencarian OCR. Tampilkan penjelasan bila tidak ada teks yang dapat dicari.

**Diterima jika:** mengetik cepat lalu pindah/tutup tab tidak menyebabkan crash, hasil tertukar, atau UI menampilkan hasil query lama.

### FR-07 — Tema dan menu tampilan [R1]

- Tema aplikasi: Terang, Gelap, Ikuti sistem; pilihan tersimpan. Default instalasi baru Ikuti sistem.
- “Balik warna halaman” adalah toggle terpisah, default mati untuk mempertahankan foto/diagram. Ctrl+D mempertahankan akses cepat toggle terang/gelap aplikasi; menu memberikan label yang sesuai perilaku ini.
- Pilihan inversi halaman berlaku sebagai preferensi baca aplikasi dan tidak mengubah isi PDF maupun output cetak. State terlihat pada menu.
- Semua kontrol termasuk tab, sidebar, field, dialog aplikasi, tooltip, dan menu mengikuti tema sejauh dukungan native memungkinkan. Dialog cetak Windows boleh mengikuti tema sistem.
- Menu memuat fit, rotasi, fullscreen, salin teks, snapshot, file terbaru, pengaturan aplikasi default, dan bantuan shortcut.

### FR-08 — File terbaru dan empty state [R1; beranda lengkap R2]

- Pertahankan maksimal 10 file terbaru. Menu menampilkan nama dan identitas path yang cukup untuk membedakan nama sama.
- Empty state memiliki tombol Buka PDF, hint Ctrl+O/drag-and-drop, dan akses File terbaru. Kontrol yang memerlukan dokumen disabled.
- Path yang tidak ditemukan memberi pesan; pengguna dapat membatalkan tanpa mengganggu dokumen lain.
- Pengaturan aplikasi default membuka Settings Windows melalui tindakan eksplisit. Jangan menyatakan Fpdf sudah default atau terdaftar tanpa verifikasi.
- R2 mengembangkan empty state menjadi beranda terbaru/lanjut baca, menyediakan hapus riwayat dan sesi restore opsional. Password tidak disimpan dalam riwayat/sesi.

### FR-09 — Cetak [R1]

- Cetak/Ctrl+P membuka dialog cetak Windows dengan pilihan printer serta rentang halaman yang valid.
- Output mempertahankan rasio halaman, rotasi baca, dan warna dokumen asli. Fit ke area cetak dengan posisi terpusat menjadi default; tidak meregangkan bitmap ke rasio printer.
- Pembatalan dialog tidak membuat print job. Gagal memulai/merender/mengirim halaman tidak dilaporkan berhasil; batalkan job dengan benar dan bersihkan resource.
- Jangan membuat preview atau pengaturan cetak dekoratif yang belum bekerja. Dialog preview khusus bukan syarat R1 dan membutuhkan scope berikutnya.

### FR-10 — Password dan error [R1]

- Password diminta dalam dialog modal dengan nama file, input tersamarkan, Buka, dan Batal. Enter mengirim; Escape membatalkan.
- Password salah menampilkan error inline dan memungkinkan retry. Batal mempertahankan tab/dokumen sebelumnya. Password tidak disimpan atau dimasukkan log.
- File rusak, format tidak didukung, akses gagal, file hilang, serta engine tidak tersedia diberi pesan berbeda bila kode error dapat membedakannya; jangan menebak penyebab.
- Dialog tidak boleh berada di belakang jendela utama dan harus dapat dipakai dengan keyboard.

## 10. Shortcut dan prioritas Escape

| Input | Perilaku |
|---|---|
| Ctrl+O / Ctrl+W | Buka / tutup tab |
| Ctrl+F | Buka pencarian |
| Enter / Shift+Enter di pencarian | Hasil berikut/sebelum |
| Ctrl+C / Ctrl+A | Salin / pilih semua sesuai fokus; di canvas berlaku pada halaman |
| Ctrl+P | Cetak |
| Ctrl+D | Toggle tema terang/gelap aplikasi |
| Ctrl++ / Ctrl+- | Zoom masuk/keluar |
| Ctrl+0 / Ctrl+1 | Fit halaman / 100% |
| Ctrl+wheel | Zoom berpusat di kursor |
| Space+drag / Shift+drag | Pan sementara / area zoom sementara di canvas |
| F11 | Toggle fullscreen |

Escape menutup satu interaksi terdekat per penekanan: dialog/popup yang fokus → drag aktif → panel pencarian → fullscreen. Tidak menutup tab atau membatalkan beberapa lapisan sekaligus.

## 11. Kinerja dan keandalan

Target berikut merupakan acceptance budget yang diusulkan, bukan angka kinerja yang telah dicapai. Ukur dengan build release dan fixture tetap pada PC Windows referensi 4-core, RAM 8 GB, SSD lokal. Catat model CPU, OS, scaling, versi engine, jumlah halaman, ukuran, dan karakter isi fixture.

| Ukuran | Target R1 |
|---|---|
| Startup tanpa dokumen | Shell dapat digunakan ≤1 detik pada p95 dari 20 peluncuran |
| PDF teks 100 halaman, ≤20 MB | Halaman pertama terbaca ≤1,5 detik pada p95 dari 20 pembukaan cold-process |
| PDF scan 100 halaman, ≤100 MB | Halaman pertama terbaca ≤3 detik pada fixture referensi; jangan menunggu render seluruh dokumen |
| Feedback aksi kontrol | State/progres terlihat ≤100 ms; hasil render kompleks boleh menyusul |
| Pengetikan query | Tidak kehilangan input atau membekukan window; tampilkan status bila pekerjaan >300 ms |
| Zoom/scroll | Input tetap ditangani selama render; hasil pekerjaan usang tidak menggantikan frame baru |
| Cache bitmap | Anggaran awal 256 MiB total lintas tab; dapat diturunkan saat alokasi gagal; tidak mencakup RAM internal engine |
| Stress lifecycle | 50 siklus buka/cari/pindah/tutup tidak crash atau menyisakan pekerjaan aktif pada dokumen tertutup |

Implementasi perlu mengantrekan render yang relevan dengan viewport, membatasi alokasi berdasarkan ukuran/anggaran, dan membatalkan pekerjaan usang. Memindahkan render ke thread lain saja tidak cukup: seluruh akses PDFium harus mengikuti strategi ownership/serialisasi yang konsisten, termasuk membuka, menutup, dan unload engine. Jangan mengandalkan detached thread yang masih mengakses state aplikasi setelah tab ditutup.

Cache hanya optimasi; kegagalan alokasi menurunkan kualitas/ukuran render dengan pesan ringan bila perlu, bukan crash. Penutupan aplikasi menghentikan worker sebelum resource PDFium dan dokumen dihancurkan.

## 12. Batas teknis dan penyimpanan

- Pertahankan pendekatan aplikasi native Windows dan engine PDFium yang tersedia, kecuali perubahan terbukti diperlukan. Migrasi framework besar bukan syarat visual modern.
- Pisahkan tanggung jawab shell/layout, state dokumen per tab, render/cache, pencarian, clipboard, dan print agar perubahan UI tidak mencampur lifecycle dokumen.
- State per tab mencakup identitas dokumen, posisi, zoom/fit, rotasi, alat, dan query/hasil milik tab. Pindah tab tidak boleh memakai hasil tab lain.
- Preferensi dan riwayat tetap lokal. Versikan skema state dan baca format posisi lama. PDF asli tidak ditulis ulang oleh operasi baca.
- Riwayat menyimpan path lokal; tampilkan ini secara wajar dalam pengaturan dan sediakan kontrol hapus pada peningkatan beranda R2. Tidak memerlukan telemetry cloud untuk mengukur keberhasilan.

## 13. Prioritas rekomendasi lanjutan

| Prioritas/rilis | Fitur | Ketentuan |
|---|---|---|
| R2 | Thumbnail | Lazy render, memakai anggaran cache, klik menuju halaman, tidak memperlambat first page |
| R2 | Hyperlink internal/web | Internal melompat tepat; eksternal menunjukkan tujuan dan memakai browser default; abaikan skema yang tidak didukung |
| R2 | Beranda dan restore sesi | Riwayat/lanjut baca jelas, restore opsional, tidak menyimpan password |
| R2 | Installer/Open with | Registrasi tipe file dan uninstall benar; default dipilih pengguna melalui mekanisme Windows |
| Berikutnya | Bookmark pribadi, dua halaman, back/forward | Scope navigasi tersendiri; bedakan bookmark pribadi dari outline PDF |
| Berikutnya | Highlight/catatan/form | Memerlukan save, undo, status perubahan, dan kompatibilitas file |
| Opsional | OCR | Pemrosesan eksplisit, ukuran engine dan konsumsi resource terukur |

## 14. Verifikasi dan kriteria rilis

### Pengujian visual dan interaksi

- Bandingkan lima state utama dengan gambar; semua perintah tetap dapat diakses pada tiga kelompok lebar jendela.
- Uji mouse, trackpad, keyboard, DPI berbeda, multi-monitor, terang/gelap, menu dekat tepi layar, dan nama file panjang/Unicode.
- Uji PDF teks, scan, outline bertingkat, tanpa outline, password, rusak, landscape, campuran ukuran, dan halaman besar.
- Uji zoom tinggi, rotasi lalu seleksi/cari, perpindahan tab saat mencari, penutupan saat render, dan clipboard sedang tidak tersedia.
- Verifikasi cetak portrait/landscape, rentang, cancel, dan kegagalan; output PDF melalui printer virtual boleh dipakai sebagai bukti rasio/layout tanpa menghabiskan kertas.
- Kriteria aksesibilitas: seluruh kontrol utama dapat difokuskan, dikenali namanya, dan diaktifkan tanpa mouse; mode aktif dapat dikenali tanpa mengandalkan warna saja.

### Validasi pengguna

Lakukan uji tugas pada minimal lima pengguna yang belum mengenal aplikasi: buka PDF, aktifkan Tangan, salin kalimat, zoom area, cari kata, pindah hasil, dan buka dialog cetak. Target awal minimal empat dari lima menyelesaikan setiap tugas tanpa petunjuk fasilitator. Catat kesalahan dan waktu tugas lokal; ini target pengujian, bukan klaim usability saat ini.

### Definition of done R1

1. Semua FR R1 bekerja dan tidak ada fitur lama yang hilang tanpa keputusan tertulis.
2. Mode alat, halaman aktif, query, hasil, dan tab konsisten pada seluruh state.
3. Tidak ada toolbar overlap, kontrol terpotong yang tidak dapat diakses, dialog di luar layar, atau input yang terjebak.
4. Checklist lifecycle dan fixture PDF lulus; tidak ada crash pada stress scenario yang ditentukan.
5. Budget kinerja diukur dan dilaporkan. Kegagalan target tidak disamarkan sebagai selesai; optimasi atau penyesuaian target memerlukan bukti dan keputusan eksplisit.
6. Build aplikasi, versi PDFium, langkah build, fixture, dan hasil verifikasi dapat direproduksi.

## 15. Risiko dan keputusan desain

| Risiko/trade-off | Keputusan |
|---|---|
| Semua fitur dipajang membuat toolbar padat | Tiga alat tetap langsung; opsi sekunder di menu dan overflow adaptif |
| Mode pan/area/teks saling bertabrakan | Satu mode aktif dengan prioritas gesture eksplisit |
| UI baru terasa lambat | Responsivitas dan lifecycle masuk R1, bukan ditunda sebagai polishing |
| Dark mode merusak interpretasi warna gambar | Tema dan inversi dipisahkan; cetak tetap warna asli |
| Mockup memberi kesan fitur sudah tersedia | Inventaris membedakan ada, tersembunyi, parsial, dan usulan |
| Scope menjadi editor PDF | Anotasi, form, OCR, dan konversi dipisahkan dari redesign inti |
| Modernisasi native membutuhkan kerja custom controls | Gunakan komponen native bila memadai; custom painting harus mempertahankan keyboard dan aksesibilitas |

Dokumen ini adalah spesifikasi produk redesign. Penulisan PRD tidak mengubah aplikasi atau menyatakan rekomendasi sudah diimplementasikan.
