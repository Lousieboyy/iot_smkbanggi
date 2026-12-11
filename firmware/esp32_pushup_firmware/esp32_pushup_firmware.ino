/*
 * =========================================================================================
 * PROJEK: SISTEM SENSOR AUTOMATIK UJIAN TEKAN TUBI (1 MINIT)
 * PENYELIDIK: Muhammad Amin bin Razak (SMK Banggi)
 * PLATFORM: ESP32 DevKit (30-Pin / 38-Pin)
 * SENSOR: HC-SR04 Ultrasonic Distance Sensor
 * PAPARAN: 0.96" I2C OLED Display (SSD1306 128x64)
 * AUDIO: 5V Active Buzzer (Dwi-Maklum Balas, Anti-Spam Error & 3s Countdown)
 * KESELAMATAN: Anti-Cheat Human Biomechanics Rate Limiting (< 650ms Spam Reject)
 * INTEGRASI: Wi-Fi + Local REST Server + Firebase Realtime Database
 * =========================================================================================
 */

#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <esp_wifi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// =========================================================================================
// 1. KONFIGURASI WI-FI & FIREBASE (SMK BANGGI CLOUD)
// =========================================================================================
// Rangkaian Wi-Fi 2.4GHz Rumah (ESP32 menyokong gelombang 2.4GHz)
const char* WIFI_SSID     = "RumahDT_2.4GHz";
const char* WIFI_PASSWORD = "User2205*";

// URL Firebase Realtime Database Rasmi
const char* FIREBASE_HOST = "https://smkbanggisegak-default-rtdb.asia-southeast1.firebasedatabase.app";
const char* FIREBASE_AUTH = "";

const String STATION_ID   = "station_1";

// Web Server Tempatan (Port 80) untuk Sambungan Terus Web Dashboard Guru Tanpa Cloud
WebServer server(80);

// =========================================================================================
// 2. PENETAPAN PIN PERKAKASAN (HARDWARE PINOUT)
// =========================================================================================
#define PIN_TRIG          5    // GPIO 5  -> HC-SR04 Trig
#define PIN_ECHO          18   // GPIO 18 -> HC-SR04 Echo
#define PIN_BUZZER        4    // GPIO 4  -> Kaki Positif (+) Buzzer
#define PIN_BUTANG_RESET  0    // GPIO 0  -> Butang BOOT fizikal ESP32 untuk Reset Pantas

#define I2C_SDA           21   // GPIO 21 -> OLED SDA
#define I2C_SCL           22   // GPIO 22 -> OLED SCL

#define SCREEN_WIDTH      128
#define SCREEN_HEIGHT     64
#define OLED_RESET        -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// =========================================================================================
// 3. PARAMETER BIOMEKANIK & KESELAMATAN ANTI-TIPU (ANTI-CHEAT)
// =========================================================================================
const float JARAK_SENTUH_DADA_CM       = 4.0;   // Fasa B: Dada mencecah ketinggian <= 4.0 cm
const float JARAK_SOKONG_KUNCI_CM      = 18.0;  // Fasa A & C: Tangan lurus semula (>= 18.0 cm)
const float JARAK_MULA_TURUN_CM        = 14.0;  // Ambang permulaan fasa turun dari posisi atas
const int   TEMPOH_UJIAN_SAAT          = 60;    // Masa standard ujian SEGAK (1 Minit)

// KESELAMATAN BIOMEKANIK SEBENAR (MENOLAK PERGERAKAN KECIL / NOISE FLICKER)
const unsigned long MIN_TEMPOH_DADA_SENTUH_MS = 120; // Wajib tahan di zon sentuh dada (<= 4.0cm) minimum 120ms
const unsigned long MIN_TEMPOH_TURUN_MS       = 150; // Pergerakan turun wajib ambil masa sekurang-kurangnya 150ms
const unsigned long MIN_TEMPOH_SATU_REP_MS    = 700; // Satu kitaran penuh (turun + naik) minimum 700ms

// Status Kitaran Pergerakan (A -> B -> C = 1 Ulangan Sah)
enum FasaTekanTubi {
  FASA_A_BERSEDIA,   // Sokong Hadapan (Tangan lurus, sedia untuk turun)
  FASA_B_TURUN,      // Dada menyentuh zon pengesanan (<= 4.0 cm)
  FASA_C_NAIK        // Menolak semula ke atas
};

enum KeadaanSistem {
  MOD_READY,         // Menunggu murid mengambil posisi sedia
  MOD_COUNTDOWN,     // Kiraan undur 3... 2... 1... MULA!
  MOD_ACTIVE,        // Ujian 60 saat sedang berjalan aktif
  MOD_SUMMARY        // Memaparkan skor akhir & gred SEGAK
};

KeadaanSistem keadaanSistem = MOD_READY;
FasaTekanTubi fasaSemasa     = FASA_A_BERSEDIA;

