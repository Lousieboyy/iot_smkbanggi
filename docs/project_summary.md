# Ringkasan Projek: Sistem Sensor Automatik Ujian Tekan Tubi (SMK Banggi)

Dokumen ini menyenaraikan semua kerja yang telah disiapkan sepanjang pembangunan projek **Sistem Sensor Automatik Ujian Tekan Tubi (SEGAK)** beserta pautan ke semua fail perkakasan, web, reka bentuk 3D, dan skrip diagnostik.

---

## 1. Firmware Perkakasan ESP32 (IoT Sensor Puck)

- **Fail Utama:** [esp32_pushup_firmware.ino](file:///C:/Users/User/.gemini/antigravity/scratch/esp32_pushup_firmware/esp32_pushup_firmware.ino)

### Kerja Yang Telah Dilaksanakan
- **Integrasi Sensor & Paparan:** Pemetaan pin ESP32 untuk sensor ultrasonik HC-SR04 (`GPIO 5` & `GPIO 18`), skrin OLED SSD1306 I2C 400kHz (`GPIO 21` & `GPIO 22`), buzzer aktif (`GPIO 4`), dan butang reset fizikal (`GPIO 0`).
- **Penapisan & Logik Biomekanik:**
  - Penapis median 3-sampel (`ukurJarakCm()`) untuk menolak hingar (*noise spike*).
  - Syarat biomekanik anti-pergerakan palsu (*anti-false repetition*): mula dari posisi atas ($\ge 18.0\text{ cm}$), turun minimum $150\text{ ms}$, tahan zon dada $\le 4.0\text{ cm}$ minimum $120\text{ ms}$, tolak naik minimum $180\text{ ms}$, dan tempoh satu ulangan penuh minimum $700\text{ ms}$.
- **Audio Buzzer Kemas:**
  - **1 bip tunggal** (`bipUlanganSah()`) apabila 1 ulangan sah lengkap (tiada lagi dwi-bip turun dan naik).
  - Detik undur lembut (`bipDetikUndur()`), wisel mula (`bipWiselMula()`), dan nada penamat dua tona (`bipWiselTamat()`).
- **Enjin Dwi-Teras (*Dual-Core FreeRTOS*):**
  - **Core 1:** Mengendalikan pembacaan sensor masa nyata dan kemas kini OLED (12.5 FPS).
  - **Core 0 (`firebaseCloudTask`):** Menguruskan penyelarasan Firebase Realtime Database (`/stations/station_1.json` dan `control.json`) dengan pembaikan `uint64_t` (`strtoull`) untuk cap masa arahan web.
- **Rangkaian & Kawalan:** Sokongan dwi-mod Wi-Fi (`WIFI_AP_STA` untuk `RumahDT_2.4GHz` Saluran 1-13 dan SoftAP `SMKBanggi_PushUp_01`), pelayan web tempatan Port 80 (`/`, `/telemetry`, `/start`, `/reset`, `/stop`), serta USB Web Serial (`115200` baud).

---

## 2. Papan Pemuka Web & Aplikasi PWA (Netlify)

- **Fail Sumber Utama:** [dashboard.html](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/dashboard.html)
- **Folder Deployment Netlify:** [deploy_netlify](file:///C:/Users/User/.gemini/antigravity/scratch/deploy_netlify)
  - [index.html](file:///C:/Users/User/.gemini/antigravity/scratch/deploy_netlify/index.html)
  - [dashboard.html](file:///C:/Users/User/.gemini/antigravity/scratch/deploy_netlify/dashboard.html)
  - [manifest.json](file:///C:/Users/User/.gemini/antigravity/scratch/deploy_netlify/manifest.json)
  - [sw.js](file:///C:/Users/User/.gemini/antigravity/scratch/deploy_netlify/sw.js)
  - [icon.svg](file:///C:/Users/User/.gemini/antigravity/scratch/deploy_netlify/icon.svg)
  - [_redirects](file:///C:/Users/User/.gemini/antigravity/scratch/deploy_netlify/_redirects)

### Kerja Yang Telah Dilaksanakan
- **Antara Muka & Sambungan:** Sokongan dwi-bahasa (BM/EN), mod gelap/cerah (*Dark/Light Mode*), sambungan terus **Firebase Cloud** (SSE `EventSource`), **USB Web Serial**, dan **Wi-Fi REST Polling**.
- **Versi Live Tanpa Data Dummy:** Pembuangan simulasi ulangan rawak (`sessionEngine.simId`), pembersihan rekod lama dan PB tiruan kepada `--`, serta penukaran Stesen 02 hingga 05 ke mod `STANDBY`.
- **Status & Border Biomekanik Tepat:** Lencana **`CLOUD LIVE`** apabila Firebase aktif, dan warna border dinamik mengikut ketinggian atlet:
  - $\le 4.0\text{ cm}$: Oren (`DADA SENTUH • SAH`)
  - $4.1\text{ cm} - 17.9\text{ cm}$: Amber (`FASA TOLAK / TURUN`)
  - $18.0\text{ cm} - 38.0\text{ cm}$: Biru Sian (`SOKONG HADAPAN • SEDIA`)
  - $> 38.0\text{ cm}$: Neutral (`MENUNGGU ATLET`)
- **Penyelarasan Pemasa & Audio:** Pemasa web diselaraskan secara lancar dengan jam perkakasan ESP32 tanpa melompat, serta nada audio penamat yang lembut.
- **Sokongan PWA:** Boleh dipasang sebagai aplikasi di telefon pintar dan desktop daripada laman [https://smkbanggisegak.netlify.app/](https://smkbanggisegak.netlify.app/).

---

## 3. Reka Bentuk Perkakasan, Pendawaian & Perumah 3D (*Hardware & 3D Enclosure*)

### Dokumentasi & Panduan
- [prototype_blueprint.md](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/prototype_blueprint.md) — Pelan induk prototaip sistem pengira tekan tubi IoT.
- [wiring_and_firmware_guide.md](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/wiring_and_firmware_guide.md) — Panduan pendawaian perkakasan dan persediaan firmware.
- [enclosure_3d_design_guide.md](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/enclosure_3d_design_guide.md) — Spesifikasi perumah 3D mudah alih (120mm x 80mm x 32mm) serta skematik sambungan bateri 18650 dan pengecas TP4056 USB-C.

### Visualisasi Interaktif & Gambar Rajah
- [breadboard_layout.html](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/breadboard_layout.html) — Rajah susun atur breadboard interaktif.
- [iot_puck_3d_design.html](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/iot_puck_3d_design.html) — Paparan 3D interaktif perumah sensor puck.
- [annotated_fix_guide.png](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/annotated_fix_guide.png) — Panduan visual pembaikan pendawaian.
- [crop_power_pins.png](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/crop_power_pins.png) — Rujukan pin kuasa ESP32.
- [photo_desk_perspective.png](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/photo_desk_perspective.png) — Perspektif pemasangan perkakasan atas meja.
- [dashboard_preview_inspo.png](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/dashboard_preview_inspo.png) — Visualisasi konsep reka bentuk papan pemuka.
- [pushup_sensor_puck_cad_render_1795318610629.jpg](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/pushup_sensor_puck_cad_render_1795318610629.jpg) — Render CAD perumah sensor puck.
- [iot_pushup_sensor_puck_exterior_1794285618410.jpg](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/iot_pushup_sensor_puck_exterior_1794285618410.jpg) — Visualisasi luaran prototaip puck.
- [iot_pushup_sensor_puck_exploded_1794285641243.jpg](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/iot_pushup_sensor_puck_exploded_1794285641243.jpg) — Visualisasi susunan komponen dalaman (*exploded view*).

---

## 4. Skrip Diagnostik & Utiliti Serial

- [read_serial.ps1](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/read_serial.ps1) — Skrip PowerShell untuk membaca log serial daripada ESP32.
- [read_serial_live.ps1](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/read_serial_live.ps1) — Skrip PowerShell untuk memantau data telemetri serial secara langsung (*live*).
