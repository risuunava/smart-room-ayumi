# PLAN.md — Implementation Plan
## Smart Room Assistant "Ayumi" — Voice + IoT + ML
### Board: NodeMCU ESP8266 (ESP-12E)

**Versi:** 2.0.0  
**Tanggal:** Juni 2026  
**Referensi:** PRD.md v2.0.0

> Ikuti urutan batch — setiap batch bergantung pada batch sebelumnya. Semua perintah dijalankan di VSCode terminal kecuali disebutkan Arduino IDE.

---

## Ringkasan Batch

| Batch | Nama | Estimasi |
|-------|------|----------|
| 01 | Setup environment & repository | 1 hari |
| 02 | Wiring hardware & test sensor satu per satu | 1–2 hari |
| 03 | Firmware NodeMCU lengkap + Firebase | 2–3 hari |
| 04 | Data collection script | 3–5 hari (jalan paralel) |
| 05 | ML pipeline — training & evaluasi | 1–2 hari |
| 06 | FastAPI ML Service lokal | 1–2 hari |
| 07 | Deploy FastAPI ke Hugging Face Spaces | 1 hari |
| 08 | Ekstensi Ayumi — perintah IoT | 1–2 hari |
| 09 | Next.js dashboard — setup & halaman utama | 2–3 hari |
| 10 | Next.js dashboard — halaman lanjutan + deploy | 1–2 hari |
| 11 | Integrasi end-to-end & pengujian | 2–3 hari |
| 12 | SUS evaluation, dokumentasi & final | 2–3 hari |

---

## BATCH 01 — Setup Environment & Repository

### Tujuan
Menyiapkan semua environment development dan struktur repository GitHub.

### Prasyarat
- Git, Node.js 20 LTS, Python 3.11, VSCode, Arduino IDE 2.x terinstall
- Akun GitHub, Firebase, Hugging Face, Vercel sudah dibuat

### Step 1.1 — Buat repository GitHub

Buat repo baru di GitHub:
- Nama: `smart-room-ayumi`
- Visibility: Public
- Add README: Yes

```bash
git clone https://github.com/risuunava/smart-room-ayumi.git
cd smart-room-ayumi
```

### Step 1.2 — Buat struktur folder

```bash
mkdir -p firmware/smart_room_ayumi
mkdir -p ml-service/app/routers
mkdir -p ml-service/app/ml/models
mkdir -p ml-service/app/firebase
mkdir -p ml-service/app/utils
mkdir -p ml-service/dataset/raw
mkdir -p ml-service/dataset/processed
mkdir -p dashboard/src/app/history
mkdir -p dashboard/src/app/models
mkdir -p dashboard/src/app/control
mkdir -p dashboard/src/app/settings
mkdir -p dashboard/src/components
mkdir -p dashboard/src/lib
mkdir -p dashboard/src/types
mkdir -p ayumi-extension
mkdir -p docs
```

### Step 1.3 — Buat .gitignore

```gitignore
# Credentials — JANGAN pernah di-commit
firmware/smart_room_ayumi/config.h
ml-service/app/firebase/service_account.json
ml-service/.env
dashboard/.env.local
ayumi-extension/config.py

# Python
__pycache__/
*.py[cod]
.venv/
venv/
*.egg-info/

# Node
node_modules/
.next/
.vercel/

# Model files (di-generate ulang saat training)
ml-service/app/ml/models/*.joblib

# Dataset raw
ml-service/dataset/raw/

# Misc
.DS_Store
*.log
Thumbs.db
```

### Step 1.4 — Setup Python venv untuk ML Service

```bash
cd ml-service
python -m venv .venv
.venv\Scripts\activate        # Windows

cat > requirements.txt << 'EOF'
fastapi==0.111.0
uvicorn==0.30.1
scikit-learn==1.5.0
pandas==2.2.2
numpy==1.26.4
joblib==1.4.2
python-dotenv==1.0.1
firebase-admin==6.5.0
httpx==0.27.0
pydantic==2.7.1
EOF

pip install -r requirements.txt
cd ..
```

### Step 1.5 — Setup Python venv untuk Ayumi Extension

```bash
cd ayumi-extension
python -m venv .venv
.venv\Scripts\activate        # Windows

cat > requirements.txt << 'EOF'
SpeechRecognition==3.10.4
pyttsx3==2.90
httpx==0.27.0
firebase-admin==6.5.0
python-dotenv==1.0.1
pyaudio==0.2.14
EOF

pip install -r requirements.txt
cd ..
```

### Step 1.6 — Setup Next.js dashboard

```bash
cd dashboard
npx create-next-app@14 . --typescript --tailwind --eslint --app --src-dir --import-alias "@/*"

npm install recharts firebase
cd ..
```

### Step 1.7 — Setup Firebase project