// Pembolehubah Sesi & Telemetri
int  jumlahUlangan          = 0;
int  bakiMasa               = TEMPOH_UJIAN_SAAT;
float jarakTerkini          = 999.0;
unsigned long masaMulaUjian = 0;
unsigned long masaTamatSesi = 0;

unsigned long masaMulaTurun         = 0;
unsigned long masaSentuhDadaMula    = 0;
unsigned long masaSentuhDadaSah     = 0;
unsigned long masaUlanganSahTerkini = 0;
bool          adaMulaDariAtas       = true;
bool          amaranTerlaluLaju     = false;
unsigned long masaAmaranTerkini     = 0;

unsigned long masaSemakanSensorTerkini = 0;
unsigned long masaSyncFirebaseTerkini  = 0;
unsigned long masaPosisiSediaMula     = 0;

// Pembolehubah Kongsi Rentas Teras (Core 0 Background Cloud Sync & Core 1 Realtime Engine)
volatile int   sharedReps        = 0;
volatile float sharedDist        = 999.0;
volatile bool  sharedIsDown      = false;
volatile int   sharedTimeLeft    = TEMPOH_UJIAN_SAAT;
volatile int   sharedState       = 0; // 0: READY, 1: COUNTDOWN, 2: ACTIVE, 3: SUMMARY
volatile bool  triggerInstantPush = false;

// =========================================================================================
// 4. FUNGSI AUDIO BUZZER (1 BIP TUNGGAL SAHAJA BAGI SETIAP ULANGAN SAH)
// =========================================================================================
void bipDadaSentuh() {
  // Senyap: Permintaan pengguna untuk 1 bip sahaja bagi setiap pushup (tiada dwi-bip turun & naik)
}

void bipUlanganSah() {
  // Satu bip tunggal padu, jelas & kemas penanda 1 ulangan sah (+1 rep)
  digitalWrite(PIN_BUZZER, HIGH);
  delay(75);
  digitalWrite(PIN_BUZZER, LOW);
}

void bipAmaranCheat() {
  // Bunyi ralat 3 kali laju: "TET-TET-TET!" (Ulangan ditolak kerana terlalu laju/spam)
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(25);
    digitalWrite(PIN_BUZZER, LOW);
    delay(30);
  }
}

void bipDetikUndur() {
  // Bip pendek & lembut penanda saat kiraan undur (3, 2, 1)
  digitalWrite(PIN_BUZZER, HIGH);
  delay(40);
  digitalWrite(PIN_BUZZER, LOW);
}

void bipWiselMula() {
  // Wisel permulaan kemas (2 nada bertenaga: "TI-TIT!")
  digitalWrite(PIN_BUZZER, HIGH);
  delay(70);
  digitalWrite(PIN_BUZZER, LOW);
  delay(40);
  digitalWrite(PIN_BUZZER, HIGH);
  delay(120);
  digitalWrite(PIN_BUZZER, LOW);
}

void bipWiselTamat() {
  // Wisel penamat mesra telinga (dua nada lembut, tidak membingitkan telinga)
  digitalWrite(PIN_BUZZER, HIGH);
  delay(140);
  digitalWrite(PIN_BUZZER, LOW);
  delay(70);
  digitalWrite(PIN_BUZZER, HIGH);
  delay(220);
  digitalWrite(PIN_BUZZER, LOW);
}

// =========================================================================================
// 5. BACAAN JARAK ULTRASONIK DENGAN PENAPIS MEDIAN 3-SAMPEL (NOISE FILTERING)
// =========================================================================================
float ukurJarakTunggal() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // Had masa 18000us (~300cm maks) untuk mengelakkan loop delay berlebihan
  long tempoh = pulseIn(PIN_ECHO, HIGH, 18000);
  if (tempoh == 0) return 999.0;

  float jarak = (tempoh * 0.0343) / 2.0;
  return jarak;
}

float ukurJarakCm() {
  // Ambil 3 sampel pantas dengan jeda mikro-saat
  float s1 = ukurJarakTunggal();
  delayMicroseconds(500);
  float s2 = ukurJarakTunggal();
  delayMicroseconds(500);
  float s3 = ukurJarakTunggal();

  // Penapis Median 3-Titik (Menolak spike hingar akustik/pantulan palsu serta-merta)
  if ((s1 <= s2 && s2 <= s3) || (s3 <= s2 && s2 <= s1)) return s2;
  if ((s2 <= s1 && s1 <= s3) || (s3 <= s1 && s1 <= s2)) return s1;
  return s3;
}

// =========================================================================================
// 6. PENENTUAN GRED SEGAK KPM
// =========================================================================================
String dapatkanGredSegak(int ulangan) {
  if (ulangan >= 25) return "5 BINTANG [CEMERLANG]";
  if (ulangan >= 20) return "4 BINTANG [SANGAT BAIK]";
  if (ulangan >= 15) return "3 BINTANG [BAIK]";
  if (ulangan >= 10) return "2 BINTANG [SEDERHANA]";
  return "1 BINTANG [PERLU USAHA]";
}

