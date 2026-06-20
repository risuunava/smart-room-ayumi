# PRD.md — Smart Room Assistant "Ayumi"
## Voice + IoT + ML System untuk Kamar Pribadi

**Versi:** 2.0.0  
**Tanggal:** Juni 2026  
**Author:** Risu (risuunava)  
**Repository:** github.com/risuunava/smart-room-ayumi  
**Status:** Draft — Pre-Development  
**Board Utama:** NodeMCU ESP8266 (ESP-12E)

---

## 1. Ringkasan Proyek

### 1.1 Deskripsi Singkat

Smart Room Assistant "Ayumi" adalah sistem kamar pintar berbasis IoT yang mengintegrasikan tiga komponen utama: **sensor fisik** (NodeMCU ESP8266 + DHT11 + HC-SR04 + aktuator), **machine learning** (FastAPI + scikit-learn di Hugging Face Spaces), dan **asisten suara** (ekstensi dari project `my-ayumi` berbasis Python). Sistem memantau kondisi lingkungan kamar secara real-time, mengklasifikasikan kondisi menggunakan ML, dan memberikan respons adaptif melalui suara (Ayumi), OLED, buzzer, servo, dan relay.

### 1.2 Latar Belakang

Project `my-ayumi` yang sudah ada memiliki kemampuan perintah suara dasar (buka YouTube, cek jam, Wikipedia). Namun Ayumi belum terhubung ke dunia fisik — tidak tahu suhu kamar, tidak bisa nyalakan kipas, tidak tahu apakah pengguna sedang ada di kamar. Proyek ini melengkapi Ayumi dengan "indra" fisik melalui sensor IoT dan "kecerdasan" melalui klasifikasi ML, menjadikan Ayumi asisten kamar yang benar-benar kontekstual.

### 1.3 Keputusan Hardware

Setelah pengujian awal, **NodeMCU ESP8266 dipilih sebagai main controller** menggantikan Wemos D1 Mini karena:
- Sinyal PWM untuk servo SG90 lebih stabil di NodeMCU
- Wemos D1 Mini menyebabkan servo bergetar dan macet akibat tegangan sinyal yang kurang stabil
- NodeMCU memiliki regulator yang lebih baik untuk output aktuator
- Wemos D1 Mini tetap disimpan sebagai cadangan / unit testing

### 1.4 Novelty untuk Skripsi

- Integrasi tiga domain sekaligus: **Voice AI + IoT Sensor + ML Classifier**
- Komparasi **4 model ML** (Naive Bayes, Logistic Regression, SVM, Random Forest) pada dataset sensor real-time
- Perintah suara **Bahasa Indonesia** yang terhubung ke data fisik sensor
- Seluruh stack **gratis tanpa batas waktu** (Firebase + Vercel + HF Spaces + GitHub)
- Ekstensi dari project Ayumi yang sudah ada → ada **kontinuitas penelitian**

### 1.5 Pertanyaan Penelitian

> *"Model machine learning mana yang paling optimal dalam mengklasifikasikan kondisi lingkungan kamar berdasarkan data sensor multi-variabel, dan bagaimana integrasi model tersebut dengan asisten suara berbahasa Indonesia meningkatkan kenyamanan pengguna?"*

---

## 2. Tujuan dan Ruang Lingkup

### 2.1 Tujuan

| No | Tujuan | Indikator Keberhasilan |
|----|--------|----------------------|
| 1 | Membangun sistem monitoring kamar real-time | Data sensor masuk ke Firebase < 10 detik |
| 2 | Mengklasifikasikan kondisi kamar dengan ML | Akurasi ≥ 80% pada test set |
| 3 | Mengintegrasikan klasifikasi ML ke Ayumi | Ayumi menjawab kondisi kamar via suara |
| 4 | Mengontrol perangkat fisik via perintah suara | Relay ON/OFF dalam < 3 detik setelah perintah |
| 5 | Komparasi performa 4 model ML | Confusion matrix, F1-score, latensi inferensi |
| 6 | Menyediakan dashboard web monitoring | Data live di dashboard Next.js |

### 2.2 Ruang Lingkup (In Scope)

