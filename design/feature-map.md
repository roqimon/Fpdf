# Pemetaan fitur dan redesign Fpdf

Tanggal: 11 Desember 2026. Dasar: src/main.cpp dan src/pdfium_api.h yang dibaca saat audit. Status implementasi berdasarkan kode, bukan pengujian menyeluruh setiap PDF. Gambar adalah usulan UI, bukan bukti fitur sudah dirilis.

## Prinsip desain

- Area dokumen mendapat ruang terbesar. Toolbar mempertahankan akses langsung ke mode Pilih teks, Tangan, dan Area zoom.
- Tiga alat merupakan pilihan yang saling eksklusif dalam rancangan. Kode sekarang memakai boolean terpisah, sehingga penyatuan state adalah perubahan perilaku yang perlu diterapkan nanti.
- Toolbar: Buka; panel navigasi; halaman sebelumnya/nomor/total/berikutnya; Pilih teks/Tangan/Area zoom; zoom; Sesuaikan; Cari; Cetak; menu.
- Pada jendela sempit, label alat dan perintah sekunder masuk menu overflow. Mode aktif tetap terlihat; kontrol tidak boleh saling menimpa.
- Daftar isi, thumbnail, dan hasil pencarian memakai satu area sidebar bergantian. Bookmark pribadi dipisahkan dari daftar isi bawaan PDF.
- Semua screen menggunakan desain desktop Windows yang sama, bahasa Indonesia, Segoe UI, putih/abu dingin, aksen biru, border halus.

## Inventaris dan penempatan

| Fitur | Status sekarang | Penempatan rancangan | Screen |
|---|---|---|---|
| Buka PDF melalui dialog | Ada | Tombol Buka; Ctrl+O | 01, 06 |
| Drag-and-drop beberapa file | Ada | Area kosong/beranda dan jendela pembaca | 06 |
| Buka melalui argumen file | Ada, parsing satu path sederhana | Integrasi Open with; tidak perlu tombol | 06 |
| Multi-tab dan tambah tab | Ada | Baris tab dengan + | 01–05 |
| Tutup tab | Ctrl+W ada; × hanya teks judul, handler klik tidak ditemukan | Tombol × nyata; Ctrl+W | 01–05 |
| Halaman sebelum/berikut dan input nomor | Ada | Toolbar, nomor dari total | 01–05 |
| Scroll vertikal/horizontal | Ada | Canvas dan scrollbar | 01–05 |
| Pilih teks dengan drag | Ada | Tombol Pilih teks, state aktif | 02 |
| Salin seleksi / teks halaman | Ada; tanpa seleksi menyalin halaman aktif | Menu konteks dan menu utama; Ctrl+C | 02, 05 |
| Pilih semua pada halaman | Ada | Menu konteks; Ctrl+A, label menjelaskan cakupan halaman | 02 |
| Mode tangan/pan | Ada | Tombol Tangan langsung di toolbar | 01 |
| Pan sementara | Space+drag, tombol tengah, drag kanan ada | Hint kontekstual; tidak perlu tiga tombol | 01 |
| Area zoom | Ada; Shift+drag juga mengaktifkan | Tombol Area zoom; marquee dan crosshair | 03 |
| Zoom +/- dan preset | Ada; 25–800% via batas zoom, preset 50–800% | Toolbar - / persentase dropdown / + | 03, 05 |
| Zoom Ctrl+wheel di titik kursor | Ada | Hint alat/bantuan | 03 |
| Fit width/page/height | Ada | Satu dropdown Sesuaikan dengan ketiga opsi | 05 |
| 100% | Ada, Ctrl+1 | Menu tampilan/persentase | 05 |
| Pencarian lintas halaman dan highlight | Ada | Tombol Cari; panel pencarian | 04 |
| Hasil sebelumnya/berikutnya dan penghitung | Ada | Panel, Enter/Shift+Enter | 04 |
| Match case dan whole word | Logika dan kontrol ada, disembunyikan layout | Dua checkbox berlabel jelas | 04 |
| Daftar cuplikan hasil | Data dan listbox ada, belum ditampilkan sebagai panel | Sidebar hasil yang dapat dipilih | 04 |
| Tutup pencarian | Ada, Escape | Tombol × dan Escape | 04 |
| Daftar isi bawaan PDF | Ada | Sidebar Daftar isi; empty state jika tidak ada | 01 |
| Rotasi | Ada, 90 derajat searah jarum jam | Menu Tampilan: Putar 90° | 05 |
| Fullscreen | Ada, F11; bukan mode fokus yang menyembunyikan toolbar | Menu Tampilan: Layar penuh | 05 |
| Mode gelap | Ada, termasuk inversi warna dokumen | Menu tampilan menjelaskan inversi; pemisahan tema adalah rekomendasi | 05 |
| File terbaru | Ada, maksimal 10 path | Beranda daftar terbaru, menu File terbaru | 06 |
| Posisi baca dan zoom tersimpan | Ada, berdasarkan path dan offset scroll | Lanjut membaca dari daftar terbaru; menyimpan halaman/anchor lebih baik adalah usulan | 06 |
| Cetak rentang halaman | Ada, dialog Windows | Dialog native tetap tersedia; preview modern adalah usulan | 07 |
| Snapshot area yang terlihat ke clipboard | Fungsi dan handler ada, tombol/shortcut akses belum ditemukan | Menu: Salin tampilan sebagai gambar; jangan disebut ekspor PDF | 05 |
| Buka pengaturan aplikasi default | Handler membuka Windows Settings ada, akses UI belum ditemukan; belum bukti registrasi aplikasi | Menu: Pengaturan aplikasi default; butuh registrasi installer | 06 |
| PDF dengan password, retry, batal | Ada | Dialog password dengan pesan gagal inline | 08 |
| Pesan gagal membuka PDF | Ada, pesan umum | Error yang menjelaskan file rusak/tidak didukung/akses ditolak bila kode error mendukung | 08 |
| Minimize/maximize/close dan resize | Ada | Kontrol Windows pada baris judul | Semua |
| Dua halaman | Baru deklarasi state dan ID; alur tidak ditemukan | Rekomendasi tahap berikut; jangan tampil sebagai fitur jadi | — |
| Riwayat navigasi back/forward | Baru deklarasi state dan ID; alur tidak ditemukan | Rekomendasi; berbeda dari tombol halaman sebelum/berikut | — |

