# PRD.md — Smart Room Assistant "Ayumi"
## Voice + IoT + ML System untuk Kamar Pribadi

**Versi:** 1.0.0  
**Tanggal:** Juni 2026  
**Author:** Risu (risuunava)  
**Repository:** github.com/risuunava/smart-room-ayumi  
**Status:** Draft — Pre-Development

---

## 1. Ringkasan Proyek

### 1.1 Deskripsi Singkat

Smart Room Assistant "Ayumi" adalah sistem kamar pintar berbasis IoT yang mengintegrasikan tiga komponen utama: **sensor fisik** (ESP8266 + DHT11 + HC-SR04 + aktuator), **machine learning** (FastAPI + scikit-learn di Hugging Face Spaces), dan **asisten suara** (ekstensi dari project `my-ayumi` berbasis Python). Sistem memantau kondisi lingkungan kamar secara real-time, mengklasifikasikan kondisi menggunakan ML, dan memberikan respons adaptif melalui suara (Ayumi), OLED, buzzer, servo, dan relay.

### 1.2 Latar Belakang

Project `my-ayumi` yang sudah ada memiliki kemampuan perintah suara dasar (buka YouTube, cek jam, Wikipedia). Namun Ayumi belum terhubung ke dunia fisik — tidak tahu suhu kamar, tidak bisa nyalakan kipas, tidak tahu apakah pengguna sedang ada di kamar. Proyek ini melengkapi Ayumi dengan "indra" fisik melalui sensor IoT dan "kecerdasan" melalui klasifikasi ML, menjadikan Ayumi asisten kamar yang benar-benar kontekstual.

### 1.3 Novelty untuk Skripsi

- Integrasi tiga domain sekaligus: **Voice AI + IoT Sensor + ML Classifier**
- Komparasi **4 model ML** (Naive Bayes, Logistic Regression, SVM, Random Forest) pada dataset sensor real-time
- Perintah suara **Bahasa Indonesia** yang terhubung ke data fisik sensor
- Seluruh stack **gratis tanpa batas waktu** (Firebase + Vercel + HF Spaces + GitHub)
- Ekstensi dari project Ayumi yang sudah ada → ada **kontinuitas penelitian** yang bisa diceritakan

### 1.4 Pertanyaan Penelitian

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

- Firmware ESP8266 untuk baca sensor dan kontrol aktuator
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
- Machine learning model neural network (scope dibatasi classical ML)

---

## 3. Pengguna dan Stakeholder

### 3.1 Pengguna Utama

**Mahasiswa / Pelajar yang belajar di kamar pribadi**
- Menggunakan PC Windows yang menjalankan Ayumi
- Berinteraksi via perintah suara Bahasa Indonesia
- Mendapat feedback dari perangkat fisik di meja/kamar

### 3.2 Stakeholder

| Stakeholder | Kepentingan |
|-------------|------------|
| Developer (Risu) | Membangun dan memelihara sistem |
| Dosen Pembimbing | Validasi metodologi penelitian |
| Penguji Sidang | Evaluasi teknis dan akademis |
| Responden SUS | Evaluasi usability (10–15 orang) |

---

## 4. Arsitektur Sistem

### 4.1 Gambaran Umum

```
┌─────────────────────────────────────────────────────────────┐
│                    KAMAR PENGGUNA                           │
│                                                             │
│  ┌─────────────┐    WiFi     ┌──────────────────────────┐  │
│  │  ESP8266    │◄───────────►│    Firebase Realtime DB  │  │
│  │  (Wemos D1) │             │    (Google — Gratis)     │  │
│  │             │             └──────────────┬───────────┘  │
│  │ Sensors:    │                            │               │
│  │ • DHT11     │             ┌──────────────▼───────────┐  │
│  │ • HC-SR04x2 │             │    FastAPI ML Service    │  │
│  │             │             │  (Hugging Face Spaces)   │  │
│  │ Actuators:  │             │  • Klasifikasi kondisi   │  │
│  │ • Servo     │             │  • 4 model komparasi     │  │
│  │ • Relay     │◄────────────│  • /predict endpoint     │  │
│  │ • OLED      │  perintah   └──────────────┬───────────┘  │
│  │ • Buzzer x3 │                            │               │
│  │ • TTP223    │             ┌──────────────▼───────────┐  │
│  └─────────────┘             │   Next.js Dashboard      │  │
│                              │   (Vercel — Gratis)      │  │
│  ┌─────────────┐             │  • Live monitoring       │  │
│  │  PC Windows │◄────────────│  • Histori & analytics   │  │
│  │  (Ayumi)    │  notifikasi │  • Konfusi matrix        │  │
│  │             │             └──────────────────────────┘  │
│  │ • Wake word │                                            │
│  │ • STT/TTS   │                                            │
│  │ • IoT cmds  │                                            │
│  └─────────────┘                                            │
└─────────────────────────────────────────────────────────────┘
```

### 4.2 Alur Data Utama

#### Alur A — Monitoring Otomatis (tiap 5 detik)
```
ESP8266 baca sensor
  → Kirim JSON ke Firebase: /sensor/latest
  → FastAPI polling Firebase
  → Jalankan prediksi ML
  → Tulis hasil ke Firebase: /prediction/latest
  → Next.js dashboard update via Firebase listener
  → Ayumi (jika aktif) baca prediksi → TTS jika kondisi kritis
  → ESP8266 baca /commands/relay & /commands/servo → aktuasi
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
  → ESP8266 baca perubahan Firebase (listener)
  → Relay ON → kipas menyala
  → Ayumi TTS: "Oke, kipas sudah saya nyalakan"
  → OLED tampilkan status baru
```

### 4.3 Firebase Realtime Database Schema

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
      "20260619_203000": { ... },
      "20260619_203500": { ... }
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

## 5. Hardware Specification

### 5.1 Komponen yang Digunakan

| Komponen | Model | Jumlah | Fungsi dalam Sistem |
|----------|-------|--------|-------------------|
| Mikrokontroler | Wemos D1 Mini ESP8266 | 1 | Main controller, WiFi, Firebase client |
| Cadangan MCU | NodeMCU ESP8266 | 1 | Backup / testing |
| Sensor jarak | HC-SR04 | 2 | #1: jarak wajah ke monitor (postur), #2: presence detection kamar |
| Sensor lingkungan | DHT11 | 1 | Suhu (°C) dan kelembaban relatif (%) |
| Sentuhan | TTP223 | 1 | Tombol sentuh: toggle mode belajar / snooze alert |
| Display | OLED 0.96" I2C (blue/yellow) | 1 | Tampilkan status kondisi, label ML, timer |
| Aktuator putar | Servo SG90 | 1 | Penanda fisik mode: putar ke posisi sesuai label |
| Aktuator listrik | Relay 1 channel | 1 | Kontrol kipas / lampu (5V trigger) |
| Alert audio | Buzzer 2-pin | 3 | Pola bunyi berbeda per label kondisi |
| Tombol | Tactile Switch | 1 | Reset / manual override |

### 5.2 Pin Mapping — Wemos D1 Mini

| GPIO Wemos | Label | Komponen | Mode |
|------------|-------|----------|------|
| D1 (GPIO5) | SCL | OLED I2C | Output |
| D2 (GPIO4) | SDA | OLED I2C | Output |
| D3 (GPIO0) | TRIG1 | HC-SR04 #1 (wajah) | Output |
| D4 (GPIO2) | ECHO1 | HC-SR04 #1 (wajah) | Input |
| D5 (GPIO14) | TRIG2 | HC-SR04 #2 (presence) | Output |
| D6 (GPIO12) | ECHO2 | HC-SR04 #2 (presence) | Input |
| D7 (GPIO13) | DATA | DHT11 | Input |
| D8 (GPIO15) | SIGNAL | TTP223 | Input |
| D0 (GPIO16) | PWM | Servo SG90 | Output PWM |
| RX (GPIO3) | IN | Relay 1ch | Output |
| TX (GPIO1) | — | Buzzer #1 (utama) | Output |
| A0 | — | Buzzer #2 (sekunder) | Output (via transistor) |

> **Catatan:** Buzzer #3 opsional, bisa di-share pin dengan transistor NPN (2N2222) jika pin tidak cukup.

### 5.3 Wiring Diagram (Deskriptif)

