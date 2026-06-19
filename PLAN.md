# PLAN.md — Implementation Plan
## Smart Room Assistant "Ayumi" — Voice + IoT + ML

**Versi:** 1.0.0  
**Tanggal:** Juni 2026  
**Referensi:** PRD.md v1.0.0

> Setiap batch bisa dikerjakan 1–3 hari. Ikuti urutan — batch berikutnya bergantung pada batch sebelumnya. Perintah diasumsikan dijalankan di VSCode terminal (bash/PowerShell) kecuali disebutkan Arduino IDE.

---

## Ringkasan Batch

| Batch | Nama | Tools |
|-------|------|-------|
| 01 | Setup environment & repository | VSCode, Git, GitHub |
| 02 | Wiring hardware & test sensor dasar | Arduino IDE |
| 03 | Firmware ESP8266 lengkap + Firebase | Arduino IDE |
| 04 | Data collection script | VSCode (Python) |
| 05 | ML pipeline — training & evaluasi | VSCode (Python) |
| 06 | FastAPI ML Service | VSCode (Python) |
| 07 | Deploy FastAPI ke Hugging Face Spaces | VSCode, Browser |
| 08 | Ekstensi Ayumi — perintah IoT | VSCode (Python) |
| 09 | Next.js dashboard — setup & halaman utama | VSCode (Next.js) |
| 10 | Next.js dashboard — halaman lanjutan | VSCode (Next.js) |
| 11 | Integrasi end-to-end & pengujian | Semua tools |
| 12 | SUS evaluation, dokumentasi & deploy final | VSCode, Browser |

---

## BATCH 01 — Setup Environment & Repository

### Tujuan
Menyiapkan semua environment development dan struktur repository GitHub.

### Prasyarat
- Git terinstall
- Node.js 20 LTS terinstall
- Python 3.11 terinstall
- VSCode terinstall dengan extension: Python, ESLint, Prettier, Arduino (Microsoft)
- Arduino IDE 2.x terinstall
- Akun GitHub (risuunava)
- Akun Firebase (Google)
- Akun Hugging Face
- Akun Vercel

---

### Step 1.1 — Buat repository GitHub

```bash
# Di GitHub.com, buat repository baru:
# Nama: smart-room-ayumi
# Visibility: Public
# Add README: Yes
# .gitignore: Python

# Clone ke lokal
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

Buat file `.gitignore` di root:

```
# Credentials — JANGAN pernah di-commit
firmware/smart_room_ayumi/config.h
ml-service/app/firebase/service_account.json
ml-service/.env
dashboard/.env.local
ayumi-extension/config.py

# Python
__pycache__/
*.py[cod]
*.egg-info/
.venv/
venv/
.env

# Node
node_modules/
.next/
.vercel/