// =========================================================================================
// 7. PAPARAN SKRIN OLED
// =========================================================================================
void paparkanModReady(float jarakSemasa) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(6, 2);
  display.print("SMK BANGGI - STN 01");
  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(32, 18);
  display.print("READY");

  display.setTextSize(1);
  display.setCursor(6, 38);
  if (jarakSemasa <= 40.0 && jarakSemasa >= 12.0) {
    display.print("Posisi OK! Sedia...");
  } else {
    display.print("Ambil Posisi Sedia...");
  }

  display.setCursor(6, 52);
  display.print("Tunggu Wisel Guru...");

  display.display();
}

// =========================================================================================
// 7B. FUNGSI KAWALAN DUA-ARAH (WEB MASTER CONTROLLER)
// =========================================================================================
void mulaUjianDariWeb() {
  if (keadaanSistem == MOD_ACTIVE || keadaanSistem == MOD_COUNTDOWN) return;
  keadaanSistem = MOD_COUNTDOWN;
  Serial.println(">>> ARAHAN KAWALAN: MULA UJIAN DITERIMA! <<<");
}

void resetUjianDariWeb() {
  keadaanSistem = MOD_READY;
  jumlahUlangan = 0;
  bakiMasa = TEMPOH_UJIAN_SAAT;
  fasaSemasa = FASA_A_BERSEDIA;
  masaMulaTurun = 0;
  masaSentuhDadaMula = 0;
  adaMulaDariAtas = true;
  amaranTerlaluLaju = false;
  bipDetikUndur();
  Serial.println(">>> ARAHAN KAWALAN: RESET SISTEM DITERIMA! <<<");
}

void hentiUjianDariWeb() {
  keadaanSistem = MOD_READY;
  bipDetikUndur();
  Serial.println(">>> ARAHAN KAWALAN: JEDA / HENTIKAN UJIAN DITERIMA! <<<");
}

void paparkanKiraanUndur(int saat) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(20, 4);
  display.print("BERSEDIA DI LANTAI");

  if (saat > 0) {
    display.setTextSize(4);
    display.setCursor(52, 20);
    display.print(saat);
  } else {
    display.setTextSize(3);
    display.setCursor(20, 24);
    display.print("MULA!");
  }

  display.display();
}

void paparkanModAktif(float jarakSemasa) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Bar Atas: Tajuk & Baki Masa
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("STN 01");

  display.setCursor(80, 0);
  if (bakiMasa <= 3) {
    display.printf("! %02ds !", bakiMasa); // Berkelip amaran masa habis
  } else {
    display.printf("MASA:%02ds", bakiMasa);
  }
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  // Angka Ulangan Utama (Besar)
  display.setTextSize(3);
  display.setCursor(8, 16);
  display.printf("%02d", jumlahUlangan);

  display.setTextSize(1);
  display.setCursor(56, 18);
  display.print("ULANGAN");

  display.setCursor(56, 30);
  if (jumlahUlangan >= 20) {
    display.print("[LULUS SEGAK]");
  } else {
    display.printf("[SASARAN: 20]");
  }

  // Bar Status Biomekanik Di Bawah
  display.drawLine(0, 46, 127, 46, SSD1306_WHITE);
  display.setCursor(0, 50);

  // Paparan Amaran Anti-Tipu (Jika bergerak terlalu laju)
  if (amaranTerlaluLaju && (millis() - masaAmaranTerkini < 1200)) {
    display.print("* LAJU! TIDAK SAH *");
  } else if (bakiMasa <= 3 && bakiMasa > 0) {
    display.printf(">>> AMARAN: %d SAAT! <<<", bakiMasa);
  } else if (fasaSemasa == FASA_B_TURUN) {
    display.print(">> DADA SENTUH (<=4cm)");
  } else {
    display.printf(">> NAIK SOKONG (%.1fcm)", jarakSemasa > 40 ? 40.0 : jarakSemasa);
  }

  // Progress Bar Masa 60 Saat
  int lebarBar = map(bakiMasa, 0, TEMPOH_UJIAN_SAAT, 0, 128);
  display.fillRect(0, 62, lebarBar, 2, SSD1306_WHITE);

  display.display();
}

void paparkanKeputusanAkhir() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(16, 2);
  display.print("KEPUTUSAN SEGAK");
  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  display.setTextSize(3);
  display.setCursor(15, 18);
  display.printf("%02d", jumlahUlangan);

  display.setTextSize(1);
  display.setCursor(62, 24);
  display.print("ULANGAN");
  display.setCursor(62, 34);
  display.print("(60 SAAT)");

  display.drawLine(0, 46, 127, 46, SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 52);
  display.print(dapatkanGredSegak(jumlahUlangan));

  display.display();
}

