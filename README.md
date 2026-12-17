# Fpdf

Pembaca PDF native Windows berbasis Win32 dan PDFium. Buka `D:\Apps\PDF\Fpdf.exe` untuk menjalankan versi terpasang. Folder `build` berisi output pengembangan; bukan lokasi aplikasi yang perlu dipilih pengguna.

## Tampilan

Antarmuka modern: satu warna aksen biru (#2563EB), permukaan netral, garis pemisah 1 px, radius 8 DIP, dan toolbar berbasis ikon.

- **Header (44 DIP):** logo kecil, tab dokumen berbentuk pill (tab aktif putih + border halus, tombol × per tab), tombol + tab baru, kontrol jendela digambar vektor. Area kosong header dipakai menggeser jendela; klik dua kali memaksimalkan.
- **Toolbar (52 DIP):** Buka PDF, navigasi halaman (`< 1 / 24 >` di dalam field membulat), segmentasi alat (Pilih teks · Tangan · Area zoom), kontrol zoom (`− 100% ▾ +`, klik persentase membuka menu Sesuaikan + preset), Cari, Cetak, dan menu lainnya. Saat dokumen belum dibuka hanya Buka PDF dan menu yang tampil.
- **Sidebar (default 260 DIP, dapat digeser 220–360):** Daftar isi atau hasil pencarian, saling menggantikan. Field pencarian dengan ikon, chip filter `Aa` dan `Kata utuh`, penghitung hasil, serta kartu hasil dengan cuplikan yang dipotong rapi.
- **Canvas:** latar abu lembut, halaman putih dengan border tipis dan bayangan satu tingkat. Scrollbar disembunyikan bila tidak diperlukan.
- **Status bar (28 DIP):** halaman, hint konteks alat, dan persentase zoom. Notifikasi tampil sebagai toast mengambang.
- **Empty state:** ikon dokumen, judul, subjudul, tombol utama *Buka PDF*, tombol sekunder *File terbaru*, dan hint `Ctrl + O`.

Tema Terang/Gelap/Ikuti sistem dipisahkan dari inversi warna halaman. PDF asli tidak pernah disimpan ulang oleh operasi baca.

## Pintasan

`Ctrl+O` buka · `Ctrl+W` tutup tab · `Ctrl+Tab` / `Ctrl+Shift+Tab` pindah tab · `Ctrl+F` cari · `Ctrl+P` cetak · `Ctrl+C` salin teks · `Ctrl+A` pilih semua di halaman · `Ctrl+0` sesuaikan halaman · `F11` layar penuh · `Space` geser sementara · `Shift` area zoom sementara.

## Build dan verifikasi

Lingkungan yang dipakai: Windows 11 x64, CMake, Ninja dan GCC MinGW-w64 16.2.0. Jalankan `scripts/build.ps1` dari PowerShell, atau `cmake --build build` bila `build/` sudah terkonfigurasi. PDFium dimuat dari DLL di samping executable.

Pengujian integrasi memakai fixture sintetis di `tests/fixtures`, state terpisah, dan Microsoft Print to PDF. Password fixture: `fpdf-test`. Buat ulang fixture dengan `python scripts/make_fixtures.py` jika PyMuPDF tersedia. Periksa hasil cetak dengan `python scripts/check_print.py`.

Sumber dan executable sebelum redesign modern ada di `backups/pre-modern-2026`. Untuk rollback, tutup aplikasi lalu salin `backups/pre-modern-2026/Fpdf-before-modern.exe` menjadi `Fpdf.exe`.

Dokumen desain dan tangkapan layar: `design/modern-ui-redesign.md` dan `design/screens-modern/`.

## Batas verifikasi

Pengujian otomatis tidak menggantikan pengujian lima pengguna, perangkat/multi-monitor lain, atau semua PDF di dunia nyata. Hasil benchmark di `design/benchmark-results.json` memakai fixture sintetis dan shell tersembunyi, dengan cache file OS tetap aktif; angka tersebut bukan pengukuran visual first-frame atau bukti seluruh acceptance budget PRD tercapai.

Thumbnail, anotasi, OCR dan restore seluruh sesi belum termasuk cakupan ini.
