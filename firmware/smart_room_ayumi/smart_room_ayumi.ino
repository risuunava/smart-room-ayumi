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

#define DHT_PIN     0     
#define DHT_TYPE    DHT11
#define TRIG1       14    
#define ECHO1       12    
#define TRIG2       13    
#define ECHO2       15    
#define SERVO_PIN   2    
#define RELAY_PIN   3     
#define BUZZ_PIN    16  
#define TTP_PIN     A0  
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

// ===== FORWARD DECLARATIONS =====
void sendSensorData();
void checkCommands();
void applyPredictionFeedback(String label);
void toggleStudyMode();
void beep(int times);
void showOLED(const char* line1, const char* line2);
void updateOLEDSensor(float temp, float hum, float dist);

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n===== Ayumi Booting =====");

  // Pin modes
  Serial.println("[1/6] Pin modes...");
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZ_PIN,  OUTPUT);
  pinMode(TTP_PIN,   INPUT);
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZ_PIN,  LOW);

  // Servo
  Serial.println("[2/6] Servo init...");
  myServo.attach(SERVO_PIN);
  myServo.write(0);
  delay(500);

  // OLED
  Serial.println("[3/6] OLED init...");
  Wire.begin(4, 5);   // SDA=GPIO4 (D2), SCL=GPIO5 (D1)
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("  >> OLED ERROR: tidak terdeteksi di 0x3C");
  } else {
    Serial.println("  >> OLED OK");
  }
  showOLED("Connecting...", "");

  // DHT
  Serial.println("[4/6] DHT init...");
  dht.begin();

  // WiFi dengan timeout 20 detik
  Serial.println("[5/6] WiFi connecting...");
  Serial.println("  SSID: " + String(WIFI_SSID));
  
  // Set mode Station (bukan Access Point) dan clear connection lama
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - wifiStart > 20000) {
      Serial.println("\n  >> WiFi GAGAL! Cek SSID/password di config.h");
      Serial.println("  >> Restarting in 5 seconds...");
      showOLED("WiFi GAGAL!", "Cek config.h");
      delay(5000);
      ESP.restart();
    }
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n  >> WiFi OK: " + WiFi.localIP().toString());

  // Firebase
  Serial.println("[6/6] Firebase init...");
  config.host                       = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  Serial.println("  >> Firebase OK");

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
  if (analogRead(TTP_PIN) > 500) {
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