// =========================================================================================
// 8. TUGASAN AWAN LATAR BELAKANG DUAL-CORE (CORE 0 DEDICATED TASK)
// =========================================================================================
uint64_t capMasaArahanSebelum = 0;

void firebaseCloudTask(void *pvParameters) {
  WiFiClientSecure client;
  client.setInsecure(); // SSL handshake ringan
  client.setTimeout(2); // Maksimum 2 saat timeout untuk mengelakkan hang
  HTTPClient http;
  http.setReuse(true); // Sambungan berterusan (Keep-Alive) untuk kelajuan maksima!

  unsigned long lastTelemetryPush = 0;
  unsigned long lastControlCheck = 0;
  int lastSentReps = -1;
  int lastSentState = -1;
  float lastSentDist = -999.0;

  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      unsigned long now = millis();

      // 1. Semak Arahan Kawalan Web (Start/Reset/Stop) setiap 500ms
      if (now - lastControlCheck >= 500) {
        lastControlCheck = now;
        String urlControl = String(FIREBASE_HOST) + "/stations/" + STATION_ID + "/control.json";
        if (http.begin(client, urlControl)) {
          http.setTimeout(1500);
          int code = http.GET();
          if (code == 200) {
            String payload = http.getString();
            int idxCmd = payload.indexOf("\"cmd\":");
            int idxTime = payload.indexOf("\"timestamp\":");
            if (idxCmd >= 0 && idxTime >= 0) {
              int startQ = payload.indexOf("\"", idxCmd + 6);
              int endQ = payload.indexOf("\"", startQ + 1);
              String cmd = payload.substring(startQ + 1, endQ);

              int startTs = idxTime + 12;
              int endTs = payload.indexOf("}", startTs);
              if (endTs < 0) endTs = payload.length();
              String tsStr = payload.substring(startTs, endTs);
              tsStr.trim();
              uint64_t ts = strtoull(tsStr.c_str(), NULL, 10);

              if (ts != capMasaArahanSebelum && ts > 0) {
                capMasaArahanSebelum = ts;
                cmd.toUpperCase();
                Serial.println("\n[Firebase Cloud Control] Arahan Diterima: " + cmd);
                if (cmd.indexOf("START") >= 0) {
                  mulaUjianDariWeb();
                } else if (cmd.indexOf("RESET") >= 0) {
                  resetUjianDariWeb();
                } else if (cmd.indexOf("STOP") >= 0 || cmd.indexOf("PAUSE") >= 0) {
                  hentiUjianDariWeb();
                }
              }
            }
          } else {
            static unsigned long lastErrPrt = 0;
            if (millis() - lastErrPrt > 3000) {
              lastErrPrt = millis();
              Serial.printf("\n[Firebase GET Ralat]: Kod %d\n", code);
            }
          }
          http.end();
        }
      }

      // 2. Hantar Telemetri ke Firebase:
      // - Serta-merta apabila Reps bertambah (+1)
      // - Serta-merta apabila Mod Sistem bertukar (cth: READY -> ACTIVE -> SUMMARY)
      // - Berkala setiap 400ms semasa ACTIVE, atau setiap 800ms semasa READY
      bool stateChanged = (sharedState != lastSentState);
      bool repsChanged = (sharedReps != lastSentReps);
      unsigned long interval = (sharedState == 2 ? 350 : 800);

      if (triggerInstantPush || repsChanged || stateChanged || (now - lastTelemetryPush >= interval)) {
        triggerInstantPush = false;
        lastTelemetryPush = now;
        lastSentReps = sharedReps;
        lastSentState = sharedState;
        lastSentDist = sharedDist;

        String urlData = String(FIREBASE_HOST) + "/stations/" + STATION_ID + ".json";
        if (http.begin(client, urlData)) {
          http.setTimeout(1200);
          http.addHeader("Content-Type", "application/json");

          String stateStr = (sharedState == 2 ? "ACTIVE" : (sharedState == 1 ? "COUNTDOWN" : (sharedState == 3 ? "SUMMARY" : "READY")));
          String json = "{";
          json += "\"station\":1,";
          json += "\"reps\":" + String(sharedReps) + ",";
          json += "\"dist\":" + String(sharedDist, 1) + ",";
          json += "\"isDown\":" + String(sharedIsDown ? "true" : "false") + ",";
          json += "\"timeLeft\":" + String(sharedTimeLeft) + ",";
          json += "\"state\":\"" + stateStr + "\",";
          json += "\"grade\":\"" + dapatkanGredSegak(sharedReps) + "\"";
          json += "}";

          http.PUT(json);
          http.end();
        }
      }
    }

    vTaskDelay(pdMS_TO_TICKS(40)); // Rehatkan Core 0 untuk mengelakkan CPU hogging
  }
}

