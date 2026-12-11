# Sistem Sensor Automatik Ujian Tekan Tubi (SEGAK) - SMK Banggi

**Penyelidik:** Muhammad Amin bin Razak (SMK Banggi)  
**Platform Perkakasan:** ESP32 DevKit + Sensor Ultrasonik HC-SR04 + Paparan OLED SSD1306 0.96" + Buzzer Aktif 5V  
**Papan Pemuka Web (Live PWA):** [https://smkbanggisegak.netlify.app/](https://smkbanggisegak.netlify.app/)

---

## Gambaran Keseluruhan Projek

Projek ini ialah sistem pengira tekan tubi (*push-up*) automatik berasaskan IoT yang direka khusus untuk ujian kecergasan **SEGAK (Standard Kecergasan Fizikal Kebangsaan)** selama 1 minit di sekolah. Sistem ini menggantikan pengiraan manual yang terdedah kepada ralat manusia dengan pengesanan jarak ultrasonik masa nyata, penapisan isyarat biomekanik anti-tipu (*anti-cheat*), dan penyelarasan awan (*cloud sync*) ke papan pemuka web guru.

---

## Ciri-Ciri Utama

### 1. Enjin Perkakasan ESP32 Dwi-Teras (*Dual-Core FreeRTOS*)
- **Core 1 (Masa Nyata):** Mengimbas sensor ultrasonik HC-SR04 secara berterusan, menjalankan logik biomekanik, membunyikan maklum balas buzzer, serta mengemas kini skrin OLED pada kadar 12.5 FPS melalui I2C 400kHz.
- **Core 0 (Penyelarasan Awan Latar Belakang):** Menjalankan tugas `firebaseCloudTask` untuk menghantar telemetri (`/stations/station_1.json`) dan menerima arahan kawalan dua-arah (`START`, `RESET`, `STOP`) daripada `/stations/station_1/control.json` tanpa mengganggu kelancaran pengiraan sensor.

### 2. Penapisan Isyarat & Logik Biomekanik Anti-Tipu
- **Penapis Median 3-Sampel (`ukurJarakCm()`):** Mengambil 3 bacaan pantas bagi setiap kitaran dan memilih nilai median untuk menolak bacaan palsu akibat pantulan bunyi (*acoustic noise spike*).
- **Pengesahan Kitaran Penuh (A -> B -> C):**
  1. Atlet mesti bermula dari posisi sokong hadapan atas ($\ge 18.0\text{ cm}$).
  2. Fasa turun melepasi $14.0\text{ cm}$ mesti mengambil masa sekurang-kurangnya $150\text{ ms}$.
  3. Dada mesti kekal berada di zon sentuh ($\le 4.0\text{ cm}$) selama sekurang-kurangnya $120\text{ ms}$.
  4. Fasa tolak naik ke posisi kunci ($\ge 18.0\text{ cm}$) mesti mengambil masa sekurang-kurangnya $180\text{ ms}$.
  5. Tempoh keseluruhan satu ulangan penuh mestilah sekurang-kurangnya $700\text{ ms}$ bagi menghalang hayunan tangan laju atau pergerakan kecil daripada dikira.

### 3. Maklum Balas Audio Tunggal
- **1 Bip Tunggal (`bipUlanganSah()`):** Berbunyi sekali sahaja ($75\text{ ms}$) apabila atlet selesai menolak naik ke posisi tegak dan ulangan (+1 rep) disahkan.
- **Kiraan Undur & Penamat Lembut:** Detik undur 3.. 2.. 1.. menggunakan bip lembut ($40\text{ ms}$), diikuti wisel permulaan dua nada dan nada penamat harmoni apabila tamat 60 saat.

### 4. Papan Pemuka Web & Progressive Web App (PWA)
- **3 Mod Sambungan:** **Firebase Cloud** (SSE `EventSource` masa nyata), **USB Web Serial** (`115200` baud terus melalui Chrome/Edge), dan **Wi-Fi REST Polling** (`http://192.168.4.1/telemetry`).
- **Indikator Status & Border Biomekanik:**
  - Lencana **`CLOUD LIVE`**, **`USB LIVE`**, atau **`WI-FI LIVE`** berdasarkan sambungan aktif.
  - $\le 4.0\text{ cm}$: Border Oren (`DADA SENTUH • SAH`)
  - $4.1\text{ cm} - 17.9\text{ cm}$: Border Amber (`FASA TOLAK / TURUN`)
  - $18.0\text{ cm} - 38.0\text{ cm}$: Border Biru Sian (`SOKONG HADAPAN • SEDIA`)
  - $> 38.0\text{ cm}$: Border Neutral (`MENUNGGU ATLET`)
- **Sokongan PWA & Dwi-Bahasa:** Menyokong Bahasa Melayu dan Bahasa Inggeris, mod gelap/cerah, eksport rekod CSV, serta boleh dipasang sebagai aplikasi di telefon pintar dan komputer.

---

## Pemetaan Pin Perkakasan (Hardware Pinout)

| Komponen | Pin Komponen | Pin ESP32 | Catatan |
| :--- | :--- | :--- | :--- |
| **HC-SR04 Ultrasonic** | `TRIG` | `GPIO 5` | Isyarat picu ultrasonik |
| **HC-SR04 Ultrasonic** | `ECHO` | `GPIO 18` | Bacaan pantulan gema |
| **OLED SSD1306 (0.96")** | `SDA` | `GPIO 21` | I2C Data (400kHz) |
| **OLED SSD1306 (0.96")** | `SCL` | `GPIO 22` | I2C Clock (400kHz) |
| **Active Buzzer 5V** | `+` (Positif) | `GPIO 4` | Output audio maklum balas |
| **Butang Reset Fizikal** | `BOOT` | `GPIO 0` | Kawalan manual Mula / Reset |
| **Kuasa Mudah Alih** | `Bateri 18650 + TP4056 + Booster 5V` | `5V / VIN` & `GND` | Bekalan kuasa tanpa kabel |

---

## Struktur Repositori & Senarai Lengkap Fail

### `firmware/`
| Nama Fail | Tujuan & Fungsi |
| :--- | :--- |
| `firmware/esp32_pushup_firmware/esp32_pushup_firmware.ino` | Kod sumber firmware C++ penuh untuk ESP32 (pembacaan HC-SR04, penapis median, anti-cheat biomekanik, paparan OLED, kawalan buzzer, pelayan web tempatan, Web Serial, dan penyelarasan Firebase Cloud dwi-teras). |

### `web/` (Pakej Deployment Netlify & PWA)
| Nama Fail | Tujuan & Fungsi |
| :--- | :--- |
| `web/index.html` | Halaman utama papan pemuka web yang dihoskan di Netlify (`smkbanggisegak.netlify.app`). |
| `web/dashboard.html` | Salinan sepadan papan pemuka web interaktif untuk ujian 60 saat, rekod pelajar, dan eksport CSV. |
| `web/manifest.json` | Fail konfigurasi Progressive Web App (PWA) untuk membolehkan pemasangan aplikasi ke skrin utama telefon pintar dan desktop. |
| `web/sw.js` | Skrip Service Worker untuk sokongan cache luar talian (*offline caching*) dan keupayaan PWA. |
| `web/icon.svg` | Ikon vektor rasmi aplikasi PWA SMK Banggi SEGAK. |
| `web/_redirects` | Tetapan penghalaan (*routing*) pelayan statik untuk Netlify. |

### `docs/` (Dokumentasi & Panduan Teknikal)
| Nama Fail | Tujuan & Fungsi |
| :--- | :--- |
| `docs/prototype_blueprint.md` | Pelan induk seni bina prototaip sistem pengira tekan tubi IoT. |
| `docs/wiring_and_firmware_guide.md` | Panduan lengkap penyambungan wayar komponen dan langkah muat naik firmware ke ESP32. |
| `docs/enclosure_3d_design_guide.md` | Spesifikasi dimensi perumah 3D mudah alih (120mm x 80mm x 32mm), susunan lapisan komponen, serta skematik kuasa bateri 18650 dan pengecas TP4056 USB-C. |
| `docs/project_summary.md` | Dokumen ringkasan semua kerja pembangunan dan senarai fail projek. |

### `hardware_visuals/` (Visualisasi Interaktif, Gambar Rajah & Render CAD)
| Nama Fail | Tujuan & Fungsi |
| :--- | :--- |
| `hardware_visuals/breadboard_layout.html` | Rajah susun atur breadboard dan sambungan pin interaktif berasaskan HTML. |
| `hardware_visuals/iot_puck_3d_design.html` | Paparan model 3D interaktif perumah sensor puck untuk semakan reka bentuk. |
| `hardware_visuals/annotated_fix_guide.png` | Gambar rajah beranotasi untuk panduan pembaikan pendawaian perkakasan. |
| `hardware_visuals/crop_power_pins.png` | Rujukan visual kedudukan pin kuasa pada papan ESP32. |
| `hardware_visuals/photo_desk_perspective.png` | Perspektif rujukan pemasangan prototaip di atas meja kerja. |
| `hardware_visuals/dashboard_preview_inspo.png` | Visualisasi konsep reka bentuk antara muka papan pemuka web. |
| `hardware_visuals/pushup_sensor_puck_cad_render_1795318610629.jpg` | Render CAD 3D bagi reka bentuk perumah sensor puck. |
| `hardware_visuals/iot_pushup_sensor_puck_exterior_1794285618410.jpg` | Visualisasi rupa luaran prototaip perumah sensor puck. |
| `hardware_visuals/iot_pushup_sensor_puck_exploded_1794285641243.jpg` | Visualisasi ceraian komponen dalaman (*exploded view*) perumah sensor puck. |

### `scripts/` (Utiliti Diagnostik)
| Nama Fail | Tujuan & Fungsi |
| :--- | :--- |
| `scripts/read_serial.ps1` | Skrip PowerShell untuk membaca output log serial daripada ESP32 bagi tujuan semakan sambungan. |
| `scripts/read_serial_live.ps1` | Skrip PowerShell untuk memantau data telemetri JSON daripada ESP32 secara langsung (*live*). |

---

## Panduan Pemasangan & Penggunaan

### 1. Memuat Naik Firmware ke ESP32
1. Buka fail `firmware/esp32_pushup_firmware/esp32_pushup_firmware.ino` menggunakan **Arduino IDE**.
2. Pastikan pustaka (*library*) `Adafruit GFX` dan `Adafruit SSD1306` telah dipasang.
3. Kemas kini pemalar `WIFI_SSID`, `WIFI_PASSWORD`, dan `FIREBASE_HOST` mengikut rangkaian sekolah atau rumah anda.
4. Pilih papan **ESP32 Dev Module** dan port COM yang betul, kemudian klik **Upload**.

### 2. Mengemas Kini Papan Pemuka Web di Netlify
1. Log masuk ke [Netlify](https://app.netlify.com/) dan buka projek laman web anda.
2. Pergi ke tab **Deploys**.
3. Tarik dan lepas (*drag-and-drop*) keseluruhan kandungan folder `web/` ke ruangan muat naik Netlify.

---

**Nota Keselamatan:** Sebelum menggunakan kod firmware di persekitaran awam, pastikan kelayakan Wi-Fi (`WIFI_SSID` dan `WIFI_PASSWORD`) serta peraturan keselamatan (*Security Rules*) Firebase Realtime Database anda ditetapkan mengikut keperluan keselamatan rangkaian masing-masing.