# Model files (besar, generate ulang)
ml-service/app/ml/models/*.joblib

# Dataset raw (sensitif)
ml-service/dataset/raw/

# Misc
.DS_Store
*.log
Thumbs.db
```

### Step 1.4 — Setup Python virtual environment (ML Service)

```bash
cd ml-service
python -m venv .venv

# Windows
.venv\Scripts\activate

# Buat requirements.txt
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

### Step 1.5 — Setup Python virtual environment (Ayumi Extension)

```bash
cd ayumi-extension
python -m venv .venv
.venv\Scripts\activate   # Windows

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
# Jawab: Yes untuk semua

# Install dependencies tambahan
npm install recharts firebase
npm install -D @types/node

cd ..
```

### Step 1.7 — Setup Firebase project

1. Buka [console.firebase.google.com](https://console.firebase.google.com)
2. Klik **Add project** → nama: `smart-room-ayumi`
3. Disable Google Analytics (tidak perlu)
4. Setelah project dibuat → klik **Realtime Database** di sidebar
5. Klik **Create Database** → pilih lokasi Asia (Singapore) → **Start in test mode**
6. Salin URL database: `https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app`

**Buat Service Account untuk FastAPI:**
1. Project Settings → Service Accounts
2. Klik **Generate new private key**
3. Simpan sebagai `ml-service/app/firebase/service_account.json` (sudah di .gitignore)

**Buat Web App untuk Next.js:**
1. Project Settings → General → Your apps → klik ikon Web `</>`
2. Nickname: `ayumi-dashboard`
3. Salin firebaseConfig object → simpan untuk `.env.local`

### Step 1.8 — Setup Arduino IDE

1. Buka Arduino IDE 2.x
2. File → Preferences → Additional board manager URLs:
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
3. Tools → Board → Boards Manager → cari `esp8266` → install `esp8266 by ESP8266 Community` v3.1.2
4. Buka Library Manager (Ctrl+Shift+I), install satu per satu:
   - `ArduinoJson` by Benoit Blanchon (v6.21.5)
   - `Firebase ESP8266 Client` by Mobizt (v4.4.14)
   - `DHT sensor library` by Adafruit (v1.4.6)
   - `Adafruit SSD1306` (v2.5.10) — akan otomatis install Adafruit GFX
   - `ESP8266Servo` (v0.4.0)
   - `NewPing` by Tim Eckel (v1.9.7)

### Step 1.9 — Commit awal

```bash
git add .
git commit -m "chore: initial project structure and environment setup"
git push origin main
```

---

## BATCH 02 — Wiring Hardware & Test Sensor Dasar

### Tujuan
Merangkai semua komponen dan memverifikasi setiap sensor/aktuator bekerja sebelum integrasi penuh.

### Prasyarat
- Batch 01 selesai
- Semua komponen hardware tersedia
- Power supply 5V eksternal tersedia

---

### Step 2.1 — Rangkai DHT11

Hubungkan DHT11 ke Wemos D1 Mini:
- VCC → 3.3V
- GND → GND
- DATA → D7 (GPIO13)
- Pasang resistor 10kΩ antara DATA dan VCC (pull-up)

**Test sketch di Arduino IDE:**

```cpp
// File: firmware/test_dht11/test_dht11.ino
#include <DHT.h>
#define DHTPIN 13
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  dht.begin();
}

void loop() {
  delay(2000);
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    Serial.println("DHT11 gagal baca!");
    return;
  }
  Serial.print("Suhu: "); Serial.print(t); Serial.print("°C  ");
  Serial.print("Kelembaban: "); Serial.print(h); Serial.println("%");
}
```

Upload → buka Serial Monitor 115200 → pastikan angka terbaca.

### Step 2.2 — Rangkai HC-SR04 x2

Hubungkan melalui voltage divider (1kΩ + 2kΩ) pada pin ECHO:

```
HC-SR04 ECHO (5V) → resistor 1kΩ → pin ECHO Wemos
                                   → resistor 2kΩ → GND
Titik tengah (antara 2 resistor) → pin D4 / D6 Wemos
```

**Test sketch:**

```cpp
// File: firmware/test_hcsr04/test_hcsr04.ino
#include <NewPing.h>
#define TRIG1 0   // D3
#define ECHO1 2   // D4
#define TRIG2 14  // D5
#define ECHO2 12  // D6
#define MAX_DIST 400

NewPing sonar1(TRIG1, ECHO1, MAX_DIST);
NewPing sonar2(TRIG2, ECHO2, MAX_DIST);

void setup() { Serial.begin(115200); }

void loop() {
  delay(500);
  float d1 = sonar1.ping_cm();
  float d2 = sonar2.ping_cm();
  Serial.print("Sensor 1 (wajah): "); Serial.print(d1); Serial.println(" cm");
  Serial.print("Sensor 2 (kamar): "); Serial.print(d2); Serial.println(" cm");
}
```

### Step 2.3 — Rangkai OLED

- VCC → 3.3V, GND → GND, SCL → D1 (GPIO5), SDA → D2 (GPIO4)

```cpp
// File: firmware/test_oled/test_oled.ino
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#define SCREEN_W 128
#define SCREEN_H 64
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

void setup() {
  Serial.begin(115200);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED tidak ditemukan!");
    for(;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("Ayumi Ready!");
  display.println("Smart Room v1.0");
  display.display();
}

void loop() {}
```

### Step 2.4 — Test Servo SG90

- VCC (merah) → 5V eksternal, GND (coklat) → GND common, Signal → D0 (GPIO16)

```cpp
// File: firmware/test_servo/test_servo.ino
#include <ESP8266Servo.h>
Servo myServo;

void setup() {
  Serial.begin(115200);
  myServo.attach(16); // D0
}

void loop() {
  Serial.println("Posisi 0 (idle)");
  myServo.write(0);
  delay(2000);
  Serial.println("Posisi 90 (degraded)");
  myServo.write(90);
  delay(2000);
  Serial.println("Posisi 180 (critical)");
  myServo.write(180);
  delay(2000);
}
```

### Step 2.5 — Test Relay dan Buzzer

```cpp
// File: firmware/test_relay_buzzer/test_relay_buzzer.ino
#define RELAY_PIN 3   // RX
#define BUZZ1_PIN 1   // TX
#define TTP_PIN   15  // D8

void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZ1_PIN, OUTPUT);
  pinMode(TTP_PIN, INPUT);
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZ1_PIN, LOW);
}

void loop() {
  // Test relay
  digitalWrite(RELAY_PIN, HIGH); delay(1000);
  digitalWrite(RELAY_PIN, LOW);  delay(1000);

  // Test buzzer 1 bip
  digitalWrite(BUZZ1_PIN, HIGH); delay(100);
  digitalWrite(BUZZ1_PIN, LOW);  delay(500);

  // Test TTP223
  if (digitalRead(TTP_PIN) == HIGH) {
    // 3 bip jika disentuh
    for(int i=0; i<3; i++) {
      digitalWrite(BUZZ1_PIN, HIGH); delay(100);
      digitalWrite(BUZZ1_PIN, LOW);  delay(100);
    }
  }
  delay(500);
}
```

---

## BATCH 03 — Firmware ESP8266 Lengkap + Firebase

### Tujuan
Firmware produksi yang membaca semua sensor, mengirim ke Firebase, dan merespons perintah dari Firebase.

---

### Step 3.1 — Buat config.h (credential — tidak di-commit)

```cpp
// firmware/smart_room_ayumi/config.h
#ifndef CONFIG_H
#define CONFIG_H

// WiFi
#define WIFI_SSID     "nama_wifi_kamu"
#define WIFI_PASSWORD "password_wifi_kamu"

// Firebase
#define FIREBASE_HOST "smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app"
#define FIREBASE_AUTH "database_secret_dari_firebase"  // Project Settings → Service Accounts → Database Secrets

// Interval
#define SENSOR_INTERVAL 5000   // ms — kirim sensor tiap 5 detik
#define CMD_INTERVAL    2000   // ms — cek perintah tiap 2 detik

#endif
```

> **Cara dapat FIREBASE_AUTH:** Firebase Console → Project Settings → Service Accounts → Database secrets → klik Show.

### Step 3.2 — Buat main sketch

```cpp
// firmware/smart_room_ayumi/smart_room_ayumi.ino
#include <ESP8266WiFi.h>
#include <FirebaseESP8266.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <NewPing.h>
#include <ESP8266Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"

// ========== PIN DEFINITIONS ==========
#define DHT_PIN     13   // D7
#define DHT_TYPE    DHT11
#define TRIG1       0    // D3
#define ECHO1       2    // D4
#define TRIG2       14   // D5
#define ECHO2       12   // D6
#define TTP_PIN     15   // D8
#define SERVO_PIN   16   // D0
#define RELAY_PIN   3    // RX
#define BUZZ1_PIN   1    // TX
#define MAX_DIST    400
#define SCREEN_W    128
#define SCREEN_H    64

// ========== OBJECTS ==========
DHT dht(DHT_PIN, DHT_TYPE);
NewPing sonar1(TRIG1, ECHO1, MAX_DIST);
NewPing sonar2(TRIG2, ECHO2, MAX_DIST);
Servo myServo;
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ========== VARIABLES ==========
unsigned long lastSensorTime = 0;
unsigned long lastCmdTime = 0;
bool relayState = false;

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZ1_PIN, OUTPUT);
  pinMode(TTP_PIN, INPUT);
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZ1_PIN, LOW);

  dht.begin();
  myServo.attach(SERVO_PIN);
  myServo.write(0);

  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED error");
  }
  showOLED("Connecting...", "");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nWiFi Connected: " + WiFi.localIP().toString());

  config.host = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  showOLED("Ayumi Ready", WiFi.localIP().toString().c_str());
  beep(1);
}

// ========== LOOP ==========
void loop() {
  unsigned long now = millis();

  // Kirim data sensor tiap SENSOR_INTERVAL
  if (now - lastSensorTime >= SENSOR_INTERVAL) {
    lastSensorTime = now;
    sendSensorData();
  }

  // Cek perintah dari Firebase tiap CMD_INTERVAL
  if (now - lastCmdTime >= CMD_INTERVAL) {
    lastCmdTime = now;
    checkCommands();
  }

  // Cek TTP223 sentuhan
  if (digitalRead(TTP_PIN) == HIGH) {
    toggleMode();
    delay(500); // debounce
  }
}

// ========== FUNCTIONS ==========
void sendSensorData() {
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();
  float dist1 = sonar1.ping_cm();
  float dist2 = sonar2.ping_cm();
  bool presence = (dist2 > 0 && dist2 < 200);

  if (isnan(temp) || isnan(hum)) return;

  FirebaseJson json;
  json.set("temperature", temp);
  json.set("humidity", hum);
  json.set("distance_face", dist1);
  json.set("distance_room", dist2);
  json.set("presence", presence);
  json.set("timestamp/.sv", "timestamp");

  if (Firebase.setJSON(fbdo, "/sensor/latest", json)) {
    Serial.println("Sensor uploaded OK");
    updateOLEDSensor(temp, hum, dist1);
  } else {
    Serial.println("Upload error: " + fbdo.errorReason());
  }

  // Simpan ke history dengan key waktu
  String histKey = "/sensor/history/" + String(millis());
  Firebase.setJSON(fbdo, histKey, json);
}

void checkCommands() {
  // Cek relay
  if (Firebase.getString(fbdo, "/commands/relay/status")) {
    String relayCmd = fbdo.stringData();
    if (relayCmd == "ON" && !relayState) {
      digitalWrite(RELAY_PIN, HIGH);
      relayState = true;
      Serial.println("Relay ON");
    } else if (relayCmd == "OFF" && relayState) {
      digitalWrite(RELAY_PIN, LOW);
      relayState = false;
      Serial.println("Relay OFF");
    }
  }

  // Cek servo
  if (Firebase.getInt(fbdo, "/commands/servo/angle")) {
    int angle = fbdo.intData();
    myServo.write(angle);
    Serial.println("Servo → " + String(angle) + "°");
  }

  // Cek prediksi terbaru untuk feedback
  if (Firebase.getString(fbdo, "/prediction/latest/label")) {
    String label = fbdo.stringData();
    handlePredictionFeedback(label);
  }
}

void handlePredictionFeedback(String label) {
  static String lastLabel = "";
  if (label == lastLabel) return; // Jangan repeat jika sama
  lastLabel = label;

  if (label == "optimal") {
    myServo.write(0);
  } else if (label == "degraded") {
    myServo.write(90);
    beep(1);
  } else if (label == "critical") {
    myServo.write(180);
    beep(3);
  }
}

void toggleMode() {
  // Toggle antara mode normal dan belajar
  static bool studyMode = false;
  studyMode = !studyMode;

  if (studyMode) {
    myServo.write(45);
    showOLED("Mode Belajar", "Timer: 45 mnt");
    Firebase.setString(fbdo, "/system/mode", "study");
    beep(2);
  } else {
    myServo.write(0);
    showOLED("Mode Normal", "");
    Firebase.setString(fbdo, "/system/mode", "normal");
    beep(1);
  }
}

void beep(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZ1_PIN, HIGH);
    delay(150);
    digitalWrite(BUZZ1_PIN, LOW);
    delay(150);
  }
}

void showOLED(const char* line1, const char* line2) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println(line1);
  display.setCursor(0, 16);
  display.println(line2);
  display.display();
}

void updateOLEDSensor(float temp, float hum, float dist) {
  char buf1[20], buf2[20];
  snprintf(buf1, sizeof(buf1), "T:%.1fC H:%.0f%%", temp, hum);
  snprintf(buf2, sizeof(buf2), "Jarak: %.0f cm", dist);
  showOLED(buf1, buf2);
}
```

### Step 3.3 — Upload dan verifikasi

1. Hubungkan Wemos D1 Mini ke PC via USB
2. Arduino IDE → Tools → Board: `LOLIN(WeMos) D1 R2 & mini`
3. Tools → Port: pilih COM port yang muncul
4. Upload (Ctrl+U)
5. Buka Serial Monitor (115200) → pastikan muncul "WiFi Connected" dan "Sensor uploaded OK"
6. Buka Firebase Console → Realtime Database → verifikasi data masuk ke `/sensor/latest`

---

## BATCH 04 — Data Collection Script

### Tujuan
Mengumpulkan dataset training dari sensor selama 3–5 hari.

---

### Step 4.1 — Buat script collection

```python
# ml-service/dataset/collect_data.py
import firebase_admin
from firebase_admin import credentials, db
import pandas as pd
import time
from datetime import datetime

cred = credentials.Certificate("../app/firebase/service_account.json")
firebase_admin.initialize_app(cred, {
    'databaseURL': 'https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app'
})

def auto_label(temp, hum, dist_face, presence, session_min=0):
    """
    Label otomatis berdasarkan rule threshold.
    Untuk validasi awal — review manual 10% sampel.
    """
    if not presence:
        return None  # Skip jika tidak ada orang

    critical = (
        temp > 32 or
        hum > 75 or
        (dist_face > 0 and dist_face < 35) or
        session_min > 120
    )
    degraded = (
        (27 < temp <= 32) or
        (60 < hum <= 75) or
        (35 <= dist_face <= 50) or
        (90 <= session_min <= 120)
    )

    if critical:
        return "critical"
    elif degraded:
        return "degraded"
    else:
        return "optimal"

def collect():
    ref = db.reference('/sensor/latest')
    rows = []
    session_start = None
    print("Mulai collect data... (Ctrl+C untuk stop)")

    while True:
        try:
            data = ref.get()
            if not data:
                time.sleep(5)
                continue

            temp     = data.get('temperature', 0)
            hum      = data.get('humidity', 0)
            d_face   = data.get('distance_face', 0)
            d_room   = data.get('distance_room', 0)
            presence = data.get('presence', False)
            hour     = datetime.now().hour

            # Hitung session duration
            if presence and session_start is None:
                session_start = datetime.now()
            elif not presence:
                session_start = None

            session_min = 0
            if presence and session_start:
                session_min = int((datetime.now() - session_start).seconds / 60)

            label = auto_label(temp, hum, d_face, presence, session_min)

            if label:  # Skip jika tidak ada orang
                row = {
                    'distance_face': round(d_face, 1),
                    'distance_room': round(d_room, 1),
                    'temperature': round(temp, 1),
                    'humidity': round(hum, 1),
                    'presence': int(presence),
                    'hour': hour,
                    'session_duration': session_min,
                    'label': label,
                    'collected_at': datetime.now().isoformat()
                }
                rows.append(row)
                print(f"[{hour:02d}:{datetime.now().minute:02d}] T:{temp:.1f} H:{hum:.0f}% D:{d_face:.0f}cm → {label}")

            # Simpan ke CSV setiap 100 baris
            if len(rows) % 100 == 0 and len(rows) > 0:
                df = pd.DataFrame(rows)
                df.to_csv(f"raw/data_{datetime.now().strftime('%Y%m%d')}.csv", index=False)
                print(f"  → Saved {len(rows)} rows")

            time.sleep(30)  # Ambil data tiap 30 detik

        except KeyboardInterrupt:
            df = pd.DataFrame(rows)
            df.to_csv(f"raw/data_final_{datetime.now().strftime('%Y%m%d_%H%M')}.csv", index=False)
            print(f"\nSelesai. Total: {len(rows)} baris")
            break

if __name__ == "__main__":
    collect()
```

### Step 4.2 — Jalankan collection

```bash
cd ml-service/dataset
python collect_data.py
# Biarkan berjalan selama 3–5 hari
# Atau jalankan di beberapa sesi berbeda
```

### Step 4.3 — Merge dan augmentasi data

```python
# ml-service/dataset/prepare_dataset.py
import pandas as pd
import numpy as np
import os
from pathlib import Path

# Merge semua file raw
raw_files = list(Path("raw").glob("*.csv"))
dfs = [pd.read_csv(f) for f in raw_files]
df = pd.concat(dfs, ignore_index=True)

print(f"Total baris: {len(df)}")
print(df['label'].value_counts())

# Drop duplikat dan baris tidak valid
df = df.drop_duplicates()
df = df[df['distance_face'] > 0]  # Hapus jika sensor gagal baca
df = df[df['temperature'] > 0]

# Augmentasi — Gaussian noise untuk memperbanyak data
def augment(df, n_copies=2, noise_std=0.5):
    augmented = [df]
    for _ in range(n_copies):
        noisy = df.copy()
        for col in ['distance_face', 'distance_room', 'temperature', 'humidity']:
            noisy[col] += np.random.normal(0, noise_std, len(noisy))
            noisy[col] = noisy[col].clip(lower=0)
        noisy['label'] = df['label']  # Pertahankan label asli
        augmented.append(noisy)
    return pd.concat(augmented, ignore_index=True)

df_aug = augment(df)
df_aug = df_aug.sample(frac=1, random_state=42).reset_index(drop=True)  # Shuffle

print(f"\nSetelah augmentasi: {len(df_aug)} baris")
print(df_aug['label'].value_counts())

df_aug.to_csv("processed/dataset_final.csv", index=False)
print("Disimpan ke processed/dataset_final.csv")
```

---

## BATCH 05 — ML Pipeline: Training & Evaluasi

### Tujuan
Training 4 model, evaluasi komparasi, simpan model terbaik.

---

### Step 5.1 — Buat trainer.py

```python
# ml-service/app/ml/trainer.py
import pandas as pd
import numpy as np
from sklearn.model_selection import train_test_split
from sklearn.preprocessing import StandardScaler, LabelEncoder
from sklearn.naive_bayes import GaussianNB
from sklearn.linear_model import LogisticRegression
from sklearn.svm import SVC
from sklearn.ensemble import RandomForestClassifier
from sklearn.metrics import (
    accuracy_score, precision_score, recall_score,
    f1_score, confusion_matrix, classification_report
)
import joblib
import time
import json
from pathlib import Path

FEATURES = ['distance_face', 'distance_room', 'temperature',
            'humidity', 'presence', 'hour', 'session_duration']
LABELS = ['optimal', 'degraded', 'critical']
MODEL_DIR = Path(__file__).parent / "models"
MODEL_DIR.mkdir(exist_ok=True)

def train_all(csv_path: str) -> dict:
    df = pd.read_csv(csv_path)
    df = df[df['label'].isin(LABELS)].dropna()

    X = df[FEATURES].values
    y = df['label'].values

    le = LabelEncoder()
    le.fit(LABELS)
    y_enc = le.transform(y)

    X_train, X_test, y_train, y_test = train_test_split(
        X, y_enc, test_size=0.2, random_state=42, stratify=y_enc
    )

    scaler = StandardScaler()
    X_train_s = scaler.fit_transform(X_train)
    X_test_s  = scaler.transform(X_test)

    models = {
        "naive_bayes":         GaussianNB(),
        "logistic_regression": LogisticRegression(max_iter=1000, random_state=42),
        "svm":                 SVC(kernel='rbf', probability=True, random_state=42),
        "random_forest":       RandomForestClassifier(n_estimators=100, random_state=42)
    }

    results = {}
    for name, model in models.items():
        t0 = time.time()
        model.fit(X_train_s, y_train)
        train_time = round((time.time() - t0) * 1000, 2)

        y_pred = model.predict(X_test_s)

        # Inference time (rata-rata 100 prediksi)
        t1 = time.time()
        for _ in range(100):
            model.predict(X_test_s[:1])
        inf_time = round(((time.time() - t1) / 100) * 1000, 4)

        results[name] = {
            "accuracy":  round(accuracy_score(y_test, y_pred), 4),
            "precision": round(precision_score(y_test, y_pred, average='weighted', zero_division=0), 4),
            "recall":    round(recall_score(y_test, y_pred, average='weighted', zero_division=0), 4),
            "f1_score":  round(f1_score(y_test, y_pred, average='weighted', zero_division=0), 4),
            "confusion_matrix": confusion_matrix(y_test, y_pred).tolist(),
            "train_time_ms": train_time,
            "inference_time_ms": inf_time,
            "report": classification_report(y_test, y_pred, target_names=LABELS)
        }
        print(f"{name}: F1={results[name]['f1_score']} | Inf={inf_time}ms")
        joblib.dump(model, MODEL_DIR / f"{name}.joblib")

    joblib.dump(scaler, MODEL_DIR / "scaler.joblib")
    joblib.dump(le, MODEL_DIR / "label_encoder.joblib")

    # Pilih model terbaik berdasarkan F1
    best = max(results, key=lambda k: results[k]['f1_score'])
    results['best_model'] = best
    print(f"\nModel terbaik: {best} (F1={results[best]['f1_score']})")

    # Simpan hasil evaluasi
    with open(MODEL_DIR / "evaluation_results.json", "w") as f:
        json.dump(results, f, indent=2)

    return results

if __name__ == "__main__":
    results = train_all("../../dataset/processed/dataset_final.csv")
```

### Step 5.2 — Jalankan training

```bash
cd ml-service
.venv\Scripts\activate    # Windows
python app/ml/trainer.py
# Output: metrics tiap model + file .joblib di app/ml/models/
```

### Step 5.3 — Buat predictor.py

```python
# ml-service/app/ml/predictor.py
import joblib
import numpy as np
from pathlib import Path
from .trainer import FEATURES, LABELS

MODEL_DIR = Path(__file__).parent / "models"

_scaler = None
_le = None
_models = {}
_best_model_name = "random_forest"

def load_models():
    global _scaler, _le, _models, _best_model_name
    _scaler = joblib.load(MODEL_DIR / "scaler.joblib")
    _le     = joblib.load(MODEL_DIR / "label_encoder.joblib")

    import json
    results_path = MODEL_DIR / "evaluation_results.json"
    if results_path.exists():
        with open(results_path) as f:
            results = json.load(f)
        _best_model_name = results.get('best_model', 'random_forest')

    for name in ["naive_bayes", "logistic_regression", "svm", "random_forest"]:
        path = MODEL_DIR / f"{name}.joblib"
        if path.exists():
            _models[name] = joblib.load(path)

def predict(features: dict) -> dict:
    if not _models:
        load_models()

    X = np.array([[features[f] for f in FEATURES]])
    X_s = _scaler.transform(X)

    import time
    all_preds = {}
    for name, model in _models.items():
        t0 = time.time()
        pred_enc = model.predict(X_s)[0]
        inf_ms   = round((time.time() - t0) * 1000, 2)
        proba    = model.predict_proba(X_s)[0]
        label    = _le.inverse_transform([pred_enc])[0]
        conf     = round(float(proba[pred_enc]), 4)
        all_preds[name] = {"label": label, "confidence": conf, "inference_ms": inf_ms}

    best = all_preds[_best_model_name]
    return {
        "label": best["label"],
        "confidence": best["confidence"],
        "model_used": _best_model_name,
        "recommendation": get_recommendation(best["label"], features),
        "all_models": all_preds
    }

def get_recommendation(label: str, features: dict) -> str:
    recs = {
        "optimal": "Kondisi kamar sangat nyaman untuk beraktivitas.",
        "degraded": (
            "Kondisi kamar mulai tidak nyaman. " +
            ("Suhu terlalu tinggi, pertimbangkan nyalakan kipas. " if features.get('temperature', 0) > 27 else "") +
            ("Kelembaban tinggi. " if features.get('humidity', 0) > 60 else "") +
            ("Kamu mulai bungkuk, tegakkan postur. " if 0 < features.get('distance_face', 100) < 50 else "")
        ).strip(),
        "critical": (
            "Kondisi kamar kritis! " +
            ("Suhu sangat tinggi, segera nyalakan pendingin. " if features.get('temperature', 0) > 32 else "") +
            ("Kelembaban berbahaya. " if features.get('humidity', 0) > 75 else "") +
            ("Postur sangat buruk, segera tegakkan badan. " if 0 < features.get('distance_face', 100) < 35 else "") +
            ("Kamu sudah duduk terlalu lama, istirahatlah sekarang." if features.get('session_duration', 0) > 120 else "")
        ).strip()
    }
    return recs.get(label, "Tidak ada rekomendasi.")
```

---

## BATCH 06 — FastAPI ML Service (Lokal)

### Tujuan
Membangun dan menjalankan FastAPI lokal sebelum deploy ke HF Spaces.

---

### Step 6.1 — Buat main.py

```python
# ml-service/app/main.py
from fastapi import FastAPI, HTTPException, Security
from fastapi.security.api_key import APIKeyHeader
from fastapi.middleware.cors import CORSMiddleware
from contextlib import asynccontextmanager
from .routers import predict, control, history, models as models_router
from .ml.predictor import load_models
import os

API_KEY = os.getenv("API_KEY", "dev-key-ganti-di-production")
api_key_header = APIKeyHeader(name="X-API-Key", auto_error=False)

def verify_key(key: str = Security(api_key_header)):
    if key != API_KEY:
        raise HTTPException(status_code=403, detail="Invalid API Key")
    return key

@asynccontextmanager
async def lifespan(app: FastAPI):
    load_models()
    print("Models loaded.")
    yield

app = FastAPI(
    title="Smart Room Ayumi — ML Service",
    version="1.0.0",
    lifespan=lifespan
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)

app.include_router(predict.router,  prefix="/api", tags=["predict"])
app.include_router(control.router,  prefix="/api", tags=["control"])
app.include_router(history.router,  prefix="/api", tags=["history"])
app.include_router(models_router.router, prefix="/api", tags=["models"])

@app.get("/")
def health():
    return {"status": "ok", "service": "Smart Room Ayumi ML Service v1.0.0"}
```

### Step 6.2 — Buat router predict.py

```python
# ml-service/app/routers/predict.py
from fastapi import APIRouter, Depends
from pydantic import BaseModel
from ..ml.predictor import predict as ml_predict
from ..firebase.client import get_latest_sensor
from ..main import verify_key

router = APIRouter()

class SensorInput(BaseModel):
    distance_face: float
    distance_room: float
    temperature: float
    humidity: float
    presence: int
    hour: int
    session_duration: int = 0

@router.post("/predict")
def predict(data: SensorInput, _=Depends(verify_key)):
    result = ml_predict(data.model_dump())
    return result

@router.get("/room-status")
def room_status(_=Depends(verify_key)):
    sensor = get_latest_sensor()
    if not sensor:
        return {"error": "Tidak ada data sensor"}
    result = ml_predict(sensor)
    result["sensor"] = sensor
    return result
```

### Step 6.3 — Buat firebase/client.py

```python
# ml-service/app/firebase/client.py
import firebase_admin
from firebase_admin import credentials, db
import os
from pathlib import Path

_initialized = False

def init_firebase():
    global _initialized
    if _initialized:
        return
    cred_path = Path(__file__).parent / "service_account.json"
    cred = credentials.Certificate(str(cred_path))
    firebase_admin.initialize_app(cred, {
        'databaseURL': os.getenv(
            'FIREBASE_URL',
            'https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app'
        )
    })
    _initialized = True

def get_latest_sensor() -> dict | None:
    init_firebase()
    ref = db.reference('/sensor/latest')
    return ref.get()

def write_prediction(data: dict):
    init_firebase()
    ref = db.reference('/prediction/latest')
    ref.set(data)

def write_command(path: str, value):
    init_firebase()
    ref = db.reference(path)
    ref.set(value)
```

### Step 6.4 — Test lokal

```bash
cd ml-service
.venv\Scripts\activate
uvicorn app.main:app --reload --port 8000
# Buka http://localhost:8000/docs
# Test endpoint /api/predict dengan data dummy
```

---

## BATCH 07 — Deploy FastAPI ke Hugging Face Spaces

### Tujuan
Deploy FastAPI ke HF Spaces agar bisa diakses dari ESP8266, Ayumi, dan Next.js.

---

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

### Step 7.2 — Buat HF Spaces

1. Buka [huggingface.co/new-space](https://huggingface.co/new-space)
2. Isi:
   - Owner: risuunava
   - Space name: `smart-room-ayumi-ml`
   - License: MIT
   - SDK: **Docker**
   - Visibility: Public
3. Klik **Create Space**

### Step 7.3 — Push ml-service ke HF Spaces

```bash
# Install git-lfs jika belum
git lfs install

# Clone HF Space repo
git clone https://huggingface.co/spaces/risuunava/smart-room-ayumi-ml hf-space
cd hf-space

# Copy file yang diperlukan (tanpa service_account.json!)
cp -r ../ml-service/app ./app
cp ../ml-service/requirements.txt .
cp ../ml-service/Dockerfile .

# Push
git add .
git commit -m "feat: initial FastAPI ML service deploy"
git push
```

### Step 7.4 — Set Secrets di HF Spaces

Di halaman Space → Settings → Secrets:

| Secret Name | Value |
|-------------|-------|
| `API_KEY` | string acak panjang (generate: `python -c "import secrets; print(secrets.token_hex(32))"`) |
| `FIREBASE_URL` | URL Firebase Realtime DB kamu |

Untuk `service_account.json`: convert ke string JSON → simpan sebagai secret `FIREBASE_SERVICE_ACCOUNT`, lalu di `client.py` baca dari env variable.

### Step 7.5 — Update client.py untuk baca secret

```python
# Tambahkan di firebase/client.py
import json

def init_firebase():
    global _initialized
    if _initialized:
        return

    sa_json = os.getenv("FIREBASE_SERVICE_ACCOUNT")
    if sa_json:
        cred_dict = json.loads(sa_json)
        cred = credentials.Certificate(cred_dict)
    else:
        cred_path = Path(__file__).parent / "service_account.json"
        cred = credentials.Certificate(str(cred_path))

    firebase_admin.initialize_app(cred, {
        'databaseURL': os.getenv('FIREBASE_URL', '')
    })
    _initialized = True
```

### Step 7.6 — Verifikasi deploy

```bash
# Setelah build selesai (~2-5 menit):
curl https://risuunava-smart-room-ayumi-ml.hf.space/
# Expected: {"status": "ok", ...}

curl -H "X-API-Key: YOUR_API_KEY" \
  https://risuunava-smart-room-ayumi-ml.hf.space/api/room-status
```

---

## BATCH 08 — Ekstensi Ayumi: Perintah IoT

### Tujuan
Menambahkan kemampuan IoT ke Ayumi yang sudah ada di `my-ayumi`.

---

### Step 8.1 — Buat config.py (tidak di-commit)

```python
# ayumi-extension/config.py
API_BASE_URL = "https://risuunava-smart-room-ayumi-ml.hf.space"
API_KEY      = "api_key_kamu_dari_hf_secrets"
FIREBASE_URL = "https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app"
```

### Step 8.2 — Buat room_commands.py

```python
# ayumi-extension/room_commands.py
import httpx
from config import API_BASE_URL, API_KEY

HEADERS = {"X-API-Key": API_KEY}

def get_room_status() -> str:
    try:
        r = httpx.get(f"{API_BASE_URL}/api/room-status", headers=HEADERS, timeout=10)
        data = r.json()
        label = data.get("label", "tidak diketahui")
        rec   = data.get("recommendation", "")
        temp  = data.get("sensor", {}).get("temperature", "?")
        hum   = data.get("sensor", {}).get("humidity", "?")
        return f"Kondisi kamar saat ini {label}. Suhu {temp} derajat, kelembaban {hum} persen. {rec}"
    except Exception as e:
        return f"Maaf, tidak bisa mengambil status kamar. Error: {str(e)}"

def control_relay(state: str) -> str:
    try:
        r = httpx.post(
            f"{API_BASE_URL}/api/control",
            headers=HEADERS,
            json={"device": "relay", "action": state},
            timeout=10
        )
        if r.status_code == 200:
            return f"Oke, kipas sudah {'saya nyalakan' if state == 'ON' else 'saya matikan'}."
        return "Maaf, perintah gagal dikirim."
    except Exception as e:
        return f"Terjadi kesalahan: {str(e)}"

def set_mode(mode: str) -> str:
    try:
        r = httpx.post(
            f"{API_BASE_URL}/api/control",
            headers=HEADERS,
            json={"device": "mode", "action": mode},
            timeout=10
        )
        if r.status_code == 200:
            return f"Mode {mode} sudah diaktifkan."
        return "Maaf, gagal mengubah mode."
    except Exception:
        return "Terjadi kesalahan saat mengubah mode."
```

### Step 8.3 — Modifikasi ayumi_app.py

Copy `ayumi_app.py` dari `my-ayumi` ke `ayumi-extension/`, lalu tambahkan di fungsi `handle_command()`:

```python
# Tambahkan import di atas
from room_commands import get_room_status, control_relay, set_mode

# Tambahkan di dalam handle_command(text) sebelum return default
iot_keywords = {
    "kondisi kamar": lambda: get_room_status(),
    "status kamar":  lambda: get_room_status(),
    "suhu sekarang": lambda: get_room_status(),
    "nyalain kipas": lambda: control_relay("ON"),
    "hidupkan kipas": lambda: control_relay("ON"),
    "matiin kipas":  lambda: control_relay("OFF"),
    "matikan kipas": lambda: control_relay("OFF"),
    "mode belajar":  lambda: set_mode("study"),
    "mode santai":   lambda: set_mode("relax"),
    "kamar aman":    lambda: get_room_status(),
}

text_lower = text.lower()
for keyword, handler in iot_keywords.items():
    if keyword in text_lower:
        response = handler()
        speak(response)  # fungsi TTS yang sudah ada di Ayumi
        return
```

### Step 8.4 — Test Ayumi + IoT

```bash
cd ayumi-extension
.venv\Scripts\activate
python ayumi_app.py
# Ucapkan: "Ayumi, kondisi kamar gimana?"
# Ayumi seharusnya menjawab dengan data real dari sensor
```

---

## BATCH 09 — Next.js Dashboard: Setup & Halaman Utama

### Tujuan
Membangun dashboard web untuk monitoring live dan kontrol.

---

### Step 9.1 — Setup environment variables

Buat file `dashboard/.env.local`:

```env
NEXT_PUBLIC_FIREBASE_API_KEY=xxx
NEXT_PUBLIC_FIREBASE_AUTH_DOMAIN=smart-room-ayumi.firebaseapp.com
NEXT_PUBLIC_FIREBASE_DATABASE_URL=https://smart-room-ayumi-default-rtdb.asia-southeast1.firebasedatabase.app
NEXT_PUBLIC_FIREBASE_PROJECT_ID=smart-room-ayumi
NEXT_PUBLIC_FIREBASE_STORAGE_BUCKET=smart-room-ayumi.appspot.com
NEXT_PUBLIC_FIREBASE_MESSAGING_SENDER_ID=xxx
NEXT_PUBLIC_FIREBASE_APP_ID=xxx
NEXT_PUBLIC_ML_API_URL=https://risuunava-smart-room-ayumi-ml.hf.space
NEXT_PUBLIC_API_KEY=api_key_kamu
```

### Step 9.2 — Setup Firebase client

```typescript
// dashboard/src/lib/firebase.ts
import { initializeApp, getApps } from "firebase/app";
import { getDatabase } from "firebase/database";

const firebaseConfig = {
  apiKey:            process.env.NEXT_PUBLIC_FIREBASE_API_KEY,
  authDomain:        process.env.NEXT_PUBLIC_FIREBASE_AUTH_DOMAIN,
  databaseURL:       process.env.NEXT_PUBLIC_FIREBASE_DATABASE_URL,
  projectId:         process.env.NEXT_PUBLIC_FIREBASE_PROJECT_ID,
  storageBucket:     process.env.NEXT_PUBLIC_FIREBASE_STORAGE_BUCKET,
  messagingSenderId: process.env.NEXT_PUBLIC_FIREBASE_MESSAGING_SENDER_ID,
  appId:             process.env.NEXT_PUBLIC_FIREBASE_APP_ID,
};

const app = getApps().length === 0 ? initializeApp(firebaseConfig) : getApps()[0];
export const db = getDatabase(app);
```

### Step 9.3 — Buat TypeScript types

```typescript
// dashboard/src/types/sensor.ts
export interface SensorData {
  distance_face: number;
  distance_room: number;
  temperature: number;
  humidity: number;
  presence: boolean;
  timestamp: number;
}

export interface Prediction {
  label: "optimal" | "degraded" | "critical";
  confidence: number;
  model_used: string;
  recommendation: string;
  timestamp: number;
}

export type RoomMode = "normal" | "study" | "relax";
```

### Step 9.4 — Buat halaman utama dashboard

```typescript
// dashboard/src/app/page.tsx
"use client";
import { useEffect, useState } from "react";
import { ref, onValue } from "firebase/database";
import { db } from "@/lib/firebase";
import type { SensorData, Prediction } from "@/types/sensor";

const labelColor = {
  optimal:  "bg-green-100 text-green-800",
  degraded: "bg-yellow-100 text-yellow-800",
  critical: "bg-red-100 text-red-800",
};

export default function Dashboard() {
  const [sensor, setSensor]     = useState<SensorData | null>(null);
  const [prediction, setPred]   = useState<Prediction | null>(null);

  useEffect(() => {
    const sensorRef = ref(db, "/sensor/latest");
    const predRef   = ref(db, "/prediction/latest");

    const unsubS = onValue(sensorRef, (snap) => setSensor(snap.val()));
    const unsubP = onValue(predRef,   (snap) => setPred(snap.val()));

    return () => { unsubS(); unsubP(); };
  }, []);

  return (
    <main className="min-h-screen bg-gray-950 text-white p-6">
      <h1 className="text-2xl font-medium mb-6">Smart Room Ayumi</h1>

      {/* Status badge */}
      {prediction && (
        <div className={`inline-block px-4 py-1 rounded-full text-sm font-medium mb-6 ${labelColor[prediction.label]}`}>
          {prediction.label.toUpperCase()} — {(prediction.confidence * 100).toFixed(0)}%
        </div>
      )}

      {/* Sensor cards */}
      <div className="grid grid-cols-2 md:grid-cols-4 gap-4 mb-6">
        {[
          { label: "Suhu", value: sensor ? `${sensor.temperature.toFixed(1)}°C` : "—" },
          { label: "Kelembaban", value: sensor ? `${sensor.humidity.toFixed(0)}%` : "—" },
          { label: "Jarak wajah", value: sensor ? `${sensor.distance_face.toFixed(0)} cm` : "—" },
          { label: "Ada orang", value: sensor ? (sensor.presence ? "Ya" : "Tidak") : "—" },
        ].map((item) => (
          <div key={item.label} className="bg-gray-900 rounded-xl p-4 border border-gray-800">
            <p className="text-xs text-gray-500 mb-1">{item.label}</p>
            <p className="text-2xl font-medium">{item.value}</p>
          </div>
        ))}
      </div>

      {/* Rekomendasi */}
      {prediction?.recommendation && (
        <div className="bg-gray-900 rounded-xl p-4 border border-gray-800">
          <p className="text-xs text-gray-500 mb-1">Rekomendasi Ayumi</p>
          <p className="text-sm text-gray-300">{prediction.recommendation}</p>
        </div>
      )}
    </main>
  );
}
```

---

## BATCH 10 — Next.js Dashboard: Halaman Lanjutan

### Tujuan
Halaman `/control`, `/history`, `/models`, dan `/settings`.

---

### Step 10.1 — Halaman /control (kontrol relay & servo)

```typescript
// dashboard/src/app/control/page.tsx
"use client";
import { useState } from "react";

const API = process.env.NEXT_PUBLIC_ML_API_URL;
const KEY  = process.env.NEXT_PUBLIC_API_KEY;

async function sendControl(device: string, action: string) {
  const r = await fetch(`${API}/api/control`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-API-Key": KEY! },
    body: JSON.stringify({ device, action }),
  });
  return r.json();
}

export default function ControlPage() {
  const [status, setStatus] = useState("");

  const handle = async (device: string, action: string) => {
    setStatus("Mengirim...");
    const res = await sendControl(device, action);
    setStatus(res.message || "Berhasil");
  };

  return (
    <main className="min-h-screen bg-gray-950 text-white p-6">
      <h1 className="text-2xl font-medium mb-6">Kontrol Perangkat</h1>
      <div className="grid grid-cols-2 gap-4 max-w-md">
        <button onClick={() => handle("relay", "ON")}
          className="bg-green-900 hover:bg-green-800 rounded-xl p-4 text-left">
          <p className="text-lg">Kipas ON</p>
        </button>
        <button onClick={() => handle("relay", "OFF")}
          className="bg-red-900 hover:bg-red-800 rounded-xl p-4 text-left">
          <p className="text-lg">Kipas OFF</p>
        </button>
        <button onClick={() => handle("mode", "study")}
          className="bg-blue-900 hover:bg-blue-800 rounded-xl p-4 text-left col-span-2">
          <p className="text-lg">Aktifkan Mode Belajar</p>
        </button>
      </div>
      {status && <p className="mt-4 text-sm text-gray-400">{status}</p>}
    </main>
  );
}
```

### Step 10.2 — Halaman /models (perbandingan ML)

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
    ? Object.entries(results).filter(([k]) => k !== 'best_model')
    : [];

  return (
    <main className="min-h-screen bg-gray-950 text-white p-6">
      <h1 className="text-2xl font-medium mb-2">Perbandingan Model ML</h1>
      {results?.best_model && (
        <p className="text-sm text-green-400 mb-6">
          Model terpilih: <strong>{results.best_model}</strong>
        </p>
      )}
      <div className="overflow-x-auto">
        <table className="w-full text-sm border-collapse">
          <thead>
            <tr className="border-b border-gray-800">
              {["Model", "Accuracy", "Precision", "Recall", "F1-Score", "Inf. (ms)"].map(h => (
                <th key={h} className="text-left py-2 px-3 text-gray-400">{h}</th>
              ))}
            </tr>
          </thead>
          <tbody>
            {models.map(([name, m]) => (
              <tr key={name} className="border-b border-gray-900 hover:bg-gray-900">
                <td className="py-2 px-3 font-medium">{name.replace(/_/g, ' ')}</td>
                <td className="py-2 px-3">{(m.accuracy * 100).toFixed(1)}%</td>
                <td className="py-2 px-3">{(m.precision * 100).toFixed(1)}%</td>
                <td className="py-2 px-3">{(m.recall * 100).toFixed(1)}%</td>
                <td className="py-2 px-3 font-medium text-green-400">{(m.f1_score * 100).toFixed(1)}%</td>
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

### Step 10.3 — Deploy dashboard ke Vercel

```bash
cd dashboard