```
DHT11:
  VCC → 3.3V Wemos
  GND → GND Wemos
  DATA → D7 (GPIO13)
  Pull-up resistor 10kΩ antara DATA dan VCC

HC-SR04 #1 (postur wajah):
  VCC → 5V eksternal (jangan dari Wemos 3.3V)
  GND → GND common
  TRIG → D3 (GPIO0)
  ECHO → D4 (GPIO2) melalui voltage divider (1kΩ + 2kΩ)
  [HC-SR04 output 5V, Wemos input max 3.3V]

HC-SR04 #2 (presence):
  VCC → 5V eksternal
  GND → GND common
  TRIG → D5 (GPIO14)
  ECHO → D6 (GPIO12) melalui voltage divider

OLED 0.96" I2C:
  VCC → 3.3V Wemos
  GND → GND Wemos
  SCL → D1 (GPIO5)
  SDA → D2 (GPIO4)
  [Default I2C address: 0x3C]

TTP223:
  VCC → 3.3V Wemos
  GND → GND Wemos
  SIG → D8 (GPIO15)

Servo SG90:
  VCC (merah) → 5V eksternal
  GND (coklat) → GND common
  Signal (oranye) → D0 (GPIO16)

Relay 1 Channel:
  VCC → 5V eksternal
  GND → GND common
  IN → RX (GPIO3) [level 3.3V cukup trigger relay 5V]
  COM/NO → kabel kipas/lampu

Buzzer (aktif/passive):
  + → TX (GPIO1) via resistor 100Ω
  - → GND
```

> ⚠️ **Penting:** Gunakan power supply eksternal 5V (min 1A) untuk HC-SR04 dan Servo. Jangan ambil 5V dari pin Wemos karena arus tidak cukup dan bisa merusak board.

---

## 6. Software Stack

### 6.1 Ringkasan Stack

| Layer | Teknologi | Platform Deploy | Biaya |
|-------|-----------|-----------------|-------|
| Firmware IoT | Arduino C++ (Arduino IDE) | ESP8266 (lokal) | Gratis |
| ML Service | Python 3.11 + FastAPI + scikit-learn | Hugging Face Spaces (CPU Basic) | Gratis selamanya |
| Database / Broker | Firebase Realtime Database | Google Firebase (Spark Plan) | Gratis selamanya |
| Frontend Dashboard | Next.js 14 + React + Tailwind CSS | Vercel | Gratis selamanya |
| Voice Assistant | Python 3.8+ (ekstensi my-ayumi) | PC Windows lokal | Gratis |
| Version Control | Git + GitHub | GitHub | Gratis |
| Code Editor | Visual Studio Code | Lokal | Gratis |
| Arduino Editor | Arduino IDE 2.x | Lokal | Gratis |

### 6.2 Firmware ESP8266 (Arduino IDE)

**Library yang dibutuhkan (install via Library Manager):**

```
ArduinoJson          → v6.x    (parse/serialize JSON)
FirebaseESP8266      → v4.x    (koneksi Firebase Realtime DB)
DHT sensor library   → v1.4.x  (baca DHT11)
Adafruit SSD1306     → v2.x    (driver OLED)
Adafruit GFX Library → v1.x    (dependency OLED)
ESP8266Servo         → v0.x    (kontrol servo di ESP8266)
NewPing              → v1.9.x  (HC-SR04 dengan timeout)
```

**Board Manager:**
- URL: `http://arduino.esp8266.com/stable/package_esp8266com_index.json`
- Board: `LOLIN(WeMos) D1 R2 & mini`
- Upload Speed: 115200
- CPU Frequency: 80 MHz

### 6.3 FastAPI ML Service (Hugging Face Spaces)

**Runtime:** Python 3.11  
**Framework:** FastAPI 0.111+  
**Deploy:** Hugging Face Spaces — SDK: Docker atau Gradio (pakai Docker untuk FastAPI murni)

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

| Method | Endpoint | Deskripsi | Auth |
|--------|----------|-----------|------|
| GET | `/` | Health check | Tidak |
| GET | `/api/room-status` | Baca sensor terbaru + prediksi ML | API Key |
| POST | `/api/predict` | Prediksi manual dengan body JSON | API Key |
| POST | `/api/control` | Kirim perintah ke ESP8266 via Firebase | API Key |
| GET | `/api/history` | Histori kondisi kamar (query param: limit, date) | API Key |
| GET | `/api/models/compare` | Perbandingan performa 4 model | API Key |
| POST | `/api/models/retrain` | Retrain model dengan dataset baru | API Key |