1. Buka [console.firebase.google.com](https://console.firebase.google.com)
2. **Add project** → nama: `smart-room-ayumi` → disable Analytics
3. Sidebar → **Realtime Database** → Create Database → Singapore → **Start in test mode**
4. Salin URL: `https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app`

**Service Account untuk FastAPI:**
- Project Settings → Service Accounts → **Generate new private key**
- Simpan sebagai `ml-service/app/firebase/service_account.json`

**Web App untuk Next.js:**
- Project Settings → General → Your apps → klik ikon `</>`
- Nickname: `ayumi-dashboard` → salin `firebaseConfig`

### Step 1.8 — Setup Arduino IDE untuk NodeMCU

1. File → Preferences → Additional board URLs:
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
2. Tools → Board → Boards Manager → cari `esp8266` → install **esp8266 by ESP8266 Community** v3.1.2
3. Library Manager (Ctrl+Shift+I) — install satu per satu:
   - `ArduinoJson` by Benoit Blanchon → v6.21.5
   - `Firebase ESP8266 Client` by Mobizt → v4.4.14
   - `DHT sensor library` by Adafruit → v1.4.6
   - `Adafruit SSD1306` → v2.5.10 (akan auto-install Adafruit GFX)
   - `NewPing` by Tim Eckel → v1.9.7
   - ✅ **Servo** — sudah built-in, tidak perlu install
   - ❌ **Jangan install ESP8266Servo** — tidak diperlukan

**Board settings untuk NodeMCU:**
```
Tools → Board       : NodeMCU 1.0 (ESP-12E Module)
Tools → Upload Speed: 115200
Tools → CPU Freq    : 80 MHz
Tools → Flash Size  : 4MB (FS:2MB OTA:~1019KB)
```

### Step 1.9 — Commit awal

```bash
git add .
git commit -m "chore: initial project structure and environment setup"
git push origin main
```

---

## BATCH 02 — Wiring Hardware & Test Sensor Satu per Satu

### Tujuan
Verifikasi setiap komponen bekerja sebelum integrasi. Test satu per satu — jangan gabung dulu.

> ⚠️ **Sebelum mulai:** Relay dan Buzzer yang terhubung ke pin RX/TX harus dilepas dulu setiap kali mau upload sketch baru. Pasang kembali setelah upload selesai.

### Referensi Pin NodeMCU

```
Label Board → GPIO (tulis di kode Arduino)
D0  → 16    D1  → 5     D2  → 4
D3  → 0     D4  → 2     D5  → 14
D6  → 12    D7  → 13    D8  → 15
RX  → 3     TX  → 1
```

---

### Step 2.1 — Test DHT11

**Wiring:**
```
DHT11 VCC  → 3.3V NodeMCU
DHT11 GND  → GND NodeMCU
DHT11 DATA → D3 (GPIO0) + resistor pull-up 10kΩ ke 3.3V
```

**Sketch test:**
```cpp
#include <DHT.h>
#define DHTPIN  0     // D3 = GPIO0
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  delay(1000);
  dht.begin();
  Serial.println("DHT11 Test");
}

void loop() {
  delay(2000);
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    Serial.println("Error baca DHT11!");
    return;
  }
  Serial.print("Suhu: "); Serial.print(t);
  Serial.print("C  Kelembaban: "); Serial.print(h);
  Serial.println("%");
}
```

**Ekspektasi:** Angka suhu dan kelembaban terbaca di Serial Monitor 115200.

---

### Step 2.2 — Test HC-SR04 #1 (sensor wajah)

**Wiring dengan voltage divider (wajib — NodeMCU 3.3V, HC-SR04 output 5V):**
```
HC-SR04 VCC  → 5V eksternal
HC-SR04 GND  → GND common
HC-SR04 TRIG → D5 (GPIO14)
HC-SR04 ECHO → [1kΩ] → D6 (GPIO12) → [2kΩ] → GND
```

**Sketch test:**
```cpp
#include <NewPing.h>
#define TRIG1    14   // D5
#define ECHO1    12   // D6
#define MAX_DIST 300

NewPing sonar1(TRIG1, ECHO1, MAX_DIST);

void setup() {
  Serial.begin(115200);
  Serial.println("HC-SR04 #1 Test");
}

void loop() {
  delay(500);
  float dist = sonar1.ping_cm();
  Serial.print("Jarak wajah: ");
  Serial.print(dist);
  Serial.println(" cm");
}
```

**Ekspektasi:** Jarak terbaca. Dekatkan tangan ke sensor → angka mengecil.

---

### Step 2.3 — Test HC-SR04 #2 (presence)

**Wiring:**
```
HC-SR04 VCC  → 5V eksternal
HC-SR04 GND  → GND common
HC-SR04 TRIG → D7 (GPIO13)
HC-SR04 ECHO → [1kΩ] → D8 (GPIO15) → [2kΩ] → GND
                          GPIO15 juga pasang pull-down 10kΩ ke GND
```

**Sketch test:**
```cpp
#include <NewPing.h>
#define TRIG2    13   // D7
#define ECHO2    15   // D8
#define MAX_DIST 400

NewPing sonar2(TRIG2, ECHO2, MAX_DIST);

void setup() {
  Serial.begin(115200);
  Serial.println("HC-SR04 #2 Test");
}

void loop() {
  delay(500);
  float dist = sonar2.ping_cm();
  bool presence = (dist > 0 && dist < 200);
  Serial.print("Jarak kamar: "); Serial.print(dist);
  Serial.print(" cm | Ada orang: "); Serial.println(presence ? "YA" : "TIDAK");
}
```

---

### Step 2.4 — Test OLED

**Wiring:**
```
OLED VCC → 3.3V NodeMCU
OLED GND → GND NodeMCU
OLED SCL → D1 (GPIO5)
OLED SDA → D2 (GPIO4)
```

**Sketch test:**
```cpp
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_W 128
#define SCREEN_H 64
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

void setup() {
  Serial.begin(115200);
  Wire.begin(4, 5);   // SDA=GPIO4, SCL=GPIO5

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED tidak ditemukan!");
    for (;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("Ayumi Ready!");
  display.setCursor(0, 16);
  display.println("NodeMCU ESP8266");
  display.setCursor(0, 32);
  display.println("Smart Room v1.0");
  display.display();
  Serial.println("OLED OK");
}

void loop() {}
```

**Ekspektasi:** Teks muncul di layar OLED.

---

### Step 2.5 — Test Servo SG90

**Wiring:**
```
Servo VCC (merah)    → 5V eksternal (powerbank/PSU — BUKAN pin NodeMCU)
Servo GND (coklat)   → GND common (sambung ke GND NodeMCU juga)
Servo Signal (oranye)→ D4 (GPIO2)
```

**Sketch test:**
```cpp
#include <Servo.h>
Servo myServo;

void setup() {
  Serial.begin(115200);
  myServo.attach(2);    // D4 = GPIO2
  delay(1000);

  Serial.println("Servo Test");

  myServo.write(0);
  Serial.println("→ 0 derajat (idle)");
  delay(2000);

  myServo.write(90);
  Serial.println("→ 90 derajat (degraded)");
  delay(2000);

  myServo.write(180);
  Serial.println("→ 180 derajat (critical)");
  delay(2000);

  myServo.write(0);
  Serial.println("→ kembali 0");
}

void loop() {}
```

**Ekspektasi:** Servo bergerak smooth ke 0 → 90 → 180 → 0.

> ✅ Gunakan `#include <Servo.h>` bukan `<ESP8266Servo.h>`. Pin **D4 (GPIO2)** terbukti support PWM dengan baik di NodeMCU.

---

### Step 2.6 — Test Relay dan Buzzer

> ⚠️ **Lepas relay dan buzzer dari RX/TX sebelum upload. Pasang kembali setelah upload.**

**Wiring:**
```
Relay VCC  → 5V eksternal
Relay GND  → GND common
Relay IN   → RX (GPIO3)

Buzzer (+) → TX (GPIO1) via resistor 100Ω
Buzzer (-) → GND

TTP223 VCC → 3.3V NodeMCU
TTP223 GND → GND NodeMCU
TTP223 SIG → D3 (GPIO0)
```

**Sketch test:**
```cpp
#define RELAY_PIN  3    // RX = GPIO3
#define BUZZ_PIN   1    // TX = GPIO1
#define TTP_PIN    0    // D3 = GPIO0

void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZ_PIN, OUTPUT);
  pinMode(TTP_PIN, INPUT);
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZ_PIN, LOW);
  delay(1000);

  // Test relay
  digitalWrite(RELAY_PIN, HIGH); delay(1000);
  digitalWrite(RELAY_PIN, LOW);  delay(500);

  // Test buzzer 1 bip
  digitalWrite(BUZZ_PIN, HIGH); delay(200);
  digitalWrite(BUZZ_PIN, LOW);
}

void loop() {
  // Test TTP223: sentuh → 3 bip
  if (digitalRead(TTP_PIN) == HIGH) {
    for (int i = 0; i < 3; i++) {
      digitalWrite(BUZZ_PIN, HIGH); delay(150);
      digitalWrite(BUZZ_PIN, LOW);  delay(150);
    }
    delay(500);
  }
}
```

---

## BATCH 03 — Firmware NodeMCU Lengkap + Firebase

### Tujuan
Firmware produksi: baca semua sensor → kirim ke Firebase → respons perintah dari Firebase.

### Step 3.1 — Buat config.h (tidak di-commit)

```cpp
// firmware/smart_room_ayumi/config.h
#ifndef CONFIG_H
#define CONFIG_H

#define WIFI_SSID       "nama_wifi_kamu"
#define WIFI_PASSWORD   "password_wifi_kamu"

#define FIREBASE_HOST   "smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app"
#define FIREBASE_AUTH   "database_secret_dari_firebase"
// Cara dapat: Firebase Console → Project Settings → Service Accounts → Database secrets

#define SENSOR_INTERVAL 5000    // ms — kirim sensor tiap 5 detik
#define CMD_INTERVAL    2000    // ms — cek perintah tiap 2 detik

#endif
```

### Step 3.2 — Main sketch

> ⚠️ **Lepas relay (RX) dan buzzer (TX) sebelum upload. Pasang kembali setelah selesai.**

```cpp
// firmware/smart_room_ayumi/smart_room_ayumi.ino
#include <ESP8266WiFi.h>
#include <FirebaseESP8266.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <NewPing.h>
#include <Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"

// ===== PIN DEFINITIONS (NodeMCU GPIO) =====
// Label → GPIO
// D1    → 5  (OLED SCL)
// D2    → 4  (OLED SDA)
// D3    → 0  (DHT11 DATA + TTP223 SIG — shared, lihat catatan)
// D4    → 2  (Servo Signal)
// D5    → 14 (HC-SR04 #1 TRIG)
// D6    → 12 (HC-SR04 #1 ECHO)
// D7    → 13 (HC-SR04 #2 TRIG)
// D8    → 15 (HC-SR04 #2 ECHO)
// RX    → 3  (Relay IN) — lepas saat upload
// TX    → 1  (Buzzer #1) — lepas saat upload

#define DHT_PIN     0     // D3
#define DHT_TYPE    DHT11
#define TRIG1       14    // D5 — HC-SR04 wajah
#define ECHO1       12    // D6
#define TRIG2       13    // D7 — HC-SR04 presence
#define ECHO2       15    // D8
#define SERVO_PIN   2     // D4
#define RELAY_PIN   3     // RX
#define BUZZ_PIN    1     // TX
#define TTP_PIN     16    // D0 — TTP223 (pindah ke D0 agar D3 khusus DHT11)
#define MAX_DIST    400
#define SCREEN_W    128
#define SCREEN_H    64

// ===== OBJECTS =====
DHT dht(DHT_PIN, DHT_TYPE);
NewPing sonar1(TRIG1, ECHO1, MAX_DIST);
NewPing sonar2(TRIG2, ECHO2, MAX_DIST);
Servo myServo;
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ===== VARIABLES =====
unsigned long lastSensorTime = 0;
unsigned long lastCmdTime    = 0;
bool relayState = false;
String lastLabel = "";

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  delay(500);

  // Pin modes
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZ_PIN,  OUTPUT);
  pinMode(TTP_PIN,   INPUT);
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZ_PIN,  LOW);

  // Servo
  myServo.attach(SERVO_PIN);
  myServo.write(0);
  delay(500);

  // OLED
  Wire.begin(4, 5);   // SDA=GPIO4 (D2), SCL=GPIO5 (D1)
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED error!");
  }
  showOLED("Connecting...", "");

  // DHT
  dht.begin();

  // WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nConnected: " + WiFi.localIP().toString());

  // Firebase
  config.host                          = FIREBASE_HOST;
  config.signer.tokens.legacy_token    = FIREBASE_AUTH;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  showOLED("Ayumi Ready", WiFi.localIP().toString().c_str());
  beep(1);
  Serial.println("System ready.");
}

// ===== LOOP =====
void loop() {
  unsigned long now = millis();

  if (now - lastSensorTime >= SENSOR_INTERVAL) {
    lastSensorTime = now;
    sendSensorData();
  }

  if (now - lastCmdTime >= CMD_INTERVAL) {
    lastCmdTime = now;
    checkCommands();
  }

  // TTP223 — toggle mode belajar
  if (digitalRead(TTP_PIN) == HIGH) {
    toggleStudyMode();
    delay(600); // debounce
  }
}

// ===== FUNGSI SENSOR =====
void sendSensorData() {
  float temp  = dht.readTemperature();
  float hum   = dht.readHumidity();
  float dist1 = sonar1.ping_cm();   // jarak wajah
  float dist2 = sonar2.ping_cm();   // jarak kamar
  bool  pres  = (dist2 > 0 && dist2 < 200);

  if (isnan(temp) || isnan(hum)) {
    Serial.println("DHT11 read error");
    return;
  }

  FirebaseJson json;
  json.set("temperature",   temp);
  json.set("humidity",      hum);
  json.set("distance_face", dist1);
  json.set("distance_room", dist2);
  json.set("presence",      pres);
  json.set("timestamp/.sv", "timestamp");

  if (Firebase.setJSON(fbdo, "/sensor/latest", json)) {
    Serial.printf("Uploaded: T=%.1f H=%.0f D1=%.0f D2=%.0f P=%d\n",
                  temp, hum, dist1, dist2, pres);
    updateOLEDSensor(temp, hum, dist1);
  } else {
    Serial.println("Firebase error: " + fbdo.errorReason());
  }

  // Simpan ke history
  String key = "/sensor/history/" + String(millis());
  Firebase.setJSON(fbdo, key, json);
}

// ===== FUNGSI PERINTAH =====
void checkCommands() {
  // Cek relay
  if (Firebase.getString(fbdo, "/commands/relay/status")) {
    String cmd = fbdo.stringData();
    if (cmd == "ON" && !relayState) {
      digitalWrite(RELAY_PIN, HIGH);
      relayState = true;
      Serial.println("Relay ON");
    } else if (cmd == "OFF" && relayState) {
      digitalWrite(RELAY_PIN, LOW);
      relayState = false;
      Serial.println("Relay OFF");
    }
  }

  // Cek servo angle
  if (Firebase.getInt(fbdo, "/commands/servo/angle")) {
    int angle = fbdo.intData();
    myServo.write(angle);
  }

  // Cek prediksi untuk feedback otomatis
  if (Firebase.getString(fbdo, "/prediction/latest/label")) {
    String label = fbdo.stringData();
    if (label != lastLabel) {
      lastLabel = label;
      applyPredictionFeedback(label);
    }
  }
}

void applyPredictionFeedback(String label) {
  if (label == "optimal") {
    myServo.write(0);
    // tidak ada buzzer
  } else if (label == "degraded") {
    myServo.write(90);
    beep(1);
  } else if (label == "critical") {
    myServo.write(180);
    beep(3);
  }
}

// ===== FUNGSI MODE =====
void toggleStudyMode() {
  static bool studyMode = false;
  studyMode = !studyMode;

  if (studyMode) {
    myServo.write(45);
    showOLED("Mode Belajar", "Timer: 45 mnt");
    Firebase.setString(fbdo, "/system/mode", "study");
    beep(2);
    Serial.println("Mode: BELAJAR");
  } else {
    myServo.write(0);
    showOLED("Mode Normal", "Ayumi Active");
    Firebase.setString(fbdo, "/system/mode", "normal");
    beep(1);
    Serial.println("Mode: NORMAL");
  }
}

// ===== HELPER =====
void beep(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZ_PIN, HIGH);
    delay(180);
    digitalWrite(BUZZ_PIN, LOW);
    delay(180);
  }
}

void showOLED(const char* line1, const char* line2) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println(line1);
  display.setCursor(0, 18);
  display.println(line2);
  display.display();
}

void updateOLEDSensor(float temp, float hum, float dist) {
  char l1[20], l2[20];
  snprintf(l1, sizeof(l1), "T:%.1fC  H:%.0f%%", temp, hum);
  snprintf(l2, sizeof(l2), "Wajah: %.0fcm", dist);
  showOLED(l1, l2);
}
```

### Step 3.3 — Upload dan verifikasi

1. **Lepas** kabel relay (RX) dan buzzer (TX) dari NodeMCU
2. Hubungkan NodeMCU ke PC via USB
3. Arduino IDE → Tools → Board: `NodeMCU 1.0 (ESP-12E Module)`
4. Tools → Port: pilih COM yang muncul
5. Upload (Ctrl+U)
6. **Pasang kembali** relay dan buzzer setelah upload selesai
7. Buka Serial Monitor 115200 → pastikan muncul "System ready"
8. Cek Firebase Console → Realtime Database → `/sensor/latest` → data masuk ✅

---

## BATCH 04 — Data Collection Script

### Tujuan
Kumpulkan dataset training dari sensor selama 3–5 hari.

### Step 4.1 — Buat collect_data.py

```python
# ml-service/dataset/collect_data.py
import firebase_admin
from firebase_admin import credentials, db
import pandas as pd
import time
from datetime import datetime
from pathlib import Path

cred = credentials.Certificate("../app/firebase/service_account.json")
firebase_admin.initialize_app(cred, {
    'databaseURL': 'https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app'
})

def auto_label(temp, hum, dist_face, presence, session_min=0):
    if not presence:
        return None  # skip jika tidak ada orang

    if (temp > 32 or hum > 75 or
       (0 < dist_face < 35) or session_min > 120):
        return "critical"
    elif (27 < temp <= 32 or 60 < hum <= 75 or
          (35 <= dist_face <= 50) or 90 <= session_min <= 120):
        return "degraded"
    else:
        return "optimal"

def collect():
    ref = db.reference('/sensor/latest')
    rows = []
    session_start = None
    Path("raw").mkdir(exist_ok=True)
    print("Mulai collect data... (Ctrl+C untuk stop)\n")

    while True:
        try:
            data = ref.get()
            if not data:
                time.sleep(5)
                continue

            temp     = float(data.get('temperature', 0))
            hum      = float(data.get('humidity', 0))
            d_face   = float(data.get('distance_face', 0))
            d_room   = float(data.get('distance_room', 0))
            presence = bool(data.get('presence', False))
            hour     = datetime.now().hour

            if presence and session_start is None:
                session_start = datetime.now()
            elif not presence:
                session_start = None

            session_min = 0
            if presence and session_start:
                session_min = int((datetime.now() - session_start).seconds / 60)

            label = auto_label(temp, hum, d_face, presence, session_min)
            if label:
                row = {
                    'distance_face':    round(d_face, 1),
                    'distance_room':    round(d_room, 1),
                    'temperature':      round(temp, 1),
                    'humidity':         round(hum, 1),
                    'presence':         int(presence),
                    'hour':             hour,
                    'session_duration': session_min,
                    'label':            label
                }
                rows.append(row)
                print(f"[{hour:02d}:{datetime.now().minute:02d}] "
                      f"T:{temp:.1f} H:{hum:.0f}% D:{d_face:.0f}cm "
                      f"sess:{session_min}m → {label}")

            # Auto-save tiap 50 baris
            if len(rows) > 0 and len(rows) % 50 == 0:
                df = pd.DataFrame(rows)
                fname = f"raw/data_{datetime.now().strftime('%Y%m%d')}.csv"
                df.to_csv(fname, index=False)
                print(f"  → Auto-saved {len(rows)} baris ke {fname}")

            time.sleep(30)

        except KeyboardInterrupt:
            df = pd.DataFrame(rows)
            fname = f"raw/data_final_{datetime.now().strftime('%Y%m%d_%H%M')}.csv"
            df.to_csv(fname, index=False)
            print(f"\nSelesai. Total {len(rows)} baris disimpan ke {fname}")
            print(df['label'].value_counts())
            break
        except Exception as e:
            print(f"Error: {e}")
            time.sleep(10)

if __name__ == "__main__":
    collect()
```

### Step 4.2 — Jalankan collection

```bash
cd ml-service/dataset
python collect_data.py
# Biarkan berjalan selama 3–5 hari (bisa di background)
# Target: minimal 600 baris, 200 per label
```

### Step 4.3 — Prepare dataset

```python
# ml-service/dataset/prepare_dataset.py
import pandas as pd
import numpy as np
from pathlib import Path

# Merge semua raw CSV
raw_files = list(Path("raw").glob("*.csv"))
if not raw_files:
    print("Tidak ada file di folder raw/")
    exit()

df = pd.concat([pd.read_csv(f) for f in raw_files], ignore_index=True)
print(f"Total baris: {len(df)}")
print("Distribusi label:\n", df['label'].value_counts())

# Cleaning
df = df.drop_duplicates()
df = df[df['distance_face'] > 0]
df = df[df['temperature'].between(15, 45)]
df = df[df['humidity'].between(20, 100)]

# Augmentasi dengan Gaussian noise
def augment(df, n=2, std=0.5):
    parts = [df]
    for _ in range(n):
        noisy = df.copy()
        for col in ['distance_face', 'distance_room', 'temperature', 'humidity']:
            noisy[col] += np.random.normal(0, std, len(noisy))
            noisy[col] = noisy[col].clip(lower=0).round(1)
        parts.append(noisy)
    return pd.concat(parts).sample(frac=1, random_state=42).reset_index(drop=True)

df_aug = augment(df)
print(f"\nSetelah augmentasi: {len(df_aug)} baris")
print(df_aug['label'].value_counts())

Path("processed").mkdir(exist_ok=True)
df_aug.to_csv("processed/dataset_final.csv", index=False)
print("\nDisimpan ke processed/dataset_final.csv")
```

```bash
python prepare_dataset.py
```

---

## BATCH 05 — ML Pipeline: Training & Evaluasi

### Step 5.1 — Buat trainer.py

```python
# ml-service/app/ml/trainer.py
import pandas as pd
import numpy as np
import time, json
from pathlib import Path
from sklearn.model_selection import train_test_split
from sklearn.preprocessing import StandardScaler, LabelEncoder
from sklearn.naive_bayes import GaussianNB
from sklearn.linear_model import LogisticRegression
from sklearn.svm import SVC
from sklearn.ensemble import RandomForestClassifier
from sklearn.metrics import (accuracy_score, precision_score,
                             recall_score, f1_score, confusion_matrix)
import joblib

FEATURES   = ['distance_face','distance_room','temperature',
               'humidity','presence','hour','session_duration']
LABELS     = ['optimal','degraded','critical']
MODEL_DIR  = Path(__file__).parent / "models"
MODEL_DIR.mkdir(exist_ok=True)

def train_all(csv_path: str) -> dict:
    df = pd.read_csv(csv_path)
    df = df[df['label'].isin(LABELS)].dropna()

    X    = df[FEATURES].values
    le   = LabelEncoder(); le.fit(LABELS)
    y    = le.transform(df['label'].values)

    X_tr, X_te, y_tr, y_te = train_test_split(
        X, y, test_size=0.2, random_state=42, stratify=y)

    scaler = StandardScaler()
    X_tr_s = scaler.fit_transform(X_tr)
    X_te_s = scaler.transform(X_te)

    models = {
        "naive_bayes":         GaussianNB(),
        "logistic_regression": LogisticRegression(max_iter=1000, random_state=42),
        "svm":                 SVC(kernel='rbf', probability=True, random_state=42),
        "random_forest":       RandomForestClassifier(n_estimators=100, random_state=42)
    }

    results = {}
    for name, model in models.items():
        model.fit(X_tr_s, y_tr)
        y_pred = model.predict(X_te_s)

        # Ukur inference time (rata-rata 100 prediksi)
        t0 = time.time()
        for _ in range(100): model.predict(X_te_s[:1])
        inf_ms = round(((time.time()-t0)/100)*1000, 4)

        results[name] = {
            "accuracy":           round(accuracy_score(y_te, y_pred), 4),
            "precision":          round(precision_score(y_te, y_pred, average='weighted', zero_division=0), 4),
            "recall":             round(recall_score(y_te, y_pred, average='weighted', zero_division=0), 4),
            "f1_score":           round(f1_score(y_te, y_pred, average='weighted', zero_division=0), 4),
            "confusion_matrix":   confusion_matrix(y_te, y_pred).tolist(),
            "inference_time_ms":  inf_ms
        }
        print(f"{name:25s} F1={results[name]['f1_score']:.4f}  Inf={inf_ms}ms")
        joblib.dump(model, MODEL_DIR / f"{name}.joblib")

    joblib.dump(scaler, MODEL_DIR / "scaler.joblib")
    joblib.dump(le,     MODEL_DIR / "label_encoder.joblib")

    best = max(results, key=lambda k: results[k]['f1_score'])
    results['best_model'] = best
    print(f"\nModel terbaik: {best}")

    with open(MODEL_DIR / "evaluation_results.json", "w") as f:
        json.dump(results, f, indent=2)

    return results

if __name__ == "__main__":
    train_all("../../dataset/processed/dataset_final.csv")
```

### Step 5.2 — Jalankan training

```bash
cd ml-service
.venv\Scripts\activate
python app/ml/trainer.py
# Output: metrics tiap model + .joblib tersimpan di app/ml/models/
```

### Step 5.3 — Buat predictor.py

```python
# ml-service/app/ml/predictor.py
import joblib, json, numpy as np, time
from pathlib import Path

MODEL_DIR = Path(__file__).parent / "models"
FEATURES  = ['distance_face','distance_room','temperature',
              'humidity','presence','hour','session_duration']

_scaler = _le = _best = None
_models = {}

def load_models():
    global _scaler, _le, _best, _models
    _scaler = joblib.load(MODEL_DIR / "scaler.joblib")
    _le     = joblib.load(MODEL_DIR / "label_encoder.joblib")
    results_path = MODEL_DIR / "evaluation_results.json"
    _best   = "random_forest"
    if results_path.exists():
        with open(results_path) as f:
            _best = json.load(f).get('best_model', 'random_forest')
    for name in ["naive_bayes","logistic_regression","svm","random_forest"]:
        p = MODEL_DIR / f"{name}.joblib"
        if p.exists(): _models[name] = joblib.load(p)

def predict(features: dict) -> dict:
    if not _models: load_models()
    X  = np.array([[features[f] for f in FEATURES]])
    Xs = _scaler.transform(X)
    all_preds = {}
    for name, model in _models.items():
        t0      = time.time()
        enc     = model.predict(Xs)[0]
        inf_ms  = round((time.time()-t0)*1000, 2)
        proba   = model.predict_proba(Xs)[0]
        label   = _le.inverse_transform([enc])[0]
        conf    = round(float(proba[enc]), 4)
        all_preds[name] = {"label": label, "confidence": conf, "inference_ms": inf_ms}

    best = all_preds[_best]
    return {
        "label":          best["label"],
        "confidence":     best["confidence"],
        "model_used":     _best,
        "recommendation": get_recommendation(best["label"], features),
        "all_models":     all_preds
    }

def get_recommendation(label: str, f: dict) -> str:
    if label == "optimal":
        return "Kondisi kamar sangat nyaman. Tetap semangat!"
    elif label == "degraded":
        parts = ["Kondisi kamar mulai tidak nyaman."]
        if f.get('temperature', 0) > 27: parts.append("Suhu mulai tinggi, pertimbangkan nyalakan kipas.")
        if f.get('humidity', 0) > 60:    parts.append("Kelembaban cukup tinggi.")
        if 0 < f.get('distance_face', 100) < 50: parts.append("Postur mulai bungkuk, tegakkan badan.")
        return " ".join(parts)
    else:
        parts = ["Kondisi kamar kritis!"]
        if f.get('temperature', 0) > 32:           parts.append("Suhu sangat tinggi, segera nyalakan pendingin.")
        if f.get('humidity', 0) > 75:               parts.append("Kelembaban berbahaya.")
        if 0 < f.get('distance_face', 100) < 35:   parts.append("Postur sangat buruk, segera tegakkan badan.")
        if f.get('session_duration', 0) > 120:     parts.append("Sudah terlalu lama duduk, istirahatlah sekarang.")
        return " ".join(parts)
```

---

## BATCH 06 — FastAPI ML Service (Lokal)

### Step 6.1 — Buat main.py

```python
# ml-service/app/main.py
import os
from fastapi import FastAPI, HTTPException, Security
from fastapi.security.api_key import APIKeyHeader
from fastapi.middleware.cors import CORSMiddleware
from contextlib import asynccontextmanager
from .ml.predictor import load_models

API_KEY        = os.getenv("API_KEY", "dev-key-lokal")
api_key_header = APIKeyHeader(name="X-API-Key", auto_error=False)

def verify_key(key: str = Security(api_key_header)):
    if key != API_KEY:
        raise HTTPException(status_code=403, detail="Invalid API Key")
    return key

@asynccontextmanager
async def lifespan(app: FastAPI):
    load_models()
    print("✅ Models loaded.")
    yield

app = FastAPI(title="Ayumi ML Service", version="1.0.0", lifespan=lifespan)
app.add_middleware(CORSMiddleware, allow_origins=["*"],
                   allow_methods=["*"], allow_headers=["*"])

from .routers import predict, control, history, models as models_router
app.include_router(predict.router,       prefix="/api", tags=["predict"])
app.include_router(control.router,       prefix="/api", tags=["control"])
app.include_router(history.router,       prefix="/api", tags=["history"])
app.include_router(models_router.router, prefix="/api", tags=["models"])

@app.get("/")
def health():
    return {"status": "ok", "service": "Ayumi ML Service v1.0.0"}
```

### Step 6.2 — Buat predict.py router

```python
# ml-service/app/routers/predict.py
from fastapi import APIRouter, Depends
from pydantic import BaseModel
from ..ml.predictor import predict as ml_predict
from ..firebase.client import get_latest_sensor, write_prediction
from ..main import verify_key

router = APIRouter()

class SensorInput(BaseModel):
    distance_face:    float
    distance_room:    float
    temperature:      float
    humidity:         float
    presence:         int
    hour:             int
    session_duration: int = 0

@router.post("/predict")
def predict(data: SensorInput, _=Depends(verify_key)):
    result = ml_predict(data.model_dump())
    write_prediction(result)
    return result

@router.get("/room-status")
def room_status(_=Depends(verify_key)):
    sensor = get_latest_sensor()
    if not sensor:
        return {"error": "Tidak ada data sensor. Pastikan NodeMCU menyala."}
    result = ml_predict(sensor)
    result["sensor"] = sensor
    write_prediction(result)
    return result
```

### Step 6.3 — Buat control.py router

```python
# ml-service/app/routers/control.py
from fastapi import APIRouter, Depends
from pydantic import BaseModel
from ..firebase.client import write_command
from ..main import verify_key

router = APIRouter()

class ControlInput(BaseModel):
    device: str   # "relay", "servo", "mode"
    action: str   # "ON"/"OFF" untuk relay, "0"/"90"/"180" untuk servo, "study"/"normal" untuk mode

@router.post("/control")
def control(data: ControlInput, _=Depends(verify_key)):
    if data.device == "relay":
        write_command("/commands/relay/status", data.action)
        return {"message": f"Relay {data.action}", "device": "relay", "action": data.action}
    elif data.device == "servo":
        angle = int(data.action)
        write_command("/commands/servo/angle", angle)
        return {"message": f"Servo → {angle}°", "device": "servo", "action": angle}
    elif data.device == "mode":
        write_command("/system/mode", data.action)
        servo_angle = 45 if data.action == "study" else 0
        write_command("/commands/servo/angle", servo_angle)
        return {"message": f"Mode {data.action} aktif", "device": "mode", "action": data.action}
    else:
        return {"error": f"Device tidak dikenal: {data.device}"}
```

### Step 6.4 — Buat firebase/client.py

```python
# ml-service/app/firebase/client.py
import firebase_admin, os, json
from firebase_admin import credentials, db
from pathlib import Path

_initialized = False

def init_firebase():
    global _initialized
    if _initialized: return

    sa_json = os.getenv("FIREBASE_SERVICE_ACCOUNT")
    if sa_json:
        cred = credentials.Certificate(json.loads(sa_json))
    else:
        cred = credentials.Certificate(
            str(Path(__file__).parent / "service_account.json"))

    firebase_admin.initialize_app(cred, {
        'databaseURL': os.getenv('FIREBASE_URL',
            'https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app')
    })
    _initialized = True

def get_latest_sensor() -> dict | None:
    init_firebase()
    return db.reference('/sensor/latest').get()

def write_prediction(data: dict):
    init_firebase()
    db.reference('/prediction/latest').set(data)

def write_command(path: str, value):
    init_firebase()
    db.reference(path).set(value)
```

### Step 6.5 — Test lokal

```bash
cd ml-service
.venv\Scripts\activate
uvicorn app.main:app --reload --port 8000
# Buka http://localhost:8000/docs
# Test POST /api/predict dengan body:
# {"distance_face":60,"distance_room":150,"temperature":28,
#  "humidity":65,"presence":1,"hour":20,"session_duration":30}
```

---

## BATCH 07 — Deploy FastAPI ke Hugging Face Spaces

### Step 7.1 — Buat Dockerfile

```dockerfile
# ml-service/Dockerfile
FROM python:3.11-slim
WORKDIR /app
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt
COPY app/ ./app/
EXPOSE 7860
CMD ["uvicorn", "app.main:app", "--host", "0.0.0.0", "--port", "7860"]
```

### Step 7.2 — Buat HF Space

1. Buka [huggingface.co/new-space](https://huggingface.co/new-space)
2. Isi: Owner: risuunava | Name: `smart-room-ayumi-ml` | SDK: **Docker** | Visibility: Public
3. Klik **Create Space**

### Step 7.3 — Push ke HF Space

```bash
git clone https://huggingface.co/spaces/risuunava/smart-room-ayumi-ml hf-deploy
cd hf-deploy

# Copy file (tanpa service_account.json dan .joblib)
xcopy ..\ml-service\app app\ /E /I      # Windows
copy ..\ml-service\requirements.txt .
copy ..\ml-service\Dockerfile .

git add .
git commit -m "feat: deploy FastAPI ML service"
git push
```

### Step 7.4 — Set Secrets di HF Spaces

Di halaman Space → **Settings → Repository secrets:**

```
API_KEY                    → generate: python -c "import secrets; print(secrets.token_hex(32))"
FIREBASE_URL               → https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app
FIREBASE_SERVICE_ACCOUNT   → isi JSON service_account.json (copy paste seluruh isinya)
```

### Step 7.5 — Push model .joblib ke HF Space

```bash
# Setelah training selesai (Batch 05), push model ke HF Space
cd hf-deploy
mkdir -p app/ml/models
copy ..\ml-service\app\ml\models\*.joblib app\ml\models\

git add app/ml/models/
git commit -m "feat: add trained ML models"
git push
```

### Step 7.6 — Verifikasi

```bash
curl https://risuunava-smart-room-ayumi-ml.hf.space/
# {"status": "ok", ...}

curl -H "X-API-Key: YOUR_KEY" \
  https://risuunava-smart-room-ayumi-ml.hf.space/api/room-status
```

---

## BATCH 08 — Ekstensi Ayumi: Perintah IoT

### Step 8.1 — Buat config.py (tidak di-commit)

```python
# ayumi-extension/config.py
API_BASE_URL = "https://risuunava-smart-room-ayumi-ml.hf.space"
API_KEY      = "api_key_dari_hf_secrets"
FIREBASE_URL = "https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app"
```

### Step 8.2 — Buat room_commands.py

```python
# ayumi-extension/room_commands.py
import httpx
from config import API_BASE_URL, API_KEY

HEADERS = {"X-API-Key": API_KEY}
TIMEOUT = 10

def get_room_status() -> str:
    try:
        r    = httpx.get(f"{API_BASE_URL}/api/room-status", headers=HEADERS, timeout=TIMEOUT)
        data = r.json()
        label = data.get("label", "tidak diketahui")
        rec   = data.get("recommendation", "")
        s     = data.get("sensor", {})
        temp  = s.get("temperature", "?")
        hum   = s.get("humidity", "?")
        return f"Kondisi kamar saat ini {label}. Suhu {temp} derajat, kelembaban {hum} persen. {rec}"
    except Exception as e:
        return f"Maaf, tidak bisa ambil status kamar. {str(e)}"

def control_relay(state: str) -> str:
    try:
        r = httpx.post(f"{API_BASE_URL}/api/control", headers=HEADERS,
                       json={"device": "relay", "action": state}, timeout=TIMEOUT)
        return f"Oke, kipas sudah {'saya nyalakan' if state == 'ON' else 'saya matikan'}."
    except:
        return "Maaf, perintah gagal dikirim."

def set_mode(mode: str) -> str:
    try:
        httpx.post(f"{API_BASE_URL}/api/control", headers=HEADERS,
                   json={"device": "mode", "action": mode}, timeout=TIMEOUT)
        label = "belajar" if mode == "study" else "santai"
        return f"Mode {label} sudah aktif."
    except:
        return "Terjadi kesalahan saat mengubah mode."
```

### Step 8.3 — Modifikasi ayumi_app.py

Copy `ayumi_app.py` dari `my-ayumi` ke folder `ayumi-extension/`, lalu tambahkan di fungsi `handle_command()`:

```python
# Tambahkan import di atas file
from room_commands import get_room_status, control_relay, set_mode

# Tambahkan di dalam handle_command(text) sebelum return/else default
IOT_COMMANDS = {
    "kondisi kamar":  lambda: get_room_status(),
    "status kamar":   lambda: get_room_status(),
    "suhu sekarang":  lambda: get_room_status(),
    "kamar aman":     lambda: get_room_status(),
    "nyalain kipas":  lambda: control_relay("ON"),
    "hidupkan kipas": lambda: control_relay("ON"),
    "matiin kipas":   lambda: control_relay("OFF"),
    "matikan kipas":  lambda: control_relay("OFF"),
    "mode belajar":   lambda: set_mode("study"),
    "mode santai":    lambda: set_mode("relax"),
}

text_lower = text.lower()
for keyword, handler in IOT_COMMANDS.items():
    if keyword in text_lower:
        response = handler()
        speak(response)   # fungsi TTS yang sudah ada di Ayumi
        return
```

### Step 8.4 — Test Ayumi + IoT

```bash
cd ayumi-extension
.venv\Scripts\activate
python ayumi_app.py
# Ucapkan: "Ayumi, kondisi kamar gimana?"
```

---

## BATCH 09 — Next.js Dashboard: Setup & Halaman Utama

### Step 9.1 — Buat .env.local

```env
NEXT_PUBLIC_FIREBASE_API_KEY=xxx
NEXT_PUBLIC_FIREBASE_AUTH_DOMAIN=smart-room-ayumi.firebaseapp.com
NEXT_PUBLIC_FIREBASE_DATABASE_URL=https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app
NEXT_PUBLIC_FIREBASE_PROJECT_ID=smart-room-ayumi
NEXT_PUBLIC_FIREBASE_MESSAGING_SENDER_ID=xxx
NEXT_PUBLIC_FIREBASE_APP_ID=xxx
NEXT_PUBLIC_ML_API_URL=https://risuunava-smart-room-ayumi-ml.hf.space
NEXT_PUBLIC_API_KEY=api_key_dari_hf_secrets
```

### Step 9.2 — Firebase client

```typescript
// dashboard/src/lib/firebase.ts
import { initializeApp, getApps } from "firebase/app";
import { getDatabase } from "firebase/database";

const cfg = {
  apiKey:            process.env.NEXT_PUBLIC_FIREBASE_API_KEY,
  authDomain:        process.env.NEXT_PUBLIC_FIREBASE_AUTH_DOMAIN,
  databaseURL:       process.env.NEXT_PUBLIC_FIREBASE_DATABASE_URL,
  projectId:         process.env.NEXT_PUBLIC_FIREBASE_PROJECT_ID,
  messagingSenderId: process.env.NEXT_PUBLIC_FIREBASE_MESSAGING_SENDER_ID,
  appId:             process.env.NEXT_PUBLIC_FIREBASE_APP_ID,
};

const app = getApps().length === 0 ? initializeApp(cfg) : getApps()[0];
export const db = getDatabase(app);
```

### Step 9.3 — Types

```typescript
// dashboard/src/types/sensor.ts
export type ConditionLabel = "optimal" | "degraded" | "critical";

export interface SensorData {
  distance_face: number;
  distance_room: number;
  temperature:   number;
  humidity:      number;
  presence:      boolean;
  timestamp:     number;
}

export interface Prediction {
  label:          ConditionLabel;
  confidence:     number;
  model_used:     string;
  recommendation: string;
}
```

### Step 9.4 — Halaman utama (/)

```typescript
// dashboard/src/app/page.tsx
"use client";
import { useEffect, useState } from "react";
import { ref, onValue } from "firebase/database";
import { db } from "@/lib/firebase";
import type { SensorData, Prediction, ConditionLabel } from "@/types/sensor";

const LABEL_STYLE: Record<ConditionLabel, string> = {
  optimal:  "bg-emerald-900/40 text-emerald-300 border-emerald-700",
  degraded: "bg-yellow-900/40 text-yellow-300 border-yellow-700",
  critical: "bg-red-900/40 text-red-300 border-red-700",
};

const LABEL_ID: Record<ConditionLabel, string> = {
  optimal: "Optimal", degraded: "Perlu Perhatian", critical: "Kritis",
};

export default function Dashboard() {
  const [sensor, setSensor] = useState<SensorData | null>(null);
  const [pred,   setPred]   = useState<Prediction | null>(null);

  useEffect(() => {
    const u1 = onValue(ref(db, "/sensor/latest"),     s => setSensor(s.val()));
    const u2 = onValue(ref(db, "/prediction/latest"), s => setPred(s.val()));
    return () => { u1(); u2(); };
  }, []);

  const cards = [
    { label: "Suhu",         value: sensor ? `${sensor.temperature.toFixed(1)}°C` : "—" },
    { label: "Kelembaban",   value: sensor ? `${sensor.humidity.toFixed(0)}%`      : "—" },
    { label: "Jarak wajah",  value: sensor ? `${sensor.distance_face.toFixed(0)} cm` : "—" },
    { label: "Ada di kamar", value: sensor ? (sensor.presence ? "Ya" : "Tidak")    : "—" },
  ];

  return (
    <main className="min-h-screen bg-gray-950 text-white p-6 max-w-3xl mx-auto">
      <div className="flex items-center justify-between mb-6">
        <h1 className="text-xl font-medium">Smart Room Ayumi</h1>
        {pred && (
          <span className={`text-xs px-3 py-1 rounded-full border ${LABEL_STYLE[pred.label]}`}>
            {LABEL_ID[pred.label]} · {(pred.confidence * 100).toFixed(0)}%
          </span>
        )}
      </div>

      <div className="grid grid-cols-2 gap-3 mb-5">
        {cards.map(c => (
          <div key={c.label} className="bg-gray-900 border border-gray-800 rounded-xl p-4">
            <p className="text-xs text-gray-500 mb-1">{c.label}</p>
            <p className="text-2xl font-medium">{c.value}</p>
          </div>
        ))}
      </div>

      {pred?.recommendation && (
        <div className="bg-gray-900 border border-gray-800 rounded-xl p-4 mb-4">
          <p className="text-xs text-gray-500 mb-1">Rekomendasi Ayumi</p>
          <p className="text-sm text-gray-300 leading-relaxed">{pred.recommendation}</p>
        </div>
      )}

      {pred && (
        <p className="text-xs text-gray-600 text-center">
          Model: {pred.model_used.replace(/_/g, ' ')}
        </p>
      )}
    </main>
  );
}
```

---

## BATCH 10 — Dashboard Lanjutan + Deploy Vercel

### Step 10.1 — Halaman /control

```typescript
// dashboard/src/app/control/page.tsx
"use client";
import { useState } from "react";

const API = process.env.NEXT_PUBLIC_ML_API_URL!;
const KEY = process.env.NEXT_PUBLIC_API_KEY!;

async function sendControl(device: string, action: string) {
  const r = await fetch(`${API}/api/control`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-API-Key": KEY },
    body: JSON.stringify({ device, action }),
  });
  return r.json();
}

export default function ControlPage() {
  const [msg, setMsg] = useState("");
  const act = async (device: string, action: string) => {
    setMsg("Mengirim...");
    const res = await sendControl(device, action);
    setMsg(res.message || "Berhasil");
  };

  const buttons = [
    { label: "Kipas ON",          device: "relay", action: "ON",    color: "bg-emerald-900 hover:bg-emerald-800" },
    { label: "Kipas OFF",         device: "relay", action: "OFF",   color: "bg-red-900 hover:bg-red-800" },
    { label: "Mode Belajar",      device: "mode",  action: "study", color: "bg-blue-900 hover:bg-blue-800" },
    { label: "Mode Normal",       device: "mode",  action: "normal",color: "bg-gray-700 hover:bg-gray-600" },
  ];

  return (
    <main className="min-h-screen bg-gray-950 text-white p-6 max-w-md mx-auto">
      <h1 className="text-xl font-medium mb-6">Kontrol Perangkat</h1>
      <div className="grid grid-cols-2 gap-3 mb-4">
        {buttons.map(b => (
          <button key={b.label} onClick={() => act(b.device, b.action)}
            className={`${b.color} rounded-xl p-4 text-left transition-colors`}>
            <p className="text-sm font-medium">{b.label}</p>
          </button>
        ))}
      </div>
      {msg && <p className="text-sm text-gray-400 text-center">{msg}</p>}
    </main>
  );
}
```

### Step 10.2 — Halaman /models

```typescript
// dashboard/src/app/models/page.tsx
"use client";
import { useEffect, useState } from "react";

export default function ModelsPage() {
  const [results, setResults] = useState<Record<string, any> | null>(null);

  useEffect(() => {
    fetch(`${process.env.NEXT_PUBLIC_ML_API_URL}/api/models/compare`, {
      headers: { "X-API-Key": process.env.NEXT_PUBLIC_API_KEY! }
    }).then(r => r.json()).then(setResults);
  }, []);

  const models = results
    ? Object.entries(results).filter(([k]) => k !== "best_model")
    : [];
  const best = results?.best_model;

  return (
    <main className="min-h-screen bg-gray-950 text-white p-6">
      <h1 className="text-xl font-medium mb-2">Perbandingan Model ML</h1>
      {best && <p className="text-sm text-emerald-400 mb-5">Model terpilih: <strong>{best}</strong></p>}
      <div className="overflow-x-auto">
        <table className="w-full text-sm border-collapse">
          <thead>
            <tr className="border-b border-gray-800">
              {["Model","Accuracy","Precision","Recall","F1","Inf (ms)"].map(h => (
                <th key={h} className="text-left py-2 px-3 text-gray-500 font-normal">{h}</th>
              ))}
            </tr>
          </thead>
          <tbody>
            {models.map(([name, m]) => (
              <tr key={name} className={`border-b border-gray-900 ${name === best ? "text-emerald-300" : ""}`}>
                <td className="py-2 px-3 font-medium">{name.replace(/_/g," ")}</td>
                <td className="py-2 px-3">{(m.accuracy*100).toFixed(1)}%</td>
                <td className="py-2 px-3">{(m.precision*100).toFixed(1)}%</td>
                <td className="py-2 px-3">{(m.recall*100).toFixed(1)}%</td>
                <td className="py-2 px-3 font-medium">{(m.f1_score*100).toFixed(1)}%</td>
                <td className="py-2 px-3">{m.inference_time_ms}</td>
              </tr>
            ))}
          </tbody>
        </table>
      </div>
    </main>
  );
}
```

### Step 10.3 — Deploy ke Vercel

```bash
cd dashboard
npm i -g vercel
vercel login
vercel --prod

# Set env variables di Vercel Dashboard:
# vercel.com → project → Settings → Environment Variables
# Masukkan semua variabel dari .env.local
```

---

## BATCH 11 — Integrasi End-to-End & Pengujian

### Step 11.1 — Checklist integrasi

```
□ NodeMCU kirim data → Firebase /sensor/latest (cek Firebase Console)
□ FastAPI baca Firebase → prediksi → tulis /prediction/latest
□ Next.js dashboard update live dari Firebase
□ Ayumi "kondisi kamar" → FastAPI → jawaban TTS
□ Ayumi "nyalain kipas" → FastAPI → Firebase → NodeMCU → relay ON
□ TTP223 sentuh → mode belajar → servo 45° → OLED update
□ Label critical → buzzer 3x + servo 180° + Ayumi alert
□ Dashboard /models tampilkan F1-score 4 model
□ Dashboard /control tombol relay berfungsi
```

### Step 11.2 — Test case fungsional

| TC | Skenario | Expected | Status |
|----|----------|----------|--------|
| TC-01 | NodeMCU upload sensor | Muncul di Firebase < 5 detik | |
| TC-02 | POST /api/predict | Response JSON valid dengan label | |
| TC-03 | "nyalain kipas" via Ayumi | Relay ON < 3 detik | |
| TC-04 | Kondisi critical | Buzzer 3x + servo 180° | |
| TC-05 | Dashboard live update | Card update < 10 detik | |
| TC-06 | Sentuh TTP223 | Mode belajar aktif | |
| TC-07 | WiFi NodeMCU terputus | Reconnect < 30 detik | |
| TC-08 | Retrain dari /models | Metrics baru tampil | |

### Step 11.3 — Ukur latensi

```python
# docs/latency_test.py
import time, httpx, statistics

API = "https://risuunava-smart-room-ayumi-ml.hf.space"
KEY = "api_key_kamu"

times = []
for i in range(50):
    t0 = time.time()
    httpx.post(f"{API}/api/predict",
        headers={"X-API-Key": KEY},
        json={"distance_face":60,"distance_room":150,
              "temperature":28,"humidity":65,
              "presence":1,"hour":20,"session_duration":30})
    times.append((time.time()-t0)*1000)

print(f"Rata-rata : {statistics.mean(times):.1f} ms")
print(f"Median    : {statistics.median(times):.1f} ms")
print(f"Min / Max : {min(times):.1f} / {max(times):.1f} ms")
```

---

## BATCH 12 — SUS Evaluation, Dokumentasi & Final

### Step 12.1 — SUS Form (Google Form)

10 pernyataan SUS dalam Bahasa Indonesia, skala 1–5:

1. Saya pikir saya ingin sering menggunakan sistem ini
2. Saya rasa sistem ini terlalu kompleks
3. Saya pikir sistem ini mudah digunakan
4. Saya membutuhkan bantuan orang teknis untuk menggunakan sistem ini
5. Saya rasa berbagai fungsi dalam sistem ini terintegrasi dengan baik
6. Saya rasa terlalu banyak ketidakkonsistenan dalam sistem ini
7. Saya bayangkan kebanyakan orang akan belajar menggunakan sistem ini dengan sangat cepat
8. Saya rasa sistem ini sangat rumit untuk digunakan
9. Saya sangat percaya diri menggunakan sistem ini
10. Saya perlu belajar banyak hal sebelum bisa menggunakan sistem ini

**Rumus SUS:**
```
Skor = ((X1-1)+(5-X2)+(X3-1)+(5-X4)+(X5-1)+(5-X6)+(X7-1)+(5-X8)+(X9-1)+(5-X10)) × 2.5
Target: ≥ 70
```

### Step 12.2 — Final commit

```bash
git add .
git commit -m "feat: Smart Room Ayumi v1.0.0 — complete system"
git tag v1.0.0
git push origin main --tags
```

### Step 12.3 — Checklist sebelum sidang

```
□ FastAPI berjalan di HF Spaces (cek URL /health)
□ Dashboard Next.js live di Vercel
□ NodeMCU stabil kirim data 24 jam tanpa restart
□ Ayumi merespons semua perintah IoT
□ Dataset final tersimpan (min 600 baris, distribusi label seimbang)
□ Confusion matrix 4 model tersimpan di evaluation_results.json
□ SUS evaluation selesai (min 10 responden)
□ Latensi end-to-end < 3 detik (tercatat di laporan)
□ README.md lengkap + screenshot dashboard + video demo
□ TIDAK ADA credentials ter-expose di GitHub (cek dengan: git log --all -p | grep -i "password\|secret\|key")
□ Bab 4 skripsi menggunakan data nyata dari sistem
```

---

## Catatan Penting

> **Pin RX/TX:** Relay dan Buzzer yang terhubung ke GPIO3 (RX) dan GPIO1 (TX) harus **dilepas setiap kali upload firmware**. Ini perilaku normal NodeMCU — pin RX/TX dipakai untuk komunikasi serial saat upload.

> **Servo di D4 (GPIO2):** GPIO2 adalah pin LED bawaan NodeMCU. Saat servo aktif, LED bawaan mungkin berkedip — ini normal dan tidak mempengaruhi fungsi servo.

> **HF Spaces sleep:** Jika tidak ada request dalam waktu lama, HF Spaces bisa masuk mode sleep. NodeMCU yang kirim data tiap 5 detik sudah cukup untuk mencegah ini selama NodeMCU menyala.

> **Urutan paralel yang aman:** Batch 09–10 (dashboard) bisa dikerjakan bersamaan dengan Batch 06–07 (FastAPI) karena keduanya hanya butuh Firebase yang sudah siap di Batch 01.

---

*PLAN.md v2.0.0 — Smart Room Assistant Ayumi | NodeMCU ESP8266 | Juni 2026*