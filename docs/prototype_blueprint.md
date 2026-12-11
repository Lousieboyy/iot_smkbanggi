# REKA BENTUK PROTOTAIP FIZIKAL: SENSOR PUCK LANTAI (LUAR & DALAM)
**Projek:** Sistem Sensor Automatik Ujian Kecergasan Fizikal  
**Piawaian Asas:** Kajian SMK Banggi (Muhammad Amin bin Razak) & Standard SEGAK KPM  

---

## 1. Pandangan Luaran Sebenar (*Exterior Product Photography*)

Puck ini diletakkan mendatar di atas lantai gelanggang sukan, tepat di tengah-tengah antara tapak tangan kanan dan kiri pelajar semasa posisi **Sokong Hadapan (Plank)**:

![Pandangan Luaran Sensor Puck](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/iot_pushup_sensor_puck_exterior_1794285618410.jpg)

### Spesifikasi Reka Bentuk Luaran:
* **Dimensi Rasmi:** **3.0 cm (Lebar)** $\times$ **6.0 cm (Panjang)** $\times$ **3.2 cm (Tinggi)**.
* **Ketinggian 3.2 cm:** Memenuhi penanda aras biomekanik ujian tekan tubi SMK Banggi (dada mesti menyentuh atau berada pada paras $\le 3.2\text{ cm}$ untuk dikira sah).
* **Mata Sensor Kembar (HC-SR04 Transducers):** Menghadap tegak ke atas dengan silinder jaring besi mikro (Transmitter & Receiver).
* **Getah Pelindung (*Soft Protective Silicone Rim*):** Melindungi dada pelajar daripada terhantuk keras dan melindungi badan plastik daripada retak semasa ujian pantas.
* **Skrin OLED Digital 0.96" (Warna Biru Langit):** Memaparkan ID Stesen (`01.STN`), status masa nyata, dan jumlah ulangan (`REPS: 32`) terus di lantai.
* **Gril Buzzer & Port USB-C:** Lubang akustik untuk wisel mula/tamat 60 saat dan sambungan kuasa 5V dari power bank.
* **Pelapik Tapak Getah (*Anti-Slip Pads*):** 4 titik getah di dasar kotak untuk menghalang peranti tergelincir di lantai dewan.

---

## 2. Pandangan Dalaman Terlerai (*Exploded Internal Architecture*)

Berikut adalah susunan dalaman komponen elektronik yang disusun secara padat dalam 3 tingkat:

![Susunan Dalaman Terlerai](file:///C:/Users/User/.gemini/antigravity/brain/bd5ac7bc-ba43-4a6a-ab71-7366e0618ee9/iot_pushup_sensor_puck_exploded_1794285641243.jpg)

### Susunan Komponen Mengikut Lapisan:

1. **Penutup Atas (*Top Bezel & Gasket*):**
   * Perumah polikarbonat hitam pusam (*matte black*) dengan 2 bukaan bulat bersaiz 16 mm.
   * Gasket silikon kalis gegaran untuk memegang sensor dengan kukuh.

2. **Lapisan Sensor & Paparan (*Sensing & HUD Layer*):**
   * **Modul Ultrasonik HC-SR04:** Menghadap ke atas untuk mengukur jarak dada dalam masa nyata (kadar imbasan 30 kali sesaat).
   * **Skrin Mini OLED 0.96" (I2C SSD1306):** Menghadap ke dinding hadapan untuk rujukan pembantu ujian di lantai.

3. **Lapisan Papan Induk Pemproses (*Core Microcontroller Layer*):**
   * **Papan Mikropengawal ESP32 DevKit:** Mengandungi cip pemproses dwi-teras 240 MHz dan antena Wi-Fi terbina dalam yang menghantar skor terus ke Cloud/Web tanpa kabel.
   * **Active Buzzer (5V):** Silinder hitam piezoelektrik untuk mengeluarkan nada mula (880 Hz), amaran 3 saat terakhir, dan nada penamat.
   * **Pendawaian / Pita Reben Fleksibel:** Menyambungkan kuasa 5V, GND, pin I2C (`SDA`/`SCL`), dan pin data ultrasonik (`TRIG`/`ECHO`).

4. **Casing Tapak Bawah (*Molded Base Chassis*):**
   * Tapak kukuh dengan 4 pelapik getah cengkaman lantai.

---

## 3. Pelan Tindakan Prototaip

1. **Peringkat 1 (Prototaip Breadboard):**
   * Pasang komponen di atas Breadboard putih kit RM 60 untuk menguji kod pengaturcaraan dan ketepatan jarak sensor.
2. **Peringkat 2 (Kotak Enclosure Kekal):**
   * Masukkan komponen ke dalam kotak projek plastik kompak atau cetak 3D (*3D Print*) mengikut gambar render di atas.