- Firmware NodeMCU ESP8266 untuk baca sensor dan kontrol aktuator
- ML pipeline: dataset collection → training → evaluasi → deploy
- Ekstensi Ayumi dengan perintah IoT baru
- REST API FastAPI untuk inferensi ML dan kontrol relay
- Firebase Realtime Database sebagai message broker IoT
- Dashboard Next.js untuk monitoring dan histori data
- Evaluasi performa sistem (latensi, akurasi, SUS)

### 2.3 Di Luar Ruang Lingkup (Out of Scope)

- Aplikasi mobile
- Integrasi dengan smart home pihak ketiga (Google Home, Alexa)
- Kamera / computer vision
- Multi-user / multi-kamar
- Neural network / deep learning (dibatasi classical ML)

---

## 3. Arsitektur Sistem

### 3.1 Gambaran Umum

```
┌─────────────────────────────────────────────────────────────┐
│                    KAMAR PENGGUNA                           │
│                                                             │
│  ┌─────────────┐    WiFi     ┌──────────────────────────┐  │
│  │   NodeMCU   │◄───────────►│    Firebase Realtime DB  │  │
│  │  ESP8266    │             │    (Google — Gratis)     │  │
│  │  (ESP-12E)  │             └──────────────┬───────────┘  │
│  │             │                            │               │
│  │ Sensors:    │             ┌──────────────▼───────────┐  │
│  │ • DHT11     │             │    FastAPI ML Service    │  │
│  │ • HC-SR04x2 │             │  (Hugging Face Spaces)   │  │
│  │ • TTP223    │             │  • 4 model komparasi     │  │
│  │             │             │  • /predict endpoint     │  │
│  │ Actuators:  │◄────────────│  • Firebase listener     │  │
│  │ • Servo     │  perintah   └──────────────┬───────────┘  │
│  │ • Relay     │                            │               │
│  │ • OLED      │             ┌──────────────▼───────────┐  │
│  │ • Buzzer x3 │             │   Next.js Dashboard      │  │
│  └─────────────┘             │   (Vercel — Gratis)      │  │
│                              └──────────────────────────┘  │
│  ┌─────────────┐                                            │
│  │  PC Windows │                                            │
│  │  (Ayumi)    │◄──── Firebase listener (realtime)          │
│  │  Python     │                                            │
│  └─────────────┘                                            │
└─────────────────────────────────────────────────────────────┘
```

### 3.2 Alur Data

#### Alur A — Monitoring Otomatis (tiap 5 detik)
```
NodeMCU baca sensor
  → Kirim JSON ke Firebase: /sensor/latest
  → FastAPI polling Firebase tiap 5 detik
  → Jalankan prediksi ML
  → Tulis hasil ke Firebase: /prediction/latest
  → Next.js update via Firebase realtime listener
  → NodeMCU baca /commands → aktuasi servo, relay, buzzer
  → Ayumi (jika aktif) baca prediksi → TTS jika kondisi kritis
```

#### Alur B — Perintah Suara
```
User: "Ayumi, kondisi kamar gimana?"
  → Ayumi STT tangkap perintah
  → Parse keyword: "kondisi kamar"
  → Ayumi call GET /api/room-status ke FastAPI
  → FastAPI baca Firebase + jalankan ML
  → Return JSON: {label, suhu, kelembaban, rekomendasi}
  → Ayumi TTS baca rekomendasi
  → OLED update status
```

#### Alur C — Kontrol Perangkat via Suara
```
User: "Ayumi, nyalain kipas"
  → Ayumi STT tangkap perintah
  → Parse keyword: "nyalain kipas"
  → Ayumi call POST /api/control ke FastAPI
  → FastAPI tulis ke Firebase: /commands/relay = {status: "ON"}
  → NodeMCU baca perubahan Firebase (polling tiap 2 detik)
  → Relay ON → kipas menyala
  → Ayumi TTS: "Oke, kipas sudah saya nyalakan"
  → OLED update status
```

### 3.3 Firebase Realtime Database Schema