**Request Body `/api/predict`:**
```json
{
  "distance_face": 65.2,
  "distance_room": 120.5,
  "temperature": 28.4,
  "humidity": 72.1,
  "presence": true,
  "hour": 20,
  "session_duration": 45
}
```

**Response `/api/predict`:**
```json
{
  "label": "degraded",
  "label_id": 1,
  "confidence": 0.87,
  "model_used": "random_forest",
  "probabilities": {
    "optimal": 0.08,
    "degraded": 0.87,
    "critical": 0.05
  },
  "recommendation": "Suhu kamar mulai tinggi. Pertimbangkan nyalakan kipas.",
  "all_models": {
    "naive_bayes": { "label": "degraded", "confidence": 0.79 },
    "logistic_regression": { "label": "degraded", "confidence": 0.83 },
    "svm": { "label": "degraded", "confidence": 0.85 },
    "random_forest": { "label": "degraded", "confidence": 0.87 }
  },
  "inference_time_ms": 12.4
}
```

### 6.4 Machine Learning Pipeline

#### 6.4.1 Label Klasifikasi

| Label | ID | Kondisi | Feedback Sistem |
|-------|----|---------|----------------|
| `optimal` | 0 | Suhu 20–27°C, RH 40–60%, jarak > 50cm, < 90 menit | Tidak ada alert |
| `degraded` | 1 | Suhu 27–32°C ATAU RH > 60% ATAU jarak 35–50cm ATAU 90–120 mnt | 1 bip buzzer, OLED peringatan |
| `critical` | 2 | Suhu > 32°C ATAU RH > 75% ATAU jarak < 35cm ATAU > 120 mnt | 3 bip buzzer, servo bergerak, Ayumi bicara |

#### 6.4.2 Fitur Input Model

| Fitur | Tipe | Range | Sumber |
|-------|------|-------|--------|
| `distance_face` | float | 0–200 cm | HC-SR04 #1 |
| `distance_room` | float | 0–400 cm | HC-SR04 #2 |
| `temperature` | float | 15–45 °C | DHT11 |
| `humidity` | float | 20–100 % | DHT11 |
| `presence` | int (0/1) | 0 atau 1 | HC-SR04 #2 threshold |
| `hour` | int | 0–23 | Sistem |
| `session_duration` | int | 0–300 menit | Dihitung dari Firebase |

#### 6.4.3 Model yang Dikomparasi

```python
models = {
    "naive_bayes": GaussianNB(),
    "logistic_regression": LogisticRegression(max_iter=1000, random_state=42),
    "svm": SVC(kernel='rbf', probability=True, random_state=42),
    "random_forest": RandomForestClassifier(n_estimators=100, random_state=42)
}
```

**Metrik evaluasi:** Accuracy, Precision, Recall, F1-Score (weighted), Confusion Matrix, Inference time (ms)

**Preprocessing:** StandardScaler untuk normalisasi fitur numerik, semua scaler di-fit hanya pada training set.

**Split:** 80% training, 20% testing, stratified by label, `random_state=42`

#### 6.4.4 Dataset Collection Plan

- **Jumlah target:** 600–900 baris (200–300 per label)
- **Cara collect:** Script Python di PC membaca Firebase tiap 30 detik selama minimal 3 hari, auto-label berdasarkan kondisi aktual yang dikonfirmasi manual
- **Augmentasi:** Gaussian noise kecil (σ=0.5) pada fitur numerik untuk variasi
- **Format:** CSV dengan kolom sesuai fitur di atas + kolom `label`
- **Bahasa label:** Bahasa Inggris dalam kode (`optimal`, `degraded`, `critical`), bahasa Indonesia di UI/Ayumi

### 6.5 Next.js Dashboard

**Versi:** Next.js 14 (App Router)  
**Styling:** Tailwind CSS v3  
**Komponen UI:** shadcn/ui  
**Charting:** Recharts  
**Firebase SDK:** firebase v10 (client-side realtime listener)  
**State:** React Context + useState/useEffect  
**Package Manager:** Bun (atau npm)

**Halaman:**