void hantarKeFirebase(int ulangan, float jarak, bool sentuh) {
  sharedReps = ulangan;
  sharedDist = jarak;
  sharedIsDown = sentuh;
  triggerInstantPush = true;
}

void setupLocalWebServer() {
  // Laman Web Kawalan Terus (Boleh dibuka dari telefon pintar atau laptop di http://192.168.4.1)
  server.on("/", HTTP_GET, []() {
    String html = "<!DOCTYPE html><html lang='ms'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<title>SMK Banggi • Pengira Tekan Tubi IoT</title>";
    html += "<style>";
    html += "body{background:#0a0a0c;color:#fff;font-family:system-ui,-apple-system,sans-serif;text-align:center;padding:24px 16px;margin:0;}";
    html += ".card{background:#141416;border:1px solid #2a2a33;border-radius:20px;padding:24px 20px;max-width:380px;margin:auto;box-shadow:0 10px 30px rgba(0,0,0,0.5);}";
    html += ".badge{display:inline-block;padding:4px 12px;background:#1e1e24;border:1px solid #38bdf8;border-radius:999px;font-size:11px;color:#38bdf8;font-weight:bold;letter-spacing:1px;}";
    html += "h1{font-size:22px;margin:12px 0 2px 0;letter-spacing:-0.5px;}";
    html += ".sub{color:#7a7a85;font-size:12px;margin:0 0 20px 0;}";
    html += ".reps-box{background:#0e0e12;border:1px solid #1e1e24;border-radius:16px;padding:20px;margin-bottom:16px;}";
    html += ".stat{font-size:64px;font-weight:900;color:#fff;line-height:1;margin:0;}";
    html += ".stat-label{font-size:11px;color:#7a7a85;font-weight:bold;letter-spacing:1px;margin-top:6px;}";
    html += ".info{display:flex;justify-content:space-between;background:#18181c;padding:10px 14px;border-radius:12px;font-size:13px;margin-bottom:8px;}";
    html += ".btn{width:100%;padding:14px;border:none;border-radius:14px;font-size:14px;font-weight:bold;cursor:pointer;margin-top:8px;transition:0.15s;}";
    html += ".btn-start{background:#38bdf8;color:#000;}";
    html += ".btn-reset{background:#ff842b;color:#fff;}";
    html += "</style></head><body><div class='card'>";
    html += "<span class='badge'>STESEN 01 • MASTER PUCK</span>";
    html += "<h1>SMK BANGGI</h1><p class='sub'>Sistem Sensor Automatik SEGAK</p>";
    html += "<div class='reps-box'><div class='stat' id='reps'>00</div><div class='stat-label'>ULANGAN TEKAN TUBI</div></div>";
    html += "<div class='info'><span style='color:#7a7a85;'>Jarak Dada:</span><span id='dist' style='font-weight:bold;'>-- cm</span></div>";
    html += "<div class='info'><span style='color:#7a7a85;'>Status Sistem:</span><span id='state' style='font-weight:bold;color:#38bdf8;'>READY</span></div>";
    html += "<button class='btn btn-start' onclick=\"fetch('/start')\">MULA UJIAN (60S)</button>";
    html += "<button class='btn btn-reset' onclick=\"fetch('/reset')\">RESET SISTEM</button>";
    html += "</div><script>";
    html += "setInterval(()=>{fetch('/telemetry').then(r=>r.json()).then(d=>{";
    html += "document.getElementById('reps').innerText=String(d.reps).padStart(2,'0');";
    html += "document.getElementById('dist').innerText=d.dist.toFixed(1)+' cm '+(d.isDown?'[SENTUH]':'[NAIK]');";
    html += "document.getElementById('state').innerText=d.state+' ('+d.timeLeft+'s)';";
    html += "}).catch(()=>{});},250);</script></body></html>";
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200, "text/html", html);
  });

  // Endpoint REST API tempatan untuk dibaca oleh Dashboard Guru
  server.on("/telemetry", HTTP_GET, []() {
    String json = "{";
    json += "\"station\":1,";
    json += "\"reps\":" + String(jumlahUlangan) + ",";
    json += "\"dist\":" + String(jarakTerkini, 1) + ",";
    json += "\"isDown\":" + String(fasaSemasa == FASA_B_TURUN ? "true" : "false") + ",";
    json += "\"timeLeft\":" + String(bakiMasa) + ",";
    json += "\"state\":\"" + String(keadaanSistem == MOD_ACTIVE ? "ACTIVE" : (keadaanSistem == MOD_COUNTDOWN ? "COUNTDOWN" : (keadaanSistem == MOD_SUMMARY ? "SUMMARY" : "READY"))) + "\",";
    json += "\"grade\":\"" + dapatkanGredSegak(jumlahUlangan) + "\"";
    json += "}";

    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "*");
    server.send(200, "application/json", json);
  });

  server.on("/start", HTTP_ANY, []() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "*");
    mulaUjianDariWeb();
    server.send(200, "application/json", "{\"status\":\"started\"}");
  });

  server.on("/reset", HTTP_ANY, []() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "*");
    resetUjianDariWeb();
    server.send(200, "application/json", "{\"status\":\"reset\"}");
  });

  server.on("/stop", HTTP_ANY, []() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "*");
    hentiUjianDariWeb();
    server.send(200, "application/json", "{\"status\":\"stopped\"}");
  });

  server.begin();
  Serial.println("[Local Web Server] Aktif di Port 80 (/, /telemetry, /start, /reset, /stop)");
}

