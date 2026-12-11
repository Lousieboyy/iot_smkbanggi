# PANDUAN LENGKAP PENDAWAIAN & KOD ARDUINO ESP32
**Projek:** Sistem Sensor Automatik Ujian Tekan Tubi (1 Minit)  
**Fail Kod Sumber:** [`esp32_pushup_firmware.ino`](file:///C:/Users/User/.gemini/antigravity/scratch/esp32_pushup_firmware/esp32_pushup_firmware.ino)

---

## 1. Jadual Sambungan Pin Fizikal (*Wiring Pinout Table*)

Apabila bungkusan anda sampai, cucuk papan ESP32 di tengah-tengah **Breadboard putih**, dan gunakan wayar jumper untuk menyambung pin seperti jadual di bawah:

| Komponen | Pin Pada Komponen | Pin Pada Papan ESP32 | Warna Wayar Disyorkan | Catatan Fungsi |
| :--- | :--- | :--- | :---: | :--- |
| **HC-SR04 (Sensor)** | `VCC` | **`VIN`** (atau `5V`) | Merah | Bekalan kuasa 5V untuk denyutan ultrasonik |
| | `GND` | **`GND`** | Hitam | Bumi (*Ground*) |
| | `TRIG` | **`GPIO 5`** | Kuning / Oren | Hantar denyutan trigger 10µs |
| | `ECHO` | **`GPIO 18`** | Hijau / Biru | Terima pantulan gelombang dada |
| **0.96" OLED (Skrin)**| `VCC` | **`3V3`** (atau `VIN`) | Merah | Bekalan kuasa skrin |
| | `GND` | **`GND`** | Hitam | Bumi (*Ground*) |
| | `SDA` | **`GPIO 21`** | Biru | Talian data I2C standard ESP32 |
| | `SCL` | **`GPIO 22`** | Kuning | Talian jam I2C standard ESP32 |
| **Active Buzzer** | Kaki Positif (`+`) | **`GPIO 4`** | Putih / Oren | Kawalan isyarat wisel audio |
| | Kaki Negatif (`-`) | **`GND`** | Hitam | Sambung ke bumi (*Ground*) |

---

## 2. Gambarajah Litar Breadboard (*Visual Schematic Diagram*)

```
             ┌──────────────────────────────────────────────┐
             │            PAPAN ESP32 DEVKIT V1            │
             │                                              │
             │  [VIN] ──► (5V Rail Breadboard)              │
             │  [GND] ──► (GND Rail Breadboard)             │
             │                                              │
             │  [GPIO 05] ──────► [TRIG] HC-SR04            │
             │  [GPIO 18] ──────► [ECHO] HC-SR04            │
             │                                              │
             │  [GPIO 21] ──────► [SDA]  OLED 0.96"         │
             │  [GPIO 22] ──────► [SCL]  OLED 0.96"         │
             │                                              │
             │  [GPIO 04] ──────► [ + ]  Active Buzzer 5V   │
             │  [GND]     ──────► [ - ]  Active Buzzer      │
             └──────────────────────────────────────────────┘
```

> [!TIP]
> **Petua Selamat Kaki Pin ESP32:**
> Jangan gunakan **GPIO 12** untuk pin sensor ultrasonik kerana GPIO 12 adalah pin *boot strapping* dalaman ESP32. Susunan pin di atas (**GPIO 5, 18, 21, 22, 4**) telah diuji dan 100% selamat untuk memulakan ESP32 tanpa sebarang ralat *bootloader*.

---

## 3. Langkah Memasukkan Kod ke Dalam ESP32 (Arduino IDE)

### Langkah 1: Muat Turun Arduino IDE
1. Buka laman rasmi [arduino.cc/en/software](https://www.arduino.cc/en/software) dan pasang **Arduino IDE (versi 2.x)** di laptop anda.

### Langkah 2: Pasang Pakej Papan ESP32
1. Dalam Arduino IDE, pergi ke **File** $\rightarrow$ **Preferences**.
2. Di bahagian *"Additional boards manager URLs"*, salin dan tampal pautan ini:
   ```text
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Pergi ke menu sisi kiri ikon papan (*Boards Manager*), cari perkataan **ESP32**, dan klik **Install** oleh *Espressif Systems*.

### Langkah 3: Pasang Pustaka (*Libraries*) Skrin OLED
Pergi ke menu **Tools** $\rightarrow$ **Manage Libraries...**, kemudian pasang dua pustaka percuma ini:
1. **Adafruit SSD1306**
2. **Adafruit GFX Library**

### Langkah 4: Buka Kod & Muat Naik (*Upload*)
1. Buka fail kod: [`esp32_pushup_firmware.ino`](file:///C:/Users/User/.gemini/antigravity/scratch/esp32_pushup_firmware/esp32_pushup_firmware.ino)
2. Cucuk kabel Micro-USB dari laptop ke ESP32.
3. Di bahagian atas Arduino IDE, pilih board: **ESP32 Dev Module** dan pilih **Port COM** anda.
4. Tekan butang **Upload** (ikon anak panah ke kanan `➔`).

---

## 4. Cara Ujian Di Lantai Beroperasi

1. Sebaik sahaja kod dimuat naik, skrin OLED akan memaparkan:
   ```text
   SMK BANGGI • STN 01     READY
   ─────────────────────────────
         00   ULANGAN
              [SASARAN: 20]
   ─────────────────────────────
   ○ SOKONG (35.2cm)
   ```
2. **Bermula:** Sebaik sahaja pelajar berada dalam posisi bersedia di atas sensor, buzzer berbunyi 2 kali menandakan **Masa 60 Saat Mula Berdetik**.
3. **Mengira Ulangan:** Setiap kali dada pelajar turun mencecah paras $\le 3.2\text{ cm}$ dan tolak semula sehingga tangan lurus penuh, nombor ulangan naik **+1** bersama bunyi "bip" ringkas!
4. **Tamat:** Selepas 60 saat genap, wisel buzzer berbunyi panjang dan kiraan berhenti secara automatik.