# Install Vercel CLI
npm i -g vercel

# Login
vercel login

# Deploy
vercel --prod

# Set environment variables di Vercel Dashboard:
# vercel.com → project → Settings → Environment Variables
# Masukkan semua variabel dari .env.local
```

---

## BATCH 11 — Integrasi End-to-End & Pengujian

### Tujuan
Memastikan semua komponen terhubung dan berfungsi bersama.

---

### Step 11.1 — Checklist integrasi

```
□ ESP8266 kirim data → Firebase (cek di Firebase Console)
□ FastAPI baca Firebase → prediksi ML → tulis kembali ke Firebase
□ Next.js dashboard update live dari Firebase
□ Ayumi "kondisi kamar" → FastAPI → jawaban TTS
□ Ayumi "nyalain kipas" → FastAPI → Firebase → ESP8266 → relay ON
□ TTP223 sentuh → mode belajar → servo bergerak → OLED update
□ Label "critical" → buzzer 3x + servo 180° + Ayumi alert otomatis
□ Dashboard /models menampilkan confusion matrix 4 model
```

### Step 11.2 — Test case fungsional

Jalankan setiap test case dan catat hasilnya di tabel:

| TC | Skenario | Expected | Hasil | Keterangan |
|----|----------|----------|-------|------------|
| TC-01 | ESP8266 upload data | Muncul di Firebase < 5 detik | | |
| TC-02 | POST /api/predict | Response JSON valid | | |
| TC-03 | "nyalain kipas" via Ayumi | Relay ON < 3 detik | | |
| TC-04 | Kondisi critical | Buzzer 3x + Ayumi berbicara | | |
| TC-05 | Dashboard live update | Sensor card update < 10 detik | | |
| TC-06 | Sentuh TTP223 | Mode belajar aktif | | |
| TC-07 | WiFi putus lalu connect | ESP8266 reconnect < 30 detik | | |

### Step 11.3 — Ukur latensi end-to-end

```python
# docs/latency_test.py
import time, httpx