| Route | Deskripsi |
|-------|-----------|
| `/` | Dashboard utama — live sensor + prediksi terkini |
| `/history` | Grafik histori kondisi per jam/hari |
| `/models` | Perbandingan performa 4 model ML (confusion matrix, F1) |
| `/control` | Panel kontrol manual relay, servo, OLED |
| `/settings` | Konfigurasi threshold, API key, nama Ayumi |

### 6.6 Ekstensi Ayumi (my-ayumi)

**File yang dimodifikasi:** `ayumi_app.py`  
**Tambahan file:** `iot_handler.py`, `room_commands.py`

**Perintah suara baru yang ditambahkan:**

| Wake phrase | Aksi |
|-------------|------|
| "kondisi kamar" / "status kamar" | GET /api/room-status → TTS rekomendasi |
| "suhu sekarang" / "suhu berapa" | Baca temperature dari Firebase → TTS |
| "nyalain kipas" / "hidupkan kipas" | POST /api/control relay ON |
| "matiin kipas" / "matikan kipas" | POST /api/control relay OFF |
| "mode belajar" / "aktifkan belajar" | Set mode + servo ke posisi belajar + timer 45 mnt |
| "mode santai" | Set mode santai + servo ke posisi santai |
| "kamar aman?" / "aman nggak?" | GET prediksi → TTS label + confidence |
| "berapa lama aku duduk" | Baca session_duration dari Firebase → TTS |

**Arsitektur ekstensi:**
```
ayumi_app.py (existing)
  ├── ayumi_core() — tidak diubah
  ├── handle_command(text) — DITAMBAH branch IoT commands
  │     ├── room_commands.py — handler baru IoT
  │     │     ├── get_room_status() → call FastAPI
  │     │     ├── control_relay(state) → call FastAPI
  │     │     ├── set_mode(mode) → call FastAPI
  │     │     └── get_session_duration() → baca Firebase
  │     └── iot_handler.py — Firebase listener background
  │           ├── listen_critical_alerts() — push ke Ayumi TTS
  │           └── update_session_timer() — hitung durasi duduk
  └── tts_speak(text) — tidak diubah
```

---

## 7. Struktur Folder Project

```
smart-room-ayumi/
│
├── firmware/                          # Arduino IDE project
│   ├── smart_room_ayumi/
│   │   ├── smart_room_ayumi.ino      # Main sketch
│   │   ├── config.h                  # WiFi, Firebase credentials
│   │   ├── sensors.h / sensors.cpp   # DHT11, HC-SR04 functions
│   │   ├── actuators.h / actuators.cpp # Servo, relay, buzzer
│   │   ├── display.h / display.cpp   # OLED functions
│   │   └── firebase_client.h         # Firebase read/write helpers
│   └── README.md
│
├── ml-service/                        # Hugging Face Spaces (FastAPI)
│   ├── app/
│   │   ├── main.py                   # FastAPI app entry point
│   │   ├── routers/
│   │   │   ├── predict.py            # /api/predict, /api/room-status
│   │   │   ├── control.py            # /api/control
│   │   │   ├── history.py            # /api/history
│   │   │   └── models.py             # /api/models/compare, /retrain
│   │   ├── ml/
│   │   │   ├── trainer.py            # Training pipeline 4 model
│   │   │   ├── predictor.py          # Inference + model selection
│   │   │   ├── evaluator.py          # Metrics, confusion matrix
│   │   │   └── models/               # Joblib files (di-generate saat train)
│   │   │       ├── naive_bayes.joblib
│   │   │       ├── logistic_regression.joblib
│   │   │       ├── svm.joblib
│   │   │       ├── random_forest.joblib
│   │   │       └── scaler.joblib
│   │   ├── firebase/
│   │   │   ├── client.py             # Firebase Admin SDK init
│   │   │   └── service_account.json  # (git-ignored, via HF Secrets)
│   │   └── utils/
│   │       ├── labels.py             # Label definitions + rekomendasi teks
│   │       └── logger.py
│   ├── dataset/
│   │   ├── raw/                      # CSV mentah dari collection
│   │   ├── processed/                # Setelah cleaning + augmentasi
│   │   └── collect_data.py           # Script collection dari Firebase
│   ├── Dockerfile                    # Untuk HF Spaces deployment
│   ├── requirements.txt
│   └── README.md
│
├── dashboard/                         # Next.js (Vercel)
│   ├── src/
│   │   ├── app/
│   │   │   ├── page.tsx              # Dashboard utama
│   │   │   ├── history/page.tsx
│   │   │   ├── models/page.tsx
│   │   │   ├── control/page.tsx
│   │   │   └── settings/page.tsx
│   │   ├── components/
│   │   │   ├── SensorCard.tsx        # Kartu suhu/RH/jarak live
│   │   │   ├── StatusBadge.tsx       # Badge label ML (optimal/degraded/critical)
│   │   │   ├── ConditionChart.tsx    # Recharts histori
│   │   │   ├── ModelCompare.tsx      # Tabel + chart perbandingan model
│   │   │   ├── ControlPanel.tsx      # Tombol relay/servo manual
│   │   │   └── OledPreview.tsx       # Preview isi OLED di web
│   │   ├── lib/
│   │   │   ├── firebase.ts           # Firebase client init
│   │   │   └── api.ts                # Fetch ke FastAPI HF Spaces
│   │   └── types/
│   │       └── sensor.ts             # TypeScript types
│   ├── public/
│   ├── .env.local                    # Firebase config (git-ignored)
│   ├── next.config.ts
│   ├── tailwind.config.ts
│   └── package.json
│
├── ayumi-extension/                   # Ekstensi Ayumi (Python, PC lokal)
│   ├── ayumi_app.py                  # File utama (modifikasi dari my-ayumi)
│   ├── iot_handler.py                # Firebase listener background
│   ├── room_commands.py              # Handler perintah IoT baru
│   ├── config.py                     # API URL, Firebase config, API key
│   └── requirements.txt
│
├── docs/
│   ├── PRD.md                        # File ini
│   ├── PLAN.md                       # Implementation plan
│   ├── DESIGN.md                     # UI design spec (opsional)
│   ├── dataset_schema.md             # Dokumentasi dataset
│   └── wiring_diagram.png            # Foto/diagram wiring fisik
│
├── .gitignore
└── README.md
```

