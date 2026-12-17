# Rencana implementasi redesign Fpdf R1

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Membuat pembaca PDF native yang mengikuti referensi visual dan memenuhi perilaku R1.

**Architecture:** Shell Win32 menampilkan state session per dokumen. Worker terkelola menserialisasi operasi PDFium; UI menerima hasil beridentitas dokumen/generation dan tidak menerima hasil usang. Bitmap diprioritaskan sesuai viewport dan dibatasi lintas tab.

**Tech Stack:** C++17, Win32, PDFium dinamis dari `pdfium.dll`, CMake, CTest.

**Spec:** [implementation-design.md](implementation-design.md), [PRD-Fpdf-Redesign-UI-UX.md](PRD-Fpdf-Redesign-UI-UX.md).

## Global Constraints

- Pertahankan C++/Win32 dan PDFium; tidak menulis ulang PDF saat membaca.
- Gunakan Segoe UI dan token warna/ukuran DIP dalam PRD; minimum jendela 640 × 420 DIP.
- Semua operasi PDFium mengikuti ownership/serialisasi yang sama; tidak ada detached thread.
- Cache bitmap awal maksimal 256 MiB total lintas tab; zoom 25–800%.
- Preferensi lokal, state berversi dan kompatibel dengan offset/zoom lama; password tidak disimpan.
- Thumbnail, hyperlink, restore sesi, installer, anotasi dan OCR bukan R1.
- Jangan mengklaim benchmark, aksesibilitas atau validasi pengguna yang belum diuji.
- Simpan salinan sumber dan executable awal sebelum mengganti implementasi. Folder bukan repository Git; commit tidak menjadi syarat.

## Review Focus

1. Pindah/tutup tab ketika pencarian atau render berlangsung: hasil lama tidak menyentuh session baru.
2. Zoom tinggi, halaman besar dan banyak tab: alokasi terbatas tanpa crash atau overflow.
3. Field sedang fokus: shortcut edit dan Space/Shift tidak diambil canvas.
4. Rotasi dan ukuran halaman campuran: fit, seleksi, pencarian dan cetak memakai transformasi yang sama.
5. DPI tinggi dan jendela sempit: seluruh perintah tetap dapat dicapai dengan keyboard dan menu.

## 1. Build dan baseline

**Files:** `CMakeLists.txt`, `scripts/build.ps1`, `tests/fixtures/`, `tests/core_tests.cpp`, `backups/`, `README.md`.

**Interfaces:** executable `Fpdf`, executable pengujian `FpdfTests`, `ctest --test-dir build -C Release --output-on-failure`.

- [ ] Simpan sumber/executable awal, temukan compiler x64 dan catat versi PDFium/lingkungan.
- [ ] Tambahkan build C++17 beserta Win32 libraries yang diperlukan, copy DLL ke direktori output dan build baseline.
- [ ] Sediakan fixture teks, scan, outline bertingkat, password, rusak, landscape, ukuran campuran; catat asal fixture dan batas pengujiannya.
- [ ] Buktikan baseline dapat membuka fixture dan tutup tanpa mengubah file; simpan hash input/output dan catatan kegagalan awal.

## 2. Ownership dokumen dan worker

**Files:** `src/document_session.h`, `src/pdf_worker.h`, `src/pdf_worker.cpp`, `src/main.cpp`, `tests/core_tests.cpp`.

**Interfaces:** `DocumentId` berupa `uint64_t`; `DocumentSession` memiliki state baca, query, hasil dan metadata; `PdfWorker::Submit`, `PdfWorker::Cancel`, `PdfWorker::Shutdown` mengelola antrean pekerjaan. Hasil membawa `DocumentId` dan generation.

- [ ] Tulis dan jalankan pengujian gagal untuk stale generation, pembatalan, penutupan saat pekerjaan aktif, dan shutdown berurutan.
- [ ] Implementasikan worker joinable serta lifetime session; seluruh pemanggilan PDFium memakai jalur serial yang sama, termasuk buka/tutup/print/clipboard dan unload.
- [ ] Ubah main.cpp untuk mengonsumsi hasil milik pesan, menolak identitas/generation yang tidak cocok dan membersihkan hasil saat shutdown.
- [ ] Jalankan tes sampai lulus; uji 10 tab dan 50 siklus buka/cari/pindah/tutup dengan fixture, tanpa crash atau pekerjaan tertinggal.

## 3. Render, cache dan transformasi

**Files:** `src/reader_geometry.h`, `src/render_cache.h`, `src/render_cache.cpp`, `src/main.cpp`, `tests/core_tests.cpp`.

**Interfaces:** transformasi halaman ↔ canvas menggunakan ukuran, zoom, rotasi dan scroll session; cache diindeks dokumen/halaman/ukuran/rotasi/inversi dengan budget 256 MiB.

- [ ] Tulis tes gagal untuk transformasi keempat rotasi, fit halaman campuran, overflow ukuran bitmap dan eviction lintas tab.
- [ ] Antrekan render halaman terlihat; jangan merender PDFium di WM_PAINT. Buang hasil render usang dan invalidasi canvas saat hasil relevan tersedia.
- [ ] Terapkan alokasi terukur, eviction dan fallback saat gagal; periksa ukuran sebelum mengalikan stride/height.
- [ ] Jalankan tes sampai lulus; uji resize, zoom 25/100/800%, rotasi, scroll dan tutup saat render.

## 4. Shell dan layout visual

**Files:** `src/ui_theme.h`, `src/ui_layout.h`, `src/ui_shell.cpp`, `src/main.cpp`, `tests/core_tests.cpp`.