// =========================================================================================
// 9. SETUP SISTEM
// =========================================================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n--- SISTEM SENSOR AUTOMATIK TEKAN TUBI (SMK BANGGI) ---");
  Serial.println("Keselamatan: Anti-Cheat Debounce 650ms Aktif!");

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_BUTANG_RESET, INPUT_PULLUP);

  // 1. Naikkan kelajuan I2C ke 400kHz (Paparan OLED 4x lebih laju & jimat masa CPU)
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Ralat: OLED SSD1306 tidak ditemui!");
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(15, 20);
  display.println("SISTEM SENSOR");
  display.setCursor(15, 34);
  display.println("SMK BANGGI (SEGAK)");
  display.display();
  delay(1000);

  // Konfigurasi Dwi-Mod Wi-Fi (AP Tempatan + Sambungan Internet Rumah)
  WiFi.disconnect(true);
  delay(100);

  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.setMinSecurity(WIFI_AUTH_WPA2_PSK);
  WiFi.setAutoReconnect(true);

  // Paksa polisi saluran 1 hingga 13 Malaysia secara MANUAL
  wifi_country_t country = {
    .cc = "MY",
    .schan = 1,
    .nchan = 13,
    .max_tx_power = 20,
    .policy = WIFI_COUNTRY_POLICY_MANUAL
  };
  esp_wifi_set_country(&country);

  // Tetapkan event listener untuk semak status Wi-Fi
  WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
    if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
      Serial.printf("\n[Wi-Fi Ralat Putus] Kod Alasan: %d\n", info.wifi_sta_disconnected.reason);
    }
  });

  // 1. Sambung ke Wi-Fi Internet Rumah (Sasaran Pantas Saluran 13 & BSSID Router)
  Serial.print("[Menyambung Wi-Fi Internet]: ");
  Serial.println(WIFI_SSID);
  const uint8_t bssidRouter[6] = { 0xd4, 0x01, 0x68, 0x5b, 0x2b, 0xe8 };
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 13, bssidRouter);

  int percubaan = 0;
  while (WiFi.status() != WL_CONNECTED && percubaan < 45) {
    delay(200);
    Serial.print(".");
    percubaan++;
  }

  int saluranAP = 13; // Selaraskan dengan saluran router RumahDT_2.4GHz (Saluran 13)
  if (WiFi.status() == WL_CONNECTED) {
    saluranAP = WiFi.channel();
    Serial.println("\n[Wi-Fi Internet BERSAMBUNG!] IP Tempatan: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n[Wi-Fi Internet GAGAL / TIMEOUT]: Berjalan dalam Mod AP Tempatan Sahaja.");
  }

  // 2. Mulakan Pemancar Bebas AP Tempatan pada saluran yang selari (Saluran 13)
  bool apOk = WiFi.softAP("SMKBanggi_PushUp_01", "12345678", saluranAP, 0, 4);
  Serial.print("[Status SoftAP]: ");
  Serial.println(apOk ? "BERJAYA" : "GAGAL");
  Serial.println("[AP SSID]: SMKBanggi_PushUp_01 -> IP: " + WiFi.softAPIP().toString());

  setupLocalWebServer();

  // 3. Lancarkan Tugasan Awan Dual-Core pada Core 0 (Latar Belakang Sifar-Lag)
  xTaskCreatePinnedToCore(
    firebaseCloudTask,
    "FirebaseSync",
    10240,
    NULL,
    1,
    NULL,
    0 // Core 0 untuk Awan
  );
  Serial.println("[Firebase Cloud]: Enjin Awan Dual-Core Aktif pada Core 0 (Sifar-Lag)!");

  bipUlanganSah();
  keadaanSistem = MOD_READY;
}