---

## 8. Machine Learning — Detail Teknis

### 8.1 Workflow Training

```
1. Data Collection (3–5 hari)
   collect_data.py baca Firebase tiap 30 detik → simpan ke raw/data.csv

2. Labeling
   Label otomatis berdasarkan rule threshold (lihat section 6.4.1)
   Review manual minimal 10% sampel untuk validasi

3. Preprocessing
   - Drop baris dengan presence=0 (tidak relevan)
   - Handle outlier dengan IQR method
   - StandardScaler fit pada training set
   - Stratified split 80:20

4. Training
   Loop 4 model → fit → predict pada test set → simpan metrics

5. Evaluasi
   - Accuracy, Precision, Recall, F1-Score per model
   - Confusion matrix per model
   - Inference time (rata-rata 100 request)
   - Pilih model terbaik berdasarkan F1-Score weighted

6. Serialisasi
   joblib.dump() untuk setiap model + scaler

7. Deploy ke HF Spaces
   Push ke GitHub → HF Spaces rebuild otomatis dari Dockerfile
```

### 8.2 Retraining via Dashboard

- User upload CSV baru di halaman `/models` dashboard
- Dashboard POST ke `/api/models/retrain` dengan file CSV
- FastAPI jalankan ulang pipeline training
- Model baru menggantikan model lama (joblib overwrite)
- Response: metrics perbandingan model lama vs baru

---

## 9. Non-Functional Requirements

| Aspek | Target | Catatan |
|-------|--------|---------|
| Latensi sensor → Firebase | < 5 detik | Bergantung kecepatan WiFi |
| Latensi prediksi ML | < 500 ms | FastAPI + scikit-learn cukup cepat |
| Latensi perintah suara → aktuator | < 3 detik | End-to-end: STT + API + Firebase + ESP8266 |
| Akurasi ML minimum | ≥ 80% | F1-Score weighted pada test set |
| Uptime Firebase | 99.9% | Dijamin Google Spark Plan |
| Uptime HF Spaces | Best-effort | Free tier, bisa sleep — mitigasi: ESP8266 ping tiap 5 menit |
| Browser support | Chrome, Edge terbaru | Next.js dashboard |
| OS Ayumi | Windows 10/11 | Sesuai my-ayumi requirement |

---

## 10. Keamanan

