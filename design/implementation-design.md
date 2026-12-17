# Desain implementasi redesign Fpdf

Tanggal: 11 Desember 2026. Status: untuk persetujuan sebelum implementasi.

## Tujuan dan sumber keputusan

Implementasikan R1 dari `PRD-Fpdf-Redesign-UI-UX.md` pada pembaca Windows yang ada. Lima konsep reader menjadi acuan komposisi; gambar tambahan dengan thumbnail tidak memperluas R1 ke R2. Pertahankan C++/Win32 dan PDFium, operasi baca tidak menulis ulang PDF.

Keberhasilan berarti tampilan mendekati referensi sekaligus navigasi, alat, pencarian, tab, clipboard, tema, password dan cetak bekerja. Angka benchmark dan keberhasilan aksesibilitas tidak boleh diklaim tanpa pengukuran.

## Pendekatan dan trade-off

Direkomendasikan: modernisasi Win32 secara bertahap dengan perbaikan ownership dokumen dan pekerjaan PDFium. Ini mempertahankan distribusi lokal dan fungsi lama, tetapi memerlukan layout, painting, fokus dan aksesibilitas kontrol yang disiplin.

Alternatif perubahan kosmetik saja lebih kecil, tetapi meninggalkan risiko thread pencarian dan render yang memblokir UI sehingga tidak memenuhi R1. Migrasi ke framework baru memudahkan sebagian styling, tetapi menambah distribusi dan risiko regresi; tidak dipilih.

## Shell dan visual

- Segoe UI, permukaan putih, canvas #E8ECF1, teks #20242C, border #D8DEE7, aksen #2563EB. Tema gelap mengikuti token PRD.
- Baris tab 40–44 DIP, toolbar 48–56 DIP, status 26–30 DIP. Tab aktif ditandai garis biru; penutupan memiliki hit target nyata.
- Toolbar: Buka PDF, panel, navigasi halaman, Pilih teks/Tangan/Area zoom, zoom, Sesuaikan, Cari, Cetak, menu.
- Sidebar daftar isi dan pencarian saling menggantikan. Hasil pencarian menampilkan cuplikan, halaman dan occurrence yang konsisten dengan highlight aktif.
- Pada lebar menengah label alat dapat disingkat menjadi ikon dengan tooltip; pada lebar sempit alat dan perintah sekunder memakai menu. Sidebar menjadi overlay. Kontrol tetap tersedia pada 640 × 420 DIP.
- Empty state menyediakan Buka PDF, petunjuk drop/Ctrl+O dan file terbaru. Tidak menampilkan fitur R2 yang belum bekerja.

## Pemisahan tanggung jawab

- Shell/layout mengelola DPI, kontrol, menu, tema dan fokus; tidak memiliki handle PDFium.
- Document session memiliki identitas stabil, handle dokumen, metadata halaman dan state baca tiap tab. Indeks tab bukan identitas pekerjaan.
- Worker terkelola memiliki antrean akses PDFium yang diserialisasi untuk buka, render, ekstraksi, pencarian, clipboard teks, cetak dan tutup. Tidak ada detached thread yang mengakses AppState.
- Hasil worker dikirim sebagai data milik pesan dengan identitas dokumen dan generation. UI mengabaikan hasil yang tidak lagi cocok.
- Render/cache memprioritaskan halaman terlihat, membatasi bitmap dan anggaran total awal 256 MiB lintas tab. Kegagalan alokasi tidak mematikan aplikasi.
- Pencarian memakai debounce sekitar 200 ms, token pembatalan dan state per dokumen. Query kosong/tutup panel membatalkan pekerjaan dan membersihkan highlight.
- Shutdown membatalkan pekerjaan, menghentikan dan join worker, menutup semua dokumen, lalu unload PDFium.

## Perilaku dan penyimpanan

Satu enum alat menggantikan kombinasi boolean. Gesture sementara mengikuti Shift area zoom, Space pan, kemudian alat aktif. Pergantian alat membatalkan capture/drag. Shortcut pada field tetap menjadi milik field.

State baca menyimpan halaman/anchor relatif, zoom/fit, rotasi dan alat. Skema diberi versi dan tetap membaca offset/zoom lama. Tema Terang/Gelap/Ikuti sistem tersimpan terpisah dari inversi halaman. Password tidak disimpan.

Menu menggunakan command yang sama dengan toolbar untuk fit, rotasi, fullscreen, salin, snapshot dan recent. Cetak tetap memakai dialog Windows, mempertahankan rasio, rotasi baca dan warna asli. Error buka/password/clipboard/cetak tidak dilaporkan sebagai sukses.

## Verifikasi

Tambahkan konfigurasi build Release yang dapat diulang; periksa toolchain lokal karena compiler belum tersedia pada PATH saat audit awal. Buat fixture teks, scan, outline, password, rusak, landscape dan ukuran campuran dengan sumber/versi dicatat.

Uji visual lima state utama, tema, tiga kelompok lebar dan scaling. Uji tab, keyboard, seleksi/zoom/rotasi, occurrence pencarian, pembatalan dan shutdown. Jalankan 50 siklus lifecycle dan pemeriksaan cache. Uji cetak virtual portrait/landscape, range, cancel dan failure bila lingkungan mendukung.

Laporkan bukti build, hasil otomatis dan inspeksi aplikasi secara terpisah dari pengujian yang belum dijalankan. Benchmark PRD memerlukan 20 peluncuran/pembukaan serta spesifikasi PC. Validasi lima pengguna tetap memerlukan pengguna nyata dan tidak diganti hasil pengujian otomatis.

## Batas rilis

Thumbnail, hyperlink, sesi restore, installer, anotasi, OCR dan editor PDF berada di luar implementasi R1. Tidak ada perubahan binary aplikasi sebelum desain dan rencana implementasi disetujui. Folder saat audit tidak memiliki `.git`; jangan membuat riwayat atau commit tanpa kebutuhan yang jelas.
