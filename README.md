# 🏎️ Line Follower Robot — Demi UAS Sinsis · TED 2026

> Robot **line follower** yang dirancang, di-*solder*, di-*etching*, dan diprogram sendiri oleh tim **Demi UAS Sinsis** (S1 Teknik Elektro, Universitas Diponegoro) untuk lomba **National Line Follower Competition — Tech Enthusiast Day (TED) 2026**, Sekolah Vokasi UGM.

Repository ini adalah **dokumentasi perjalanan tim** kami: mulai dari riset komponen, desain 3D robot & PCB, proses *etching* PCB, *troubleshooting* perangkat keras, hingga hari H lomba.

![Robot Line Follower TED 2026](images/pembuatan/11-robot-jadi.jpg)

---

## 🏁 Tentang Lomba

| | |
|---|---|
| **Kompetisi** | National Line Follower Competition — Tech Enthusiast Day (TED) 2026 |
| **Penyelenggara** | Sekolah Vokasi, Universitas Gadjah Mada (UGM) |
| **Tanggal** | 28 November 2026 |
| **Tim** | Demi UAS Sinsis — S1 Teknik Elektro, Universitas Diponegoro |
| **Regulasi robot** | Maks 20 × 20 × 10 cm · maks 3 kg · baterai ≤ 12 V (± 1,5 V) |
| **Lintasan** | Garis + *obstacle*, percabangan, *checkpoint* (CP1–CP4), *time reduction*, dan area *inverse line* (garis putih di atas blok hitam) |

## 👥 Tim & Peran

| Nama | Kontribusi |
|---|---|
| **Dumadio Digdaya** | Desain 3D robot, *programming* utama robot, sebagian proses *soldering* |
| **Immanuel Freby** | Desain PCB atas, riset & pengadaan komponen, sebagian proses *soldering* |
| **Faiz Ramadhan** | Desain PCB bawah, riset & pengadaan komponen, sebagian proses *soldering* |

Satu modul, satu penanggung jawab. Perubahan pada modul orang lain dilakukan lewat diskusi/issue, bukan edit langsung.

---

## 🛠️ Perjalanan Pembuatan Robot

Dari riset komponen sampai robot jadi, inilah prosesnya.

### 1. Riset & Desain

<table>
<tr>
<td width="50%"><img src="images/pembuatan/01-riset-komponen.jpg" alt="Riset komponen" /><br/><sub><b>Riset komponen</b> — memilih MCU, sensor, driver, dan komponen pendukung.</sub></td>
<td width="50%"><img src="images/pembuatan/02-design-pcb.jpg" alt="Desain PCB" /><br/><sub><b>Desain PCB</b> — skematik & layout board di EasyEDA Pro.</sub></td>
</tr>
<tr>
<td><img src="images/pembuatan/03-design-robot-pcb.jpg" alt="Desain robot dan PCB" /><br/><sub><b>Desain robot & PCB</b> — integrasi mekanik dengan board.</sub></td>
<td><img src="images/pembuatan/04-design-final.jpg" alt="Desain final" /><br/><sub><b>Desain final</b> — revisi terakhir sebelum fabrikasi.</sub></td>
</tr>
</table>

### 2. Fabrikasi PCB & Perakitan

<table>
<tr>
<td width="50%"><img src="images/pembuatan/05-hasil-etching-pcb.jpg" alt="Hasil etching PCB" /><br/><sub><b>Hasil etching PCB</b> — proses fabrikasi board secara mandiri.</sub></td>
<td width="50%"><img src="images/pembuatan/06-perapihan-pcb.jpg" alt="Merapikan PCB" /><br/><sub><b>Merapikan PCB</b> — pengeboran, pembersihan, dan pengecekan jalur.</sub></td>
</tr>
<tr>
<td><img src="images/pembuatan/07-hardware-test.jpg" alt="Hardware test" /><br/><sub><b>Final hardware test</b> — memastikan tiap subsistem berfungsi sebelum assembly.</sub></td>
<td><img src="images/pembuatan/10-assembly.jpg" alt="Assembly" /><br/><sub><b>Assembly</b> — menyatukan board, sensor, motor, dan mekanik.</sub></td>
</tr>
</table>

### 3. Programming & Troubleshooting

<table>
<tr>
<td width="50%"><img src="images/pembuatan/09-programming.jpg" alt="Programming robot" /><br/><sub><b>Programming</b> — firmware STM32CubeIDE: sensor, PID, motor, UI OLED.</sub></td>
<td width="50%"><img src="images/pembuatan/08-troubleshoot-driver.jpg" alt="Troubleshoot motor driver" /><br/><sub><b>Troubleshoot motor driver</b> — board driver ZK-5AD sempat rusak dan diganti.</sub></td>
</tr>
</table>

### 4. Robot & Tim

<table>
<tr>
<td width="50%"><img src="images/pembuatan/11-robot-jadi.jpg" alt="Foto robot" /><br/><sub><b>Robot Line Follower</b> — siap bertanding.</sub></td>
<td width="50%"><img src="images/pembuatan/12-tim.jpg" alt="Tim Demi UAS Sinsis" /><br/><sub><b>Tim Demi UAS Sinsis</b>.</sub></td>
</tr>
</table>

---

## 🔩 Desain 3D (Model STL)

Seluruh bodi robot dirancang 3D oleh **Dumadio Digdaya** lalu dicetak sebagai komponen-komponen terpisah. GitHub dapat menampilkan file `.stl` secara **interaktif (3D viewer)** — cukup klik tautan di bawah untuk **memutar, menggeser, dan men-zoom** model langsung di browser tanpa aplikasi tambahan.

👉 **[Lihat model 3D robot secara interaktif](3d/line-follower-ted2026.stl)** — *klik, lalu putar model dengan klik-drag.*