## Rekomendasi tambahan

| Prioritas | Rekomendasi | Alasan dan trade-off |
|---|---|---|
| P0 | Lifecycle worker pencarian aman, debounce, pembatalan; render responsif dengan aturan akses PDFium yang konsisten | Dasar reader cepat; memindahkan render ke thread sembarangan berisiko |
| P0 | Batas bitmap dan anggaran cache lintas tab | Zoom tinggi dan banyak tab dapat membebani RAM; komentar batas alokasi sekarang belum diikuti clamp ukuran bitmap |
| P0 | Layout adaptif, DPI, tooltip, nama aksesibilitas, fokus keyboard | Tombol tanpa label dan toolbar bertumpuk menghambat pengguna umum |
| P0 | Klik × tab nyata; tutup aplikasi membersihkan semua dokumen/worker | Keandalan sebelum perluasan fitur |
| P0 | Cetak mempertahankan rasio dan menangani kegagalan | Implementasi sekarang meregangkan bitmap ke area printer |
| P1 | Thumbnail lazy, hyperlink internal/web | Navigasi dokumen umum; thumbnail jangan dirender seluruhnya saat membuka |
| P1 | Beranda file terbaru dan pemulihan seluruh sesi | Beranda adalah UI baru atas data recent; session restore seluruh tab belum ada |
| P1 | Tema UI terpisah dari inversi halaman | Foto/diagram perlu pilihan mempertahankan warna asli |
| P1 | Registrasi Open with, installer, versi dan mekanisme pembaruan | Distribusi ke pengguna umum; pengaturan default Windows saja tidak cukup |
| P2 | Bookmark pribadi, dua halaman, navigasi back/forward | Membantu dokumen panjang, bukan blocker reader dasar |
| P2 | Highlight/catatan tersimpan, form PDF | Membutuhkan alur save, undo, dan kompatibilitas, bukan sekadar ikon |
| P3 | OCR opsional | Membantu scan, tetapi menambah ukuran dan proses; pencarian sekarang bergantung pada text layer |

AI chat, konversi Office, cloud sync, dan editor penuh tidak menjadi fokus rancangan ini.

## Daftar gambar

1. 01-reader-hand: daftar isi, multi-tab, mode Tangan aktif, navigasi dan zoom.
2. 02-text-selection: Pilih teks aktif, seleksi dan menu konteks Salin/Pilih semua halaman.
3. 03-area-zoom: Area zoom aktif, marquee, hint Shift+drag/Ctrl+wheel.
4. 04-search: hasil pencarian, cuplikan, match case/whole word, highlight dan navigasi hasil.
5. 05-dark-view-menu: dark/inversi, menu fit width/page/height, putar, fullscreen, snapshot, salin teks.
6. 06-home-recent: beranda, buka/drop, file terbaru, lanjut baca, akses pengaturan default. Beranda adalah usulan.
7. 07-print: dialog cetak dengan range dan preview. Preview/opsi fit modern adalah usulan.
8. 08-password: dialog password dengan retry dan batal; input tersamarkan.

Semua fitur inti memiliki tempat, tetapi tidak semuanya harus terlihat bersamaan. Screen 01 memakai daftar isi yang sudah ada; thumbnail/bookmark pribadi tetap tercatat sebagai rekomendasi, tidak disamarkan sebagai implementasi saat ini.
