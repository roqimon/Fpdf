# Bukti verifikasi redesign Fpdf

11 Desember 2026.

- Build Release native x64 berhasil. Konfigurasi: CMake/Ninja, GCC MinGW-w64 16.2.0, Windows 11 Pro 10.0.26300.
- CTest menjalankan `reader_core` dan `reader_integration`. Integrasi memuat PDFium asli dan fixture sintetis; mencakup pencarian, state tab, area zoom, rotasi, alokasi bitmap tinggi, 50 siklus buka/cari/tutup, password salah/retry/batal, posisi baca berversi serta cetak virtual.
- `scripts/check_print.py` memeriksa jumlah halaman, rasio isi dan latar putih pada hasil printer virtual, termasuk saat inversi baca aktif.
- Executable utama sebelumnya belum diperbarui pada akhir turn pertama implementasi. Keluhan pengguna bahwa aplikasi lama tetap tampil sesuai keadaan tersebut; perbaikannya memasang build di `D:\Apps\PDF\Fpdf.exe` dan memeriksa hash terhadap output build.
- Inspeksi langsung executable utama menunjukkan toolbar redesign, tiga alat beraksen biru, canvas terang dan empty state baru. Inspeksi menemukan masalah urutan/clipping child window pada tombol empty state; perbaikan menambahkan penempatan tombol di atas canvas serta style clipping antarkontrol.
- Hasil benchmark tersimpan terpisah di `benchmark-results.json`: 20 proses baru per fixture, cache file OS tidak dibersihkan. Mesin pengukuran Ryzen 5 6600H, 6 core/12 thread, RAM sekitar 16 GB. Tidak setara dengan PC referensi 4-core/8 GB dalam PRD.

Belum diklaim lulus: validasi lima pengguna, seluruh matriks perangkat fisik/DPI/multi-monitor, seluruh PDF kompleks, dan seluruh acceptance budget PRD. Buka/cetak serta operasi singkat hit-test masih memakai jalur sinkron dengan mutex PDFium; render progresif bergantung pada kesempatan pause yang diberikan engine.