```json
{
  "sensor": {
    "latest": {
      "distance_face": 65.2,
      "distance_room": 120.5,
      "temperature": 28.4,
      "humidity": 72.1,
      "presence": true,
      "timestamp": "2026-06-19T20:30:00Z"
    },
    "history": {
      "20260619_203000": { "...": "..." },
      "20260619_203500": { "...": "..." }
    }
  },
  "prediction": {
    "latest": {
      "label": "degraded",
      "confidence": 0.87,
      "model_used": "random_forest",
      "recommendation": "Suhu kamar mulai tinggi. Pertimbangkan nyalakan kipas.",
      "timestamp": "2026-06-19T20:30:01Z"
    }
  },
  "commands": {
    "relay": {
      "status": "OFF",
      "updated_at": "2026-06-19T20:25:00Z"
    },
    "servo": {
      "angle": 0,
      "mode": "idle",
      "updated_at": "2026-06-19T20:25:00Z"
    },
    "oled": {
      "line1": "Temp: 28.4C",
      "line2": "Status: OK",
      "updated_at": "2026-06-19T20:30:00Z"
    }
  },
  "system": {
    "ayumi_active": true,
    "last_heartbeat": "2026-06-19T20:29:55Z",
    "mode": "normal"
  }
}
```

---

## 4. Hardware Specification

### 4.1 Komponen yang Digunakan

| Komponen | Model | Jumlah | Fungsi dalam Sistem |
|----------|-------|--------|-------------------|
| Mikrokontroler utama | NodeMCU ESP8266 (ESP-12E) | 1 | Main controller, WiFi, Firebase client |
| Mikrokontroler cadangan | Wemos D1 Mini ESP8266 | 1 | Cadangan / unit testing (bukan untuk servo) |
| Sensor jarak | HC-SR04 | 2 | #1: jarak wajah ke monitor (postur), #2: presence detection kamar |
| Sensor lingkungan | DHT11 | 1 | Suhu (°C) dan kelembaban relatif (%) |
| Sentuhan | TTP223 | 1 | Tombol sentuh: toggle mode belajar / snooze alert |
| Display | OLED 0.96" I2C blue/yellow | 1 | Tampilkan status kondisi, label ML, timer |
| Aktuator putar | Servo SG90 | 1 | Penanda fisik mode: putar ke posisi sesuai label kondisi |
| Aktuator listrik | Relay 1 channel | 1 | Kontrol kipas / lampu |
| Alert audio | Buzzer 2-pin aktif | 3 | Pola bunyi berbeda per label kondisi |
| Tombol | Tactile Switch | 1 | Reset / manual override sistem |

### 4.2 Pin Mapping — NodeMCU ESP8266 (ESP-12E)

> ⚠️ **Penting:** Di NodeMCU, label fisik D0–D8 di board **tidak sama** dengan angka GPIO yang ditulis di kode. Selalu gunakan angka GPIO di kode Arduino.

| Label Board | GPIO (tulis di kode) | Komponen | Fungsi | Mode |
|-------------|----------------------|----------|--------|------|
| D1 | GPIO5 | OLED SCL | I2C Clock | Output |
| D2 | GPIO4 | OLED SDA | I2C Data | Output |
| D3 | GPIO0 | HC-SR04 #1 TRIG | Trigger sensor wajah | Output |
| D4 | GPIO2 | HC-SR04 #1 ECHO | Echo sensor wajah | Input |
| D5 | GPIO14 | HC-SR04 #2 TRIG | Trigger sensor presence | Output |
| D6 | GPIO12 | HC-SR04 #2 ECHO | Echo sensor presence | Input |
| D7 | GPIO13 | Servo SG90 Signal | PWM kontrol servo | Output PWM |
| D8 | GPIO15 | Relay 1ch IN | Kontrol relay | Output |
| D0 | GPIO16 | Buzzer #1 (utama) | Alert audio utama | Output |
| RX | GPIO3 | TTP223 SIG | Sentuhan / touch | Input |
| A0 | ADC0 | — | Tidak digunakan | — |
| 3V3 | 3.3V | DHT11 VCC, OLED VCC, TTP223 VCC | Power 3.3V | Power |
| 5V / VIN | 5V | HC-SR04 VCC (via eksternal) | — | Power |
| GND | GND | Semua GND | Ground common | GND |

> **DHT11 Data Pin:** Dihubungkan ke **D3 (GPIO0)** tidak direkomendasikan karena GPIO0 adalah boot pin. Gunakan pin tambahan — DHT11 dihubungkan ke **TX (GPIO1)** saat tidak upload, atau gunakan pendekatan software serial. Lihat catatan di bawah.

### 4.3 Pin Mapping Final (Tanpa Konflik)

Setelah analisis konflik pin, berikut mapping final yang aman:

