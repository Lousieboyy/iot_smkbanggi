# Pelan Reka Bentuk 3D & Spesifikasi Perumah Puck Sensor IoT (Tekan Tubi)

> [!NOTE]
> Dokumen ini memperincikan spesifikasi pembuatan fizikal perumah (*enclosure*) mudah alih untuk unit Puck Sensor Tekan Tubi SMK Banggi. Reka bentuk ini mengintegrasikan paparan OLED dan sensor ultrasonik yang menghadap tepat ke atas (*upward-facing*), bersama sistem kuasa bateri boleh cas semula 18650 Li-ion dan modul pengecas USB-C.

---

## 1. Visualisasi Render 3D CAD (Prototaip Fizikal)

Berikut adalah pandangan isometrik render produk perumah puck dengan keratan teknikal (*cutaway*) yang memaparkan komponen dalaman:

![Render 3D CAD Perumah Puck Sensor Tekan Tubi](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/pushup_sensor_puck_cad_render_1795318610629.jpg)

Anda juga boleh mencuba model interaktif 3D (putar 360°, zum, dan laras keratan tercerai / *exploded view*) di sini:
[Buka Model 3D Interaktif (iot_puck_3d_design.html)](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/iot_puck_3d_design.html)

---

## 2. Susunan Lapisan Komponen (Layer Stackup)

Reka bentuk perumah ini dibina secara berlapis (*modular vertical stacking*) untuk memudahkan pemasangan dan penyelenggaraan bateri:

```
+-------------------------------------------------------------------+
|  LAPISAN 4: PENUTUP ATAS (TOP ENCLOSURE SHELL)                    |
|  - Tetingkap Bezel Skrin OLED (Menghadap Ke Atas)                 |
|  - 2x Gelang Pemegang Transduser Ultrasonik (Menghadap Ke Atas)   |
|  - Jeriji Lubang Resonans Audio Buzzer (Sound Port)               |
+-------------------------------------------------------------------+
                               |
+-------------------------------------------------------------------+
|  LAPISAN 3: SENSOR & PAPARAN HUD KE ATAS                          |
|  - Modul OLED SSD1306 0.96" I2C (Sudut Paparan Optimum)           |
|  - Modul Ultrasonik HC-SR04 (Trig: Pin D5, Echo: Pin D18)         |
+-------------------------------------------------------------------+
                               |
+-------------------------------------------------------------------+
|  LAPISAN 2: MIKROPENGAWAL & PENGGERA AUDIO                        |
|  - ESP32 DevKitC 38-Pin (Pemasangan Mendatar / Low Profile)       |
|  - 5V Active Buzzer (Pin D4) dalam Ruang Kedap Bunyi              |
+-------------------------------------------------------------------+
                               |
+-------------------------------------------------------------------+
|  LAPISAN 1: SUB-SISTEM BEKALAN KUASA BATERI                       |
|  - 1x Sel Bateri 18650 Li-ion (3.7V 2600mAh - 3000mAh)           |
|  - Modul Pengecas TP4056 dengan Port Sisi USB-C                   |
|  - Modul Booster Voltan 5V DC-DC (MT3608 / Step-Up Mini)          |
|  - Suis Togol Kuasa Sisi (SPDT Slide Switch)                     |
+-------------------------------------------------------------------+
                               |
+-------------------------------------------------------------------+
|  LAPISAN 0: TAPAK PERUMAH (BASEPLATE)                             |
|  - 4x Tiang Skru Tembaga M3 x 6mm                                 |
|  - Pelapik Getah Silikon / Span EVA Anti-Gelincir                 |
+-------------------------------------------------------------------+
```

---

## 3. Ergonomik Paparan Menghadap Ke Atas (Upward HUD)

1. **Jarak Penglihatan Atlet di Lantai:**
   - Semasa melakukan tekan tubi, kepala dan mata atlet menghadap ke lantai.
   - Dengan meletakkan paparan OLED 0.96" rata menghadap ke atas di bahagian atas puck, atlet boleh melihat nombor ulangan semasa dan kiraan detik masa tanpa perlu mendongakkan leher atau menoleh ke tepi.
2. **Orientasi Sensor Ultrasonik:**
   - Kedua-dua silinder pemancar (*Trig*) dan penerima (*Echo*) HC-SR04 dipasang tegak ke atas bersebelahan paparan.
   - Apabila dada atlet turun mendekati lantai sehingga paras &le; 4.0 cm, sensor mengesan pantulan ultrasonik tepat pada bahagian sternum dada atlet.

---

## 4. Dimensi Fizikal & Parameter Cetakan 3D (3D Print Specs)

| Parameter | Ukuran / Nilai | Catatan Kejuruteraan |
| :--- | :--- | :--- |
| **Panjang (Length)** | 120.0 mm | Memberikan kestabilan lantai tanpa mudah terbalik |
| **Lebar (Width)** | 80.0 mm | Memuatkan sel 18650 (65mm) dan papan litar USB-C |
| **Tinggi (Height)** | 32.0 mm | Profil rendah agar tidak menyekat pergerakan tekan tubi |
| **Ketebalan Dinding** | 2.0 mm | 4 perimeter luar untuk kekuatan hentakan lantai |
| **Bahan Filamen** | PETG / Tough PLA | Tahan lasak dan tidak mudah rapuh |
| **Kepadatan Infill** | 25% Gyroid | Agihan kekuatan mekanikal pelbagai arah |
| **Berat Bersih (Siap Bateri)** | &plusmn; 145 gram | Pusat graviti rendah (*low center of gravity*) |

---

## 5. Skematik Sambungan Kuasa Bateri 18650

Untuk membolehkan puck beroperasi tanpa kabel di padang atau dewan sekolah:

```
[Port USB-C] (5V Input dari pengecas telefon)
      |
      v
+-------------+         B+          +-------------------------+
|   TP4056    | ------------------> |  Sel Bateri 18650       |
|  Pengecas   | <------------------ |  3.7V Li-ion (2600mAh)  |
+-------------+         B-          +-------------------------+
    |     |
 OUT+    OUT-
    |     |
 [Suis]   |
    |     |
    v     v
+-------------+
|   Booster   | (Step-Up Voltan)
|   5V DC     |
+-------------+
    |     |
   VOUT+ VOUT-
   (5V)  (GND)
    |     |
    +-----+-------------------+-------------------+-------------------+
    |     |                   |                   |                   |
    v     v                   v                   v                   v
+-------------+         +-------------+     +-------------+     +-------------+
|    ESP32    |         |   HC-SR04   |     | OLED 0.96"  |     | 5V Buzzer   |
| (Pin 5V/GND)|         |  (VCC/GND)  |     |  (VCC/GND)  |     | (+ / Pin D4)|
+-------------+         +-------------+     +-------------+     +-------------+
```

### Petua Sambungan Perkakasan:
- **Ketahanan Bateri:** Penggunaan kuasa purata sistem (ESP32 + HC-SR04 + OLED + Buzzer) adalah kira-kira 180mA hingga 220mA semasa aktif. Dengan sel 18650 berkapasiti 2600mAh, satu unit puck boleh beroperasi selama **10 hingga 12 jam berterusan** dengan satu kali cas.
- **Port USB-C Sisi:** Guru atau pembantu makmal boleh mengecas peranti menggunakan pengecas telefon pintar standard. Lampu LED merah pada TP4056 menandakan bateri sedang dicas, dan LED biru bertukar apabila bateri penuh.
