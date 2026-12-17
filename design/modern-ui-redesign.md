# Redesign modern Fpdf — catatan desain

14 Desember 2026. Cakupan: shell visual (header, toolbar, sidebar, canvas, status bar) pada basis C++/Win32 + PDFium yang sama. Struktur dokumen, worker, pencarian, cetak, dan penyimpanan state tidak diubah perilakunya.

## Arah visual

Tujuan: lebih tenang dan konsisten. Satu aksen, banyak ruang kosong, garis rambut 1 px, tanpa gradien, tanpa bayangan dekoratif, ikon garis dari Segoe MDL2 Assets, teks Segoe UI Variable Text.

| Token | Terang | Gelap |
|---|---|---|
| Permukaan | `#FFFFFF` | `#1A1B1E` |
| Header | `#F7F8FA` | `#141518` |
| Canvas | `#EFF1F4` | `#0E0F11` |
| Teks | `#1B1F24` | `#E8EAED` |
| Teks sekunder | `#687285` | `#96A0B0` |
| Border / hairline | `#E2E5E9` / `#F0F2F5` | `#2C2F35` / `#212328` |
| Field | `#F2F4F7` | `#23252A` |
| Hover | `#EEF0F4` | `#26292E` |
| Aksen | `#2563EB` | `#568EFF` |
| Aksen lembut | `#E8F0FE` | `#1E2C44` |

Metrik: header 44, toolbar 52, status 28, kontrol 32, radius 8 (field/segmen 6–7), grid jarak 4 DIP, jarak antar grup 9–16 DIP. Semua posisi memakai `Dip()` sehingga mengikuti DPI monitor (diuji pada 125%).

## Struktur yang berubah

1. **Header = tab pill.** Tab tidak lagi memakai `WC_TABCONTROL` yang terlihat. Kontrol native tetap ada tetapi tersembunyi sebagai model data (nama tab, seleksi, hapus), sedangkan jendela anak `FpdfTabStrip` menggambar pill: latar aktif, border, label ter-ellipsis, tombol × (muncul saat aktif/hover), klik tengah untuk menutup, klik kanan menu, klik dua kali area kosong memaksimalkan, dan seret area kosong memindahkan jendela. Lebar pill diukur dari judul dengan batas 136–260 DIP.
2. **Toolbar ikon-pertama.** Kontrol dokumen disembunyikan total ketika belum ada dokumen, sehingga toolbar kosong hanya berisi Buka PDF dan menu. Alat menjadi satu segmented control tiga ikon (bukan tiga tombol berlabel), tombol *Sesuaikan* dilebur ke menu persentase zoom, dan field halaman digambar sebagai field membulat (background `WM_CTLCOLOREDIT` mengikuti warna field).
3. **Sidebar.** Field pencarian beserta ikon digambar pemilik panel (bukan jendela induk) agar tidak tertutup z-order; chip filter `Aa`/`Kata utuh` dibuat owner-draw dengan status terpilih beraksen; kartu hasil memakai badge halaman dan cuplikan yang dipotong terukur (`TruncateToHeight`) supaya tidak ada baris terpotong setengah.
4. **Canvas.** Warna latar, border halaman, dan bayangan satu tingkat dari token yang sama. Scrollbar disembunyikan otomatis bila isi tidak melebihi viewport.
5. **Status bar.** Halaman di kiri, hint alat di tengah, zoom di kanan; notifikasi menjadi toast mengambang, bukan menimpa teks status.
6. **Empty state.** Ikon dokumen digambar vektor di dalam tile aksen lembut, judul 20 px semibold, subjudul, dua tombol (utama/sekunder), dan hint `Ctrl + O`.

## Perbaikan perilaku yang ikut masuk

- `Ctrl+Tab` / `Ctrl+Shift+Tab` berpindah tab (sebelumnya tidak ada karena kontrol tab tidak lagi fokusabel).
- Hover dilacak lewat timer 100 ms saat jendela aktif (`UpdateHoverFromCursor`), sehingga tetap bekerja meski subclass tooltip menelan `WM_MOUSEMOVE` pada kontrol.
- Label zoom kembali ke `100%` saat dokumen ditutup.
- `Ctrl+0` (sesuaikan halaman) dan preset zoom kini berada dalam satu menu pada tombol persentase.

## Bukti yang dikumpulkan

- `cmake --build build` (Ninja, GCC MinGW-w64 16.2.0, Release) tanpa error; `ctest`: `reader_core` dan `reader_integration` lulus.
- Executable terpasang `D:\Apps\PDF\Fpdf.exe` identik dengan output build (SHA-256 dibandingkan).
- Inspeksi langsung dengan `PrintWindow` dan pembacaan geometri kontrol: header 44 DIP, toolbar 52 DIP, kontrol 32 DIP, tidak ada tumpang tindih pada lebar 1380, 1100, dan 820 DIP; segmen alat dan field halaman berada di dalam kontainer.
- Tangkapan layar di `design/screens-modern/`: dokumen terang, dokumen gelap, empty state terang, empty state gelap, panel pencarian, daftar isi.
- Interaksi yang diuji langsung: buka dokumen lewat argumen command line, buka/tutup tab lewat tombol × pada pill, pindah alat, buka panel daftar isi dan pencarian, pencarian teks (144 hasil), serta ganti tema.

## Batas yang belum diverifikasi

- Belum ada pengujian pengguna nyata, multi-monitor, atau DPI 150–200%.
- Seret jendela dari area kosong header dan klik dua kali maximize belum diuji otomatis (mekanisme standar `WM_NCLBUTTONDOWN`); uji manual singkat dianjurkan.
- Tooltip dan menu popup masih memakai gaya native Windows, belum diseragamkan dengan token baru.
- Tema gelap memakai warna native untuk scrollbar dan TreeView.