// =========================================================================================
// 10. LOOP UTAMA
// =========================================================================================
void loop() {
  server.handleClient(); // Kendalikan permintaan dari Web Dashboard Guru
  unsigned long masaKini = millis();

  // Kemas kini pembolehubah kongsi untuk tugasan awan di Core 0
  sharedReps = jumlahUlangan;
  sharedDist = jarakTerkini;
  sharedIsDown = (fasaSemasa == FASA_B_TURUN);
  sharedTimeLeft = bakiMasa;
  sharedState = (keadaanSistem == MOD_ACTIVE ? 2 : (keadaanSistem == MOD_COUNTDOWN ? 1 : (keadaanSistem == MOD_SUMMARY ? 3 : 0)));

  // Siaran Telemetri Serial Masa Nyata (JSON) untuk Web Serial di Dashboard
  static unsigned long masaSyncSerialTerkini = 0;
  if (masaKini - masaSyncSerialTerkini >= 100) {
    masaSyncSerialTerkini = masaKini;
    Serial.printf("{\"station\":1,\"reps\":%d,\"dist\":%.1f,\"isDown\":%s,\"timeLeft\":%d,\"state\":\"%s\"}\n",
      jumlahUlangan,
      jarakTerkini,
      (fasaSemasa == FASA_B_TURUN ? "true" : "false"),
      bakiMasa,
      (keadaanSistem == MOD_ACTIVE ? "ACTIVE" : (keadaanSistem == MOD_COUNTDOWN ? "COUNTDOWN" : (keadaanSistem == MOD_SUMMARY ? "SUMMARY" : "READY")))
    );
  }

  // Terima arahan kawalan daripada Web Serial (USB)
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.indexOf("START") >= 0) {
      mulaUjianDariWeb();
    } else if (cmd.indexOf("RESET") >= 0) {
      resetUjianDariWeb();
    } else if (cmd.indexOf("STOP") >= 0 || cmd.indexOf("PAUSE") >= 0) {
      hentiUjianDariWeb();
    }
  }

  // Butang BOOT fizikal ESP32 (Kawalan Manual Tambahan)
  if (digitalRead(PIN_BUTANG_RESET) == LOW) {
    delay(250);
    if (keadaanSistem == MOD_READY) {
      mulaUjianDariWeb();
    } else {
      resetUjianDariWeb();
    }
  }

  // 1. KADAR IMBASAN SENSOR 30ms
  if (masaKini - masaSemakanSensorTerkini >= 30) {
    masaSemakanSensorTerkini = masaKini;
    jarakTerkini = ukurJarakCm();

    // -------------------------------------------------------------------------------------
    // KEADAAN 1: MOD READY (Menunggu Arahan Guru dari Web Dashboard)
    // -------------------------------------------------------------------------------------
    if (keadaanSistem == MOD_READY) {
      paparkanModReady(jarakTerkini);
      // Diuruskan sepenuhnya oleh Web Dashboard
    }

    // -------------------------------------------------------------------------------------
    // KEADAAN 2: MOD COUNTDOWN (3... 2... 1... MULA!)
    // -------------------------------------------------------------------------------------
    else if (keadaanSistem == MOD_COUNTDOWN) {
      paparkanKiraanUndur(3);
      bipDetikUndur();
      delay(900);

      paparkanKiraanUndur(2);
      bipDetikUndur();
      delay(900);

      paparkanKiraanUndur(1);
      bipDetikUndur();
      delay(900);

      paparkanKiraanUndur(0);
      bipWiselMula();
      delay(200);

      jumlahUlangan = 0;
      bakiMasa = TEMPOH_UJIAN_SAAT;
      masaMulaUjian = millis();
      masaUlanganSahTerkini = millis();
      masaMulaTurun = 0;
      masaSentuhDadaMula = 0;
      adaMulaDariAtas = true;
      fasaSemasa = FASA_A_BERSEDIA;
      keadaanSistem = MOD_ACTIVE;
      triggerInstantPush = true; // Serta-merta maklumkan Firebase keadaan ACTIVE!
      Serial.println(">>> SESI UJIAN 1 MINIT BERMULA! <<<");
    }

    // -------------------------------------------------------------------------------------
    // KEADAAN 3: MOD ACTIVE (UJIAN 60 SAAT BERJALAN)
    // -------------------------------------------------------------------------------------
    else if (keadaanSistem == MOD_ACTIVE) {
      int masaBerlalu = (millis() - masaMulaUjian) / 1000;
      int bakiKira = TEMPOH_UJIAN_SAAT - masaBerlalu;
      if (bakiKira < 0) bakiKira = 0;
      bakiMasa = bakiKira;

      // AMARAN 3 SAAT TERAKHIR (3, 2, 1) DENGAN BUNYI LEMBUT
      static int saatAmaranTerdahulu = -1;
      if (bakiMasa <= 3 && bakiMasa > 0 && bakiMasa != saatAmaranTerdahulu) {
        saatAmaranTerdahulu = bakiMasa;
        bipDetikUndur(); // Bip pendek lembut 40ms
      }

      // Tamat 60 Saat
      if (bakiMasa <= 0) {
        bakiMasa = 0;
        keadaanSistem = MOD_SUMMARY;
        masaTamatSesi = millis();
        bipWiselTamat(); // Dua nada penamat kemas (tidak membingitkan telinga)
        Serial.printf(">>> UJIAN TAMAT! JUMLAH ULANGAN: %d <<<\n", jumlahUlangan);
      }

      // -----------------------------------------------------------------------------------
      // LOGIK BIOMEKANIK ANTI-FALSE REPETITION (CEGAH PERGERAKAN KECIL / NOISE SPIKE)
      // -----------------------------------------------------------------------------------
      if (fasaSemasa == FASA_A_BERSEDIA) {
        // 1. Sahkan atlet berada di posisi sokong hadapan di atas (>= 18.0cm)
        if (jarakTerkini >= JARAK_SOKONG_KUNCI_CM) {
          adaMulaDariAtas = true;
        }

        // 2. Kesan permulaan fasa turun (bergerak ke bawah melepasi 14cm)
        if (adaMulaDariAtas && jarakTerkini < JARAK_MULA_TURUN_CM && masaMulaTurun == 0) {
          masaMulaTurun = masaKini;
        }

        // 3. Pengesanan zon dada sentuh (<= 4.0cm)
        if (jarakTerkini <= JARAK_SENTUH_DADA_CM) {
          if (masaSentuhDadaMula == 0) {
            masaSentuhDadaMula = masaKini;
          } else if (masaKini - masaSentuhDadaMula >= MIN_TEMPOH_DADA_SENTUH_MS) {
            // Wajib pastikan pergerakan turun mengambil masa sekurang-kurangnya 150ms
            unsigned long tempohTurun = (masaMulaTurun > 0) ? (masaKini - masaMulaTurun) : 0;
            if (adaMulaDariAtas && tempohTurun >= MIN_TEMPOH_TURUN_MS) {
              fasaSemasa = FASA_B_TURUN;
              masaSentuhDadaSah = masaKini;
              // TIADA BIP DI SINI: Permintaan pengguna untuk 1 bip sahaja semasa ulangan lengkap dikira
            }
          }
        } else {
          masaSentuhDadaMula = 0;
        }
      } 
      else if (fasaSemasa == FASA_B_TURUN) {
        // Menolak naik kembali ke posisi sokong hadapan (>= 18.0cm)
        if (jarakTerkini >= JARAK_SOKONG_KUNCI_CM) {
          unsigned long tempohPenuhRep = (masaMulaTurun > 0) ? (masaKini - masaMulaTurun) : (masaKini - masaSentuhDadaSah);
          unsigned long tempohNaik = masaKini - masaSentuhDadaSah;

          // Semak kesahan biomekanik: Rep penuh manusia minimum 700ms dan tolak naik minimum 180ms
          if (tempohPenuhRep >= MIN_TEMPOH_SATU_REP_MS && tempohNaik >= 180) {
            jumlahUlangan++;
            sharedReps = jumlahUlangan;
            triggerInstantPush = true; // Serta-merta kemas kini Firebase
            bipUlanganSah(); // SATU-SATUNYA BIP! (Kiraan +1 disahkan)
            Serial.printf("Fasa C Selesai -> +1 Ulangan Sah! [Jumlah: %d | Masa Rep: %lums]\n", jumlahUlangan, tempohPenuhRep);
          } else {
            Serial.printf("[DITOLAK] Pergerakan tidak sah / terlalu pantas: %lums\n", tempohPenuhRep);
          }

          // Reset sedia untuk ulangan seterusnya
          fasaSemasa = FASA_A_BERSEDIA;
          masaMulaTurun = 0;
          masaSentuhDadaMula = 0;
          adaMulaDariAtas = true;
        }
      }

      // Kemas kini skrin OLED (dihadkan kepada 12.5 FPS untuk menjamin ketepatan masa & sensor)
      static unsigned long masaKemasKiniOLED = 0;
      static int saatLama = -1;
      static int repLama = -1;
      if (masaKini - masaKemasKiniOLED >= 80 || bakiMasa != saatLama || jumlahUlangan != repLama) {
        masaKemasKiniOLED = masaKini;
        saatLama = bakiMasa;
        repLama = jumlahUlangan;
        paparkanModAktif(jarakTerkini);
      }
    }

    // -------------------------------------------------------------------------------------
    // KEADAAN 4: MOD SUMMARY (GRED SEGAK & AUTO-RESET)
    // -------------------------------------------------------------------------------------
    else if (keadaanSistem == MOD_SUMMARY) {
      paparkanKeputusanAkhir();

      if (millis() - masaTamatSesi >= 8000) {
        keadaanSistem = MOD_READY;
        jumlahUlangan = 0;
        bakiMasa = TEMPOH_UJIAN_SAAT;
        fasaSemasa = FASA_A_BERSEDIA;
        masaPosisiSediaMula = 0;
        amaranTerlaluLaju = false;
        bipDetikUndur();
        Serial.println(">>> AUTO-RESET: BERSEDIA UNTUK MURID SETERUSNYA <<<");
      }
    }
  }

  // Beri laluan masa kepada latar belakang FreeRTOS Wi-Fi & Web Server
  delay(2);
}