| GPIO | Label Board | Komponen | Catatan |
|------|-------------|----------|---------|
| GPIO5 | D1 | OLED SCL | I2C — aman |
| GPIO4 | D2 | OLED SDA | I2C — aman |
| GPIO14 | D5 | HC-SR04 #1 TRIG | PWM-capable, aman |
| GPIO12 | D6 | HC-SR04 #1 ECHO | Input, aman |
| GPIO13 | D7 | HC-SR04 #2 TRIG | Output, aman |
| GPIO15 | D8 | HC-SR04 #2 ECHO | Butuh pull-down 10kΩ ke GND |
| GPIO2 | D4 | DHT11 DATA | Built-in LED juga di sini, pasang pull-up 10kΩ |
| GPIO16 | D0 | Servo SG90 Signal | **Hindari** — tidak support PWM. Gunakan GPIO13 |
| GPIO0 | D3 | TTP223 SIG | Boot pin — pakai INPUT_PULLUP |
| GPIO10 | SD3 | Relay IN | Pin tambahan NodeMCU, aman |
| GPIO9 | SD2 | Buzzer #1 | Pin tambahan NodeMCU |

### 4.4 Pin Mapping Final Terbersih (Direkomendasikan)

```
Setelah mempertimbangkan boot pin, PWM, dan konflik I2C:

OLED SCL      → D1 (GPIO5)
OLED SDA      → D2 (GPIO4)
DHT11 DATA    → D3 (GPIO0)  + pull-up 10kΩ ke 3.3V
HC-SR04#1 TRIG→ D5 (GPIO14)
HC-SR04#1 ECHO→ D6 (GPIO12) + voltage divider (1kΩ+2kΩ)
HC-SR04#2 TRIG→ D7 (GPIO13)
HC-SR04#2 ECHO→ D8 (GPIO15) + voltage divider + pull-down 10kΩ
Servo Signal  → D4 (GPIO2)  [PWM-capable, bukan boot-critical]
Relay IN      → RX (GPIO3)  [hati-hati saat upload — lepas dulu]
Buzzer #1     → TX (GPIO1)  [hati-hati saat upload — lepas dulu]
Buzzer #2     → A0 via transistor NPN (2N2222)
TTP223 SIG    → SD3 (GPIO10) atau pakai interrupt di D3 jika DHT dipindah
Tactile SW    → RST (untuk hardware reset)
```

> 💡 **Tips:** Relay dan Buzzer di pin RX/TX tidak masalah saat sistem berjalan normal. Hanya perlu dilepas saat proses **Upload firmware** karena akan mengganggu komunikasi serial.

### 4.5 Wiring Deskriptif

```
DHT11:
  VCC  → 3.3V NodeMCU
  GND  → GND NodeMCU
  DATA → D3 (GPIO0)
  Pasang resistor pull-up 10kΩ antara DATA dan VCC

HC-SR04 #1 (postur wajah):
  VCC  → 5V eksternal (powerbank/PSU — JANGAN dari pin NodeMCU)
  GND  → GND common (sambungkan dengan GND NodeMCU)
  TRIG → D5 (GPIO14)
  ECHO → D6 (GPIO12) melalui voltage divider:
         ECHO_HC ──[1kΩ]── D6 ──[2kΩ]── GND
         [HC-SR04 output 5V, NodeMCU max input 3.3V]

HC-SR04 #2 (presence kamar):
  VCC  → 5V eksternal
  GND  → GND common
  TRIG → D7 (GPIO13)
  ECHO → D8 (GPIO15) melalui voltage divider
         Tambah pull-down 10kΩ dari D8 ke GND (GPIO15 perlu pull-down saat boot)

OLED 0.96" I2C:
  VCC  → 3.3V NodeMCU
  GND  → GND NodeMCU
  SCL  → D1 (GPIO5)
  SDA  → D2 (GPIO4)
  I2C address: 0x3C (default)

Servo SG90:
  VCC merah   → 5V eksternal (WAJIB eksternal, bukan pin NodeMCU)
  GND coklat  → GND common (sambungkan dengan GND NodeMCU)
  Signal      → D4 (GPIO2)
  [GND NodeMCU dan GND eksternal HARUS tersambung di titik yang sama]

Relay 1 Channel:
  VCC → 5V eksternal
  GND → GND common
  IN  → RX (GPIO3)
  COM/NO → kabel kipas/lampu

Buzzer #1 (aktif):
  (+) → TX (GPIO1) via resistor 100Ω
  (-) → GND

Buzzer #2 (aktif):
  Gunakan transistor NPN 2N2222:
  Base    → D0 (GPIO16) via resistor 1kΩ
  Emitter → GND
  Kolektor → (-) Buzzer #2
  (+) Buzzer #2 → 5V eksternal

TTP223:
  VCC → 3.3V NodeMCU
  GND → GND NodeMCU
  SIG → SD3 (GPIO10) atau pin bebas lainnya

Tactile Switch:
  Satu kaki → RST NodeMCU
  Kaki lain → GND
  (Sebagai hardware reset button)
```