### 10.1 API Key

- Semua endpoint FastAPI (kecuali `/`) membutuhkan header `X-API-Key`
- API Key disimpan di HF Spaces Secrets (environment variable), tidak di-hardcode
- Ayumi dan Next.js membaca API Key dari file `.env` lokal (git-ignored)

### 10.2 Firebase

- Firebase Realtime Database Rules: hanya izinkan read/write dari IP ESP8266 dan service account
- Service account JSON disimpan di HF Spaces Secrets
- Client-side Firebase (Next.js) hanya boleh read `/sensor` dan `/prediction`

### 10.3 Credentials yang Di-git-ignore

```
firmware/smart_room_ayumi/config.h    # WiFi password, Firebase secret
ml-service/app/firebase/service_account.json
dashboard/.env.local
ayumi-extension/config.py             # API Key, Firebase config
```

---

## 11. Evaluasi & Pengujian

### 11.1 Pengujian Fungsional

| Test Case | Skenario | Expected Result |
|-----------|----------|----------------|
| TC-01 | ESP8266 upload data sensor | Data muncul di Firebase < 5 detik |
| TC-02 | FastAPI `/api/predict` dengan data valid | Response JSON dengan label + confidence |
| TC-03 | Perintah suara "nyalain kipas" | Relay ON dalam < 3 detik |
| TC-04 | Kondisi `critical` terdeteksi | Buzzer 3 bip + Ayumi bicara |
| TC-05 | Dashboard load data live | Sensor card update tiap < 10 detik |
| TC-06 | Retrain model dari dashboard | Metrics baru tampil di halaman /models |
| TC-07 | TTP223 disentuh | Mode belajar aktif, servo bergerak, OLED update |
| TC-08 | WiFi terputus | ESP8266 reconnect otomatis dalam < 30 detik |

### 11.2 Evaluasi ML

- Confusion matrix 4 model (tampil di dashboard dan bab skripsi)
- F1-Score weighted sebagai metrik utama pemilihan model
- Inference time diukur rata-rata 100 request berturut-turut
- Laporan dibuat otomatis oleh `evaluator.py`

### 11.3 SUS (System Usability Scale)

- Responden: 10–15 orang (mahasiswa/teman)
- 10 pernyataan standar SUS, skala Likert 1–5
- Target SUS score ≥ 70 (acceptable)
- Form: Google Form, analisis manual di Excel

---

## 12. Timeline Kasar

| Fase | Kegiatan | Estimasi |
|------|----------|----------|
| 1 | Setup environment + wiring hardware | 3–5 hari |
| 2 | Firmware ESP8266 + koneksi Firebase | 5–7 hari |
| 3 | Data collection (sensor berjalan) | 3–5 hari paralel |
| 4 | ML pipeline + training + evaluasi | 5–7 hari |
| 5 | FastAPI deploy ke HF Spaces | 2–3 hari |
| 6 | Ekstensi Ayumi + perintah IoT | 3–5 hari |
| 7 | Next.js dashboard | 5–7 hari |
| 8 | Integrasi end-to-end + testing | 3–5 hari |
| 9 | SUS evaluation + dokumentasi | 3–5 hari |
| **Total** | | **~33–49 hari** |

---

## 13. Referensi & Dependency Versions (Terkunci)

```
# Python (ML Service + Ayumi Extension)
python==3.11.9
fastapi==0.111.0
uvicorn==0.30.1
scikit-learn==1.5.0
pandas==2.2.2
numpy==1.26.4
joblib==1.4.2
firebase-admin==6.5.0
SpeechRecognition==3.10.4   # Ayumi
pyttsx3==2.90               # Ayumi

# Node.js (Dashboard)
node==20.x LTS
next==14.2.x
react==18.x
tailwindcss==3.4.x
recharts==2.12.x
firebase==10.12.x

# Arduino (Firmware)
esp8266 board package==3.1.2
ArduinoJson==6.21.5
FirebaseESP8266==4.4.14
DHT_sensor_library==1.4.6
Adafruit_SSD1306==2.5.10
Adafruit_GFX==1.11.9
ESP8266Servo==0.4.0
NewPing==1.9.7
```

---

*PRD ini adalah dokumen hidup. Update setiap ada perubahan arsitektur atau keputusan teknis baru.*