**Interfaces:** `LayoutShell` menghitung rect dalam DIP untuk tab, toolbar, sidebar, canvas dan status. Command ID bersama menghubungkan toolbar/menu/shortcut.

- [ ] Tulis tes gagal untuk layout 640/900/1200 DIP pada scaling 100/125/150/200%; periksa overlap, batas viewport dan akses perintah overflow.
- [ ] Implementasikan baris tab, tombol × dengan hit-test, +, toolbar sesuai urutan PRD, sidebar dan status bar. Tambahkan tooltip serta fokus keyboard yang terlihat.
- [ ] Terapkan overlay sidebar sempit, dropdown alat/fit, ellipsis nama panjang dan tab scroll. Nonaktifkan command dokumen pada empty state.
- [ ] Inspeksi aplikasi native pada lima state referensi; simpan screenshot dan perbaiki ketidakcocokan yang mengganggu keterbacaan/komposisi.

## 5. Alat baca, navigasi dan clipboard

**Files:** `src/document_session.h`, `src/reader_geometry.h`, `src/main.cpp`, `tests/core_tests.cpp`.

**Interfaces:** `ReaderTool { Text, Hand, AreaZoom }`; prioritas gesture Shift → Space → alat aktif. State posisi memakai halaman dan anchor relatif.

- [ ] Tulis tes gagal untuk prioritas gesture, pergantian alat saat drag, validasi halaman 1–N, pemilihan tab setelah penutupan dan normalisasi path.
- [ ] Implementasikan tiga alat eksklusif, pembatalan capture, navigasi/fit/preset/rotasi, outline hierarkis dan state baca per tab.
- [ ] Pertahankan shortcut field; tambahkan menu Salin/Pilih semua di halaman dan snapshot canvas. Tampilkan feedback clipboard berhasil/gagal/tanpa text layer.
- [ ] Jalankan tes dan uji mouse/keyboard: tab aktif/nonaktif, Unicode, file duplikat, drag kanan, Escape bertahap, fullscreen dan posisi baca setelah resize/rotasi.

## 6. Sidebar pencarian

**Files:** `src/document_session.h`, `src/pdf_worker.cpp`, `src/ui_shell.cpp`, `src/main.cpp`, `tests/core_tests.cpp`.

**Interfaces:** pencarian menerima identitas session, generation, query, match-case dan whole-word; hasil memiliki indeks occurrence, halaman, cuplikan dan rect highlight.

- [ ] Tulis tes gagal untuk kata utuh, case, query kosong, wrap occurrence, pembatalan dan hasil usang setelah perpindahan tab.
- [ ] Implementasikan debounce 200 ms, status Mencari/Tidak ditemukan/tanpa text layer, daftar cuplikan dan navigasi Enter/Shift+Enter.
- [ ] Ikat baris terpilih, penghitung, scroll dan highlight aktif pada occurrence yang sama. Tutup panel memulihkan panel sebelumnya dan fokus canvas.
- [ ] Jalankan tes serta skenario mengetik cepat sambil pindah/tutup tab; pastikan highlight dan hasil tidak tertukar.

## 7. Tema, preferensi, dialog dan cetak

**Files:** `src/ui_theme.h`, `src/preferences.cpp`, `src/main.cpp`, `tests/core_tests.cpp`.

**Interfaces:** `ThemePreference { System, Light, Dark }` terpisah dari `invertPages`; state file versi baru tetap membaca format lama. Print memakai warna asli dan rasio halaman setelah rotasi.

- [ ] Tulis tes gagal untuk migrasi offset/zoom lama, preferensi tema/inversi independen, batas 10 recent dan perhitungan fit cetak portrait/landscape.
- [ ] Terapkan tema seluruh chrome, deteksi perubahan sistem, menu tampilan/salin/recent/default/shortcut dan empty state Buka PDF.
- [ ] Pertahankan retry/batal password, bedakan error sesuai kode PDFium, dan pastikan modal/fokus benar. Jangan log/simpan password.
- [ ] Perbaiki cetak terpusat dengan rasio tetap; cek return code render/StartDoc/StartPage/EndPage/EndDoc dan AbortDoc saat gagal.
- [ ] Jalankan tes, uji PDF password/rusak/hilang dan cetak virtual dengan rentang, rotasi, cancel serta warna asli saat inversi aktif.

## 8. Verifikasi akhir dan distribusi lokal

**Files:** `design/verification-results.md`, `README.md`, `Fpdf.exe`, `scripts/`.

- [ ] Build Release bersih dan jalankan CTest; verifikasi DLL dan executable output memakai arsitektur yang sama.
- [ ] Jalankan matriks PRD untuk lima state visual, keyboard, DPI, ukuran jendela, fixture dan 50 siklus lifecycle; catat hasil dan batas lingkungan.
- [ ] Ukur 20 startup/pembukaan sesuai fixture benchmark serta RAM/cache; catat CPU/OS/DPI/engine. Jangan mengganti benchmark nyata dengan estimasi.
- [ ] Bandingkan implementasi dengan setiap FR R1 dan review perubahan untuk lifetime, error handling dan regresi fungsi lama.
- [ ] Setelah build dan pemeriksaan lulus, pasang executable di folder aplikasi dengan backup. Laporkan fitur selesai, bukti verifikasi dan pekerjaan yang memerlukan uji pengguna/perangkat lain.

## Pelaksanaan yang direkomendasikan

Kerjakan langsung dalam chat ini menggunakan executing-plans. Task saling bergantung pada ownership session/worker sehingga satu pelaksana menjaga konsistensi antarmuka. Tidak memerlukan chat baru atau agen tambahan. Rencana menunggu tinjauan pengguna sesuai workflow sebelum kode aplikasi diubah.