> ⚠️ **Wajib:** Semua GND (NodeMCU + eksternal 5V + powerbank servo + powerbank HC-SR04) **harus terhubung ke satu titik GND yang sama**. Tanpa common ground, sensor dan aktuator tidak akan merespons dengan benar.

---

## 5. Software Stack

### 5.1 Ringkasan Stack

| Layer | Teknologi | Platform | Biaya |
|-------|-----------|----------|-------|
| Firmware IoT | Arduino C++ | NodeMCU ESP8266 (lokal) | Gratis |
| ML Service | Python 3.11 + FastAPI + scikit-learn | Hugging Face Spaces CPU Basic | Gratis selamanya |
| Database / Broker | Firebase Realtime Database | Google Firebase Spark Plan | Gratis selamanya |
| Frontend Dashboard | Next.js 14 + React + Tailwind CSS | Vercel | Gratis selamanya |
| Voice Assistant | Python 3.8+ (ekstensi my-ayumi) | PC Windows lokal | Gratis |
| Version Control | Git + GitHub | GitHub | Gratis |
| Code Editor | Visual Studio Code | Lokal | Gratis |
| Arduino Editor | Arduino IDE 2.x | Lokal | Gratis |

### 5.2 Firmware NodeMCU (Arduino IDE)

**Board Settings di Arduino IDE:**
```
Tools → Board       : NodeMCU 1.0 (ESP-12E Module)
Tools → Upload Speed: 115200
Tools → CPU Freq    : 80 MHz
Tools → Flash Size  : 4MB (FS:2MB OTA:~1019KB)
Tools → Port        : COMx (sesuai device manager)
```

**Library yang diinstall via Library Manager:**
```
ArduinoJson          v6.21.5   → parse/serialize JSON
Firebase ESP8266     v4.4.14   → koneksi Firebase Realtime DB
DHT sensor library   v1.4.6    → baca DHT11
Adafruit SSD1306     v2.5.10   → driver OLED
Adafruit GFX Library v1.11.9   → dependency OLED
Servo                built-in  → kontrol servo (BUKAN ESP8266Servo)
NewPing              v1.9.7    → HC-SR04 dengan timeout
```

> ⚠️ **Jangan install ESP8266Servo** — library `Servo` bawaan Arduino sudah bekerja dengan baik di NodeMCU. ESP8266Servo tidak tersedia di Library Manager dan tidak diperlukan.

### 5.3 FastAPI ML Service

**Runtime:** Python 3.11  
**Deploy:** Hugging Face Spaces — Docker SDK

**Dependencies (requirements.txt):**
```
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
```

**Endpoints API:**

| Method | Endpoint | Deskripsi |
|--------|----------|-----------|
| GET | `/` | Health check |
| GET | `/api/room-status` | Baca sensor terbaru + prediksi ML |
| POST | `/api/predict` | Prediksi manual dengan body JSON |
| POST | `/api/control` | Kirim perintah ke NodeMCU via Firebase |
| GET | `/api/history` | Histori kondisi kamar |
| GET | `/api/models/compare` | Perbandingan performa 4 model |
| POST | `/api/models/retrain` | Retrain model dengan dataset baru |

### 5.4 Machine Learning Pipeline

#### Label Klasifikasi

| Label | Kondisi | Aksi Sistem |
|-------|---------|-------------|
| `optimal` | Suhu 20–27°C, RH 40–60%, jarak > 50cm, duduk < 90 menit | Tidak ada alert |
| `degraded` | Suhu 27–32°C ATAU RH > 60% ATAU jarak 35–50cm ATAU 90–120 menit | 1 bip, OLED peringatan, servo 90° |
| `critical` | Suhu > 32°C ATAU RH > 75% ATAU jarak < 35cm ATAU > 120 menit | 3 bip, servo 180°, Ayumi bicara |