API = "https://risuunava-smart-room-ayumi-ml.hf.space"
KEY = "api_key_kamu"

# Test inferensi 100x
times = []
for _ in range(100):
    t0 = time.time()
    r = httpx.post(f"{API}/api/predict",
        headers={"X-API-Key": KEY},
        json={"distance_face":60,"distance_room":150,
              "temperature":28,"humidity":65,
              "presence":1,"hour":20,"session_duration":30}
    )
    times.append((time.time() - t0) * 1000)

print(f"Rata-rata: {sum(times)/len(times):.1f} ms")
print(f"Min: {min(times):.1f} ms | Max: {max(times):.1f} ms")
```

---

## BATCH 12 — SUS Evaluation, Dokumentasi & Final Deploy

### Tujuan
Evaluasi usability, lengkapi dokumentasi skripsi, finalisasi semua deploy.

---

### Step 12.1 — Persiapan SUS

Buat Google Form dengan 10 pernyataan SUS standar (terjemahkan ke Bahasa Indonesia):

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

Skala: 1 (Sangat Tidak Setuju) — 5 (Sangat Setuju)

**Rumus SUS:**
```
Skor = ((X1-1)+(5-X2)+(X3-1)+(5-X4)+(X5-1)+(5-X6)+(X7-1)+(5-X8)+(X9-1)+(5-X10)) × 2.5
Target: ≥ 70 (Acceptable)
```

### Step 12.2 — Finalisasi Firebase Rules

Di Firebase Console → Realtime Database → Rules:

```json
{
  "rules": {
    "sensor": {
      ".read": true,
      ".write": false
    },
    "prediction": {
      ".read": true,
      ".write": false
    },
    "commands": {
      ".read": true,
      ".write": false
    },
    "system": {
      ".read": true,
      ".write": false
    }
  }
}
```

> Write hanya dilakukan via Service Account (FastAPI) dan ESP8266 dengan auth token.

### Step 12.3 — Update README.md

Tulis README yang mencakup:
- Deskripsi project
- Arsitektur sistem (ringkas)
- Cara setup (link ke PLAN.md)
- Screenshot dashboard
- Video demo (upload ke YouTube, link di README)

### Step 12.4 — Final commit & tag

```bash
git add .
git commit -m "feat: complete Smart Room Ayumi v1.0.0"
git tag v1.0.0
git push origin main --tags
```

### Step 12.5 — Checklist final sebelum sidang

```
□ Semua endpoint FastAPI berjalan di HF Spaces
□ Dashboard Next.js live di Vercel
□ ESP8266 terhubung WiFi dan kirim data stabil
□ Ayumi merespons semua perintah IoT
□ Dataset tersimpan (minimal 600 baris)
□ Confusion matrix 4 model tersimpan dan bisa ditampilkan
□ SUS evaluation selesai (min 10 responden)
□ README.md lengkap dengan screenshot + video demo
□ Semua credentials tidak ter-expose di GitHub
□ Laporan skripsi bab 4 (hasil) menggunakan data nyata dari sistem
```

---

## Catatan Penting

> **Urutan kritis:** Batch 01 → 02 → 03 harus selesai sebelum collection data (Batch 04) bisa dimulai. Batch 05 bergantung pada data dari Batch 04. Batch 06–07 bergantung pada model dari Batch 05.

> **Paralel yang aman:** Batch 09–10 (Next.js) bisa dikerjakan paralel dengan Batch 06–07 (FastAPI) karena hanya butuh Firebase yang sudah selesai di Batch 01.

> **Tips ESP8266:** Kalau upload sering gagal, coba tekan tombol FLASH/BOOT saat klik Upload di Arduino IDE, atau ganti kabel USB.

---

*PLAN.md — Smart Room Assistant Ayumi v1.0.0 | Last updated: Juni 2026*