### Komponen 3D

| Komponen | File | Jumlah |
|---|---|---|
| Base 1 | [base-1.stl](3d/parts/base-1.stl) | 1× |
| Base 2 | [base-2.stl](3d/parts/base-2.stl) | 1× |
| Base 3 | [base-3.stl](3d/parts/base-3.stl) | 1× |
| Body atas (kanan) | [body-atas-kanan.stl](3d/parts/body-atas-kanan.stl) | 1× |
| Body atas (kiri) | [body-atas-kiri.stl](3d/parts/body-atas-kiri.stl) | 1× |
| Connector ke chasis | [connector-chassis.stl](3d/parts/connector-chassis.stl) | 2× |
| Cover baterai | [cover-baterai.stl](3d/parts/cover-baterai.stl) | 1× |
| Display OLED | [display-oled.stl](3d/parts/display-oled.stl) | 1× |
| Penyangga OLED | [penyangga-oled.stl](3d/parts/penyangga-oled.stl) | 2× |
| Tiang oren | [tiang-oren.stl](3d/parts/tiang-oren.stl) | 2× |
| **Assembly lengkap** | **[line-follower-ted2026.stl](3d/line-follower-ted2026.stl)** | — |

> 💡 **Tips:** file `.stl` di GitHub bisa diputar (klik-drag), digeser (klik-kanan-drag), dan di-zoom (scroll). Batas ukuran berkas yang bisa ditampilkan GitHub adalah **10 MB** (semua model di repo ini jauh di bawahnya).

---

## 🏆 Hari H Lomba (28 November 2026)

Hari pelaksanaan lomba di Sekolah Vokasi UGM, persiapan *paddock*, *practice run*, dan babak pertandingan.

<table>
<tr>
<td width="33%"><img src="images/harih/harih-06-20261128-085042.jpg" alt="Persiapan hari H" /><br/><sub>Persiapan & setup di lokasi lomba.</sub></td>
<td width="33%"><img src="images/harih/harih-07-20261128-160151.jpg" alt="Sesi lomba" /><br/><sub>Sesi pertandingan berlangsung.</sub></td>
<td width="33%"><img src="images/harih/harih-43-Salinan-IMG-2925.jpg" alt="Suasana lomba" /><br/><sub>Suasana kompetisi.</sub></td>
</tr>
<tr>
<td><img src="images/harih/harih-21-IMG-0595.jpg" alt="Arena lomba" /><br/><sub>Arena lintasan.</sub></td>
<td><img src="images/harih/harih-22-IMG-6705.jpg" alt="Menunggu ronde selanjutnya" /><br/><sub>Menunggu ronde bermain.</sub></td>
<td><img src="images/harih/harih-32-IMG-6745.jpg" alt="Tim di hari H" /><br/><sub>Momen tim di hari H.</sub></td>
</tr>
</table>

> 📸 **Galeri lengkap hari H** (49 foto) tersedia di folder Google Drive tim, tautan di bagian [Galeri & Tautan](#-galeri--tautan).

## 📊 Hasil

Kami **belum berhasil meraih kemenangan** di TED 2026, namun seluruh proses, mulai dari riset, fabrikasi PCB, *troubleshooting* perangkat keras, sampai integrasi firmware menjadi pengalaman belajar yang sangat berharga bagi tim, khususnya dalam kerja sama tim, manajemen waktu, dan penyelesaian masalah nyata pada sistem *embedded*.

---

## ⚙️ Dokumentasi Teknis

Detail perangkat keras (pinout, arsitektur daya, aturan PCB), firmware, aturan git, serta milestone pengembangan dipindahkan ke dokumen terpisah:

| Dokumen | Isi |
|---|---|
| [Technical Documentation](Documentation/TECHNICAL.md) | Hardware ringkas, wiring, status modul, milestone, build & flash |
| [PROJECT.md](Documentation/PROJECT.md) | Kontrak antarmuka & aturan tim |
| [Hardware/README.md](Documentation/Hardware/README.md) | Wiring & referensi hardware |
| [Hardware/LOG_SENSOR.md](Documentation/Hardware/LOG_SENSOR.md) | Log pengukuran sensor 16CH |
| [Master Blueprint](dokumentasi_master_robot_line_follower_ted_2026.md) | Dokumentasi teknis lengkap (BOM, pinout, skematik blok) |

## 💰 Pengeluaran Tim

Rincian biaya komponen dan keperluan lomba: [Documentation/PENGELUARAN.md](Documentation/PENGELUARAN.md)

**Spreadsheet (sumber langsung):** [Spreadsheet Pengeluaran Tim](https://docs.google.com/spreadsheets/d/1Bc5xmf8NtnKksMi5kN_OPVmL0QCR8QF7Jzz_UHVTNKU/edit?usp=sharing)

---

## 🔗 Galeri & Tautan

| Album | Tautan |
|---|---|
| 📷 Foto Dokumentasi Pembuatan Robot | [Google Drive](https://drive.google.com/drive/folders/1_nS33PYO0scsraXz1h3xQT-tlxPefEFO?usp=sharing) |
| 📷 Hari H Lomba | [Google Drive](https://drive.google.com/drive/folders/1ONPoF-hn-YihbEMSqYPLSZAD9R9QYNm8?usp=drive_link) |
| 💰 Spreadsheet Pengeluaran Tim | [Google Sheets](https://docs.google.com/spreadsheets/d/1Bc5xmf8NtnKksMi5kN_OPVmL0QCR8QF7Jzz_UHVTNKU/edit?usp=sharing) |

---

*Dokumentasi ini dibuat untuk keperluan portofolio tim. Foto-foto tersimpan di folder [`images/`](images/) dan telah dikompres untuk web.*