#### Fitur Input Model

| Fitur | Tipe | Range | Sumber |
|-------|------|-------|--------|
| `distance_face` | float | 0–200 cm | HC-SR04 #1 |
| `distance_room` | float | 0–400 cm | HC-SR04 #2 |
| `temperature` | float | 15–45 °C | DHT11 |
| `humidity` | float | 20–100 % | DHT11 |
| `presence` | int (0/1) | 0 atau 1 | HC-SR04 #2 threshold |
| `hour` | int | 0–23 | Sistem |
| `session_duration` | int | 0–300 menit | Dihitung dari Firebase |

#### Model yang Dikomparasi

```python
models = {
    "naive_bayes":         GaussianNB(),
    "logistic_regression": LogisticRegression(max_iter=1000, random_state=42),
    "svm":                 SVC(kernel='rbf', probability=True, random_state=42),
    "random_forest":       RandomForestClassifier(n_estimators=100, random_state=42)
}
```

**Metrik evaluasi:** Accuracy, Precision, Recall, F1-Score (weighted), Confusion Matrix, Inference time (ms)  
**Split:** 80% training, 20% testing, stratified, `random_state=42`

### 5.5 Next.js Dashboard

**Versi:** Next.js 14 App Router  
**Styling:** Tailwind CSS v3 + shadcn/ui  
**Charting:** Recharts  
**Firebase SDK:** firebase v10 (realtime listener)  
**Package Manager:** Bun atau npm

**Halaman:**

| Route | Deskripsi |
|-------|-----------|
| `/` | Dashboard utama — live sensor + prediksi terkini |
| `/history` | Grafik histori kondisi per jam/hari |
| `/models` | Perbandingan performa 4 model ML |
| `/control` | Panel kontrol manual relay, servo, OLED |
| `/settings` | Konfigurasi threshold dan preferensi |

### 5.6 Ekstensi Ayumi

**Perintah suara baru:**

| Perintah | Aksi |
|----------|------|
| "kondisi kamar" / "status kamar" | GET room-status → TTS rekomendasi |
| "suhu sekarang" | Baca temperature → TTS |
| "nyalain kipas" / "hidupkan kipas" | POST control relay ON |
| "matiin kipas" / "matikan kipas" | POST control relay OFF |
| "mode belajar" | Set mode + servo 45° + timer 45 menit |
| "mode santai" | Set mode santai + servo 0° |
| "kamar aman?" | GET prediksi → TTS label + confidence |
| "berapa lama duduk" | Baca session_duration → TTS |

---

## 6. Struktur Folder Project

```
smart-room-ayumi/
│
├── firmware/
│   └── smart_room_ayumi/
│       ├── smart_room_ayumi.ino   # Main sketch NodeMCU
│       ├── config.h               # WiFi & Firebase credentials (git-ignored)
│       ├── sensors.h              # DHT11, HC-SR04 functions
│       ├── actuators.h            # Servo, relay, buzzer functions
│       └── display.h              # OLED functions
│
├── ml-service/
│   ├── app/
│   │   ├── main.py
│   │   ├── routers/
│   │   │   ├── predict.py
│   │   │   ├── control.py
│   │   │   ├── history.py
│   │   │   └── models.py
│   │   ├── ml/
│   │   │   ├── trainer.py
│   │   │   ├── predictor.py
│   │   │   ├── evaluator.py
│   │   │   └── models/           # .joblib files (git-ignored)
│   │   ├── firebase/
│   │   │   ├── client.py
│   │   │   └── service_account.json  # git-ignored
│   │   └── utils/
│   │       ├── labels.py
│   │       └── logger.py
│   ├── dataset/
│   │   ├── raw/                   # CSV mentah (git-ignored)
│   │   ├── processed/
│   │   ├── collect_data.py
│   │   └── prepare_dataset.py
│   ├── Dockerfile
│   ├── requirements.txt
│   └── README.md
│
├── dashboard/
│   ├── src/
│   │   ├── app/
│   │   │   ├── page.tsx
│   │   │   ├── history/page.tsx
│   │   │   ├── models/page.tsx
│   │   │   ├── control/page.tsx
│   │   │   └── settings/page.tsx
│   │   ├── components/
│   │   │   ├── SensorCard.tsx
│   │   │   ├── StatusBadge.tsx
│   │   │   ├── ConditionChart.tsx
│   │   │   ├── ModelCompare.tsx
│   │   │   └── ControlPanel.tsx
│   │   ├── lib/
│   │   │   ├── firebase.ts
│   │   │   └── api.ts
│   │   └── types/
│   │       └── sensor.ts
│   ├── .env.local                 # git-ignored
│   ├── next.config.ts
│   ├── tailwind.config.ts
│   └── package.json
│
├── ayumi-extension/
│   ├── ayumi_app.py              # Modifikasi dari my-ayumi
│   ├── iot_handler.py
│   ├── room_commands.py
│   ├── config.py                 # git-ignored
│   └── requirements.txt
│
├── docs/
│   ├── PRD.md
│   ├── PLAN.md
│   └── wiring_diagram.png
│
├── .gitignore
└── README.md
```

---

## 7. Non-Functional Requirements

| Aspek | Target | Catatan |
|-------|--------|---------|
| Latensi sensor → Firebase | < 5 detik | Bergantung kecepatan WiFi |
| Latensi prediksi ML | < 500 ms | FastAPI + scikit-learn |
| Latensi perintah suara → aktuator | < 3 detik | End-to-end |
| Akurasi ML minimum | ≥ 80% | F1-Score weighted pada test set |
| Uptime HF Spaces | Best-effort | ESP8266 ping tiap 4 menit agar tidak sleep |
| Browser support | Chrome, Edge terbaru | Next.js dashboard |
| OS Ayumi | Windows 10/11 | Sesuai my-ayumi |

---

## 8. Keamanan

- Semua endpoint FastAPI kecuali `/` membutuhkan header `X-API-Key`
- API Key disimpan di HF Spaces Secrets, tidak di-hardcode
- Service account Firebase disimpan di HF Spaces Secrets
- Credentials NodeMCU di `config.h` — masuk `.gitignore`
- Firebase Rules: write hanya via Service Account dan NodeMCU auth token

---

## 9. Evaluasi & Pengujian

### Test Case Fungsional

| TC | Skenario | Expected |
|----|----------|----------|
| TC-01 | NodeMCU upload data sensor | Muncul di Firebase < 5 detik |
| TC-02 | POST /api/predict data valid | Response JSON dengan label + confidence |
| TC-03 | "nyalain kipas" via Ayumi | Relay ON < 3 detik |
| TC-04 | Kondisi critical terdeteksi | Buzzer 3x + servo 180° + Ayumi alert |
| TC-05 | Dashboard load data live | Sensor card update < 10 detik |
| TC-06 | Sentuh TTP223 | Mode belajar aktif, servo gerak, OLED update |
| TC-07 | WiFi terputus | NodeMCU reconnect < 30 detik |
| TC-08 | Retrain dari dashboard | Metrics baru tampil di /models |

### SUS Evaluation

- Responden: 10–15 orang
- 10 pernyataan standar SUS, skala Likert 1–5
- Target SUS score ≥ 70 (Acceptable)

---

## 10. Dependency Versions (Terkunci)

```
# Arduino (Firmware NodeMCU)
esp8266 board package : 3.1.2
ArduinoJson           : 6.21.5
Firebase ESP8266      : 4.4.14
DHT sensor library    : 1.4.6
Adafruit SSD1306      : 2.5.10
Adafruit GFX          : 1.11.9
Servo                 : built-in (tidak perlu install)
NewPing               : 1.9.7

# Python (ML Service + Ayumi)
python                : 3.11.9
fastapi               : 0.111.0
uvicorn               : 0.30.1
scikit-learn          : 1.5.0
pandas                : 2.2.2
numpy                 : 1.26.4
joblib                : 1.4.2
firebase-admin        : 6.5.0
SpeechRecognition     : 3.10.4
pyttsx3               : 2.90

# Node.js (Dashboard)
node                  : 20.x LTS
next                  : 14.2.x
react                 : 18.x
tailwindcss           : 3.4.x
recharts              : 2.12.x
firebase              : 10.12.x
```

---

*PRD v2.0.0 — Smart Room Assistant Ayumi | NodeMCU ESP8266 | Juni 2026*