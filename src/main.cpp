#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_BME280.h>
#include <Adafruit_Sensor.h>
#include <TinyGPS++.h>
#include <math.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>

// Konfigurasi Wi-Fi
const char *WIFI_SSID = "Arif";
const char *WIFI_PASS = "123456789";

// ===================================
// KONFIGURASI MQTT BROKER
// ===================================
const char *MQTT_BROKER = "broker.hivemq.com";
const int MQTT_PORT = 1883;
const char *MQTT_TOPIC = "weather_station/esp32s3/data";

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// Pin Output LED & Alarm
const int LED_RED_PIN = 14;    // GPIO14 - LED Merah (Bahaya: Gempa Kuat / Longsor Bahaya)
const int LED_YELLOW_PIN = 13; // GPIO13 - LED Kuning (Waspada: Gempa Ringan / Longsor Siaga)
const int LED_GREEN_PIN = 12;  // GPIO12 - LED Hijau (Aman)
const int BUZZER_PIN = 11;     // GPIO11 - Buzzer / Sirine

// Pin Sensor
const int SOIL_AO_PIN = 5;
const int SOIL_DO_PIN = 4;
const int I2C_SDA_PIN = 18;
const int I2C_SCL_PIN = 17;
const int WIND_SPEED_PIN = 6;
const int HAIL_SENSOR_PIN = 7;
const int BULK_RAIN_PIN = 8;

const int WIND_DIR_RX_PIN = 10;
const int WIND_DIR_TX_PIN = 9;

const int GPS_RX_PIN = 44;
const int GPS_TX_PIN = 43;
const uint32_t GPSBaud = 9600;

// ==========================================
// THRESHOLD GEMPA & LONGSOR
// ==========================================
const float QUAKE_STRONG_THRESHOLD = 2.50; // Gempa Kuat -> LED Merah + Buzzer (m/s^2)
const float QUAKE_LIGHT_THRESHOLD = 0.80;  // Gempa Ringan -> LED Kuning (m/s^2)

const float TILT_WARNING = 5.0;    // Sudut Miring Waspada (5 Derajat)
const float TILT_DANGER = 10.0;    // Sudut Miring Bahaya (10 Derajat)
const int SOIL_SATURATED_PCT = 80; // Kelembapan Tanah Jenuh Air (%)

const unsigned long BUZZER_HOLD_MS = 5000UL; // Durasi sirine berbunyi saat bahaya (5 Detik)
unsigned long lastDangerTime = 0;

// Status Kebencanaan
String statusEarthquake = "NORMAL"; // "NORMAL", "GEMPA RINGAN", "GEMPA KUAT"
String statusLandslideRisk = "AMAN";

float currentGuncangan = 0.0;
float maxTiltAngle = 0.0;
int currentPercentSoil = 0;

// Config Sensor Hujan & Anemometer
const float MM_PER_TIP = 0.30;
String kondisiCuaca = "Berawan";
volatile unsigned long rainTipCount = 0;
volatile unsigned long lastRainTime = 0;

volatile unsigned long hailImpactCount = 0;
volatile unsigned long lastHailTime = 0;
const unsigned long HAIL_DEBOUNCE_MS = 50;

volatile byte rpmcount = 0;
volatile boolean flag_anemometer = false;
volatile unsigned long last_micros_anemometer = 0;
unsigned long timeold_anemometer = 0;
const unsigned long timemeasure = 10;

float rotasi_per_detik = 0.0;
float kecepatan_meter_per_detik = 0.0;
float kecepatan_kilometer_per_jam = 0.0;

String arahAngin = "Tidak Terdeteksi";

// Hardware Objects
Adafruit_MPU6050 mpu;
Adafruit_BME280 bme;
TinyGPSPlus gps;
HardwareSerial gpsSerial(1);
HardwareSerial windDirSerial(2);

bool isBmeAvailable = false;

// Offset MPU6050
float pitchOffset = 0.0;
float rollOffset = 0.0;
float pitch = 0.0;
float roll = 0.0;
float tempMPUValue = 0.0;

// Interrupt Service Routines
void IRAM_ATTR rpm_anemometer() { flag_anemometer = true; }
void IRAM_ATTR countRainTip()
{
  rainTipCount++;
  lastRainTime = millis();
}
void IRAM_ATTR countHailImpact()
{
  if (millis() - lastHailTime > HAIL_DEBOUNCE_MS)
  {
    hailImpactCount++;
    lastHailTime = millis();
  }
}

void setupWiFi()
{
  delay(10);
  Serial.print("Menghubungkan ke WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n[WiFi] Terhubung!");
}

void reconnectMQTT()
{
  while (!mqttClient.connected())
  {
    Serial.print("[MQTT] Menghubungkan...");
    String clientId = "ESP32S3Client-";
    clientId += String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqttClient.connect(clientId.c_str()))
    {
      Serial.println(" Terhubung!");
    }
    else
    {
      delay(5000);
    }
  }
}

void calibrateVerticalPosition()
{
  Serial.println("Kalibrasi MPU6050 (Posisi Nol)...");
  float totalPitch = 0, totalRoll = 0;
  int samples = 100;

  for (int i = 0; i < samples; i++)
  {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    float rawPitch = atan2(a.acceleration.x, sqrt(a.acceleration.y * a.acceleration.y + a.acceleration.z * a.acceleration.z)) * 180.0 / M_PI;
    float rawRoll = atan2(a.acceleration.z, sqrt(a.acceleration.x * a.acceleration.x + a.acceleration.y * a.acceleration.y)) * 180.0 / M_PI;

    totalPitch += rawPitch;
    totalRoll += rawRoll;
    delay(10);
  }

  pitchOffset = totalPitch / samples;
  rollOffset = totalRoll / samples;
  Serial.printf("Offset Pitch: %.2f | Offset Roll: %.2f\n", pitchOffset, rollOffset);
}

void readWindDirection()
{
  static String inputBuffer = "";
  while (windDirSerial.available() > 0)
  {
    char c = windDirSerial.read();
    if (c == '*')
      inputBuffer = "*";
    else if (c == '#')
    {
      inputBuffer += '#';
      int a = inputBuffer.indexOf("*");
      int b = inputBuffer.indexOf("#");
      if (a != -1 && b != -1 && b > a)
      {
        String s_angin = inputBuffer.substring(a + 1, b);
        s_angin.trim();
        if (s_angin.equals("1"))
          arahAngin = "Utara";
        else if (s_angin.equals("2"))
          arahAngin = "Timur Laut";
        else if (s_angin.equals("3"))
          arahAngin = "Timur";
        else if (s_angin.equals("4"))
          arahAngin = "Tenggara";
        else if (s_angin.equals("5"))
          arahAngin = "Selatan";
        else if (s_angin.equals("6"))
          arahAngin = "Barat Daya";
        else if (s_angin.equals("7"))
          arahAngin = "Barat";
        else if (s_angin.equals("8"))
          arahAngin = "Barat Laut";
      }
      inputBuffer = "";
    }
    else if (inputBuffer.length() > 0)
    {
      inputBuffer += c;
      if (inputBuffer.length() > 20)
        inputBuffer = "";
    }
  }
}

// =========================================================
// MPU6050 & EVALUASI GEMPA BUMI & PREDIKSI LONGSOR
// =========================================================
void processMPUAndEvaluateThreats()
{
  unsigned long currentMillis = millis();

  // 1. MUTE WINDOW ANTI-FEEDBACK LOOP
  // Jika sedang dalam kondisi bahaya utama, tahan Buzzer & LED Merah
  if (currentMillis - lastDangerTime < BUZZER_HOLD_MS)
  {
    digitalWrite(BUZZER_PIN, HIGH);
    digitalWrite(LED_RED_PIN, HIGH);
    digitalWrite(LED_YELLOW_PIN, LOW);
    digitalWrite(LED_GREEN_PIN, LOW);
    return; // Skip pembacaan MPU saat buzzer berbunyi
  }
  else
  {
    digitalWrite(BUZZER_PIN, LOW);
  }

  // 2. SAMPLING MPU6050 (Setiap 20ms = 50Hz)
  static unsigned long lastMpuScan = 0;
  if (currentMillis - lastMpuScan >= 20)
  {
    lastMpuScan = currentMillis;

    sensors_event_t a, g, tempMPU;
    mpu.getEvent(&a, &g, &tempMPU);
    tempMPUValue = tempMPU.temperature;

    // A. Hitung Kemiringan Sumbu (Inclinometer)
    float rawPitch = atan2(a.acceleration.x, sqrt(a.acceleration.y * a.acceleration.y + a.acceleration.z * a.acceleration.z)) * 180.0 / M_PI;
    float rawRoll = atan2(a.acceleration.z, sqrt(a.acceleration.x * a.acceleration.x + a.acceleration.y * a.acceleration.y)) * 180.0 / M_PI;

    pitch = rawPitch - pitchOffset;
    roll = rawRoll - rollOffset;
    maxTiltAngle = max(abs(pitch), abs(roll));

    // B. Hitung Akselerasi Dinamis (Gempa)
    float totalAccel = sqrt(a.acceleration.x * a.acceleration.x +
                            a.acceleration.y * a.acceleration.y +
                            a.acceleration.z * a.acceleration.z);
    currentGuncangan = abs(totalAccel - 9.81);

    // C. Evaluasi Tingkat Gempa
    if (currentGuncangan >= QUAKE_STRONG_THRESHOLD)
    {
      statusEarthquake = "GEMPA KUAT";
    }
    else if (currentGuncangan >= QUAKE_LIGHT_THRESHOLD)
    {
      statusEarthquake = "GEMPA RINGAN";
    }
    else
    {
      statusEarthquake = "NORMAL";
    }

    // D. Evaluasi Logika Kombinasi Risiko Longsor
    bool isLandslideDanger = (maxTiltAngle >= TILT_DANGER || (maxTiltAngle >= TILT_WARNING && currentPercentSoil >= SOIL_SATURATED_PCT));
    bool isLandslideSiaga = (currentPercentSoil >= SOIL_SATURATED_PCT && maxTiltAngle >= 5.0);
    bool isLandslideWaspada = (maxTiltAngle >= TILT_WARNING);

    if (isLandslideDanger)
    {
      statusLandslideRisk = "BAHAYA";
    }
    else if (isLandslideSiaga)
    {
      statusLandslideRisk = "SIAGA";
    }
    else if (isLandslideWaspada)
    {
      statusLandslideRisk = "WASPADA";
    }
    else
    {
      statusLandslideRisk = "AMAN";
    }

    // E. Eksekusi Indikator LED & Alarm
    // BAHAYA UTAMA: Gempa Kuat ATAU Longsor Bahaya
    if (statusEarthquake == "GEMPA KUAT" || isLandslideDanger)
    {
      lastDangerTime = currentMillis; // Trigger Sirine + LED Merah selama 5 Detik
    }
    // WASPADA / SIAGA: Gempa Ringan ATAU Longsor Siaga/Waspada
    else if (statusEarthquake == "GEMPA RINGAN" || isLandslideSiaga || isLandslideWaspada)
    {
      digitalWrite(LED_RED_PIN, LOW);
      digitalWrite(LED_YELLOW_PIN, HIGH); // Lampu Kuning Menyala
      digitalWrite(LED_GREEN_PIN, LOW);
    }
    // AMAN & NORMAL
    else
    {
      digitalWrite(LED_RED_PIN, LOW);
      digitalWrite(LED_YELLOW_PIN, LOW);
      digitalWrite(LED_GREEN_PIN, HIGH); // Lampu Hijau Menyala
    }
  }
}

void setup()
{
  Serial.begin(115200);

  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_YELLOW_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_RED_PIN, LOW);
  digitalWrite(LED_YELLOW_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  setupWiFi();

  ArduinoOTA.setHostname("esp32s3-disaster-station");
  ArduinoOTA.begin();

  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setBufferSize(1024);

  gpsSerial.begin(GPSBaud, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  windDirSerial.begin(9600, SERIAL_8N1, WIND_DIR_RX_PIN, WIND_DIR_TX_PIN);

  pinMode(SOIL_AO_PIN, INPUT);
  pinMode(SOIL_DO_PIN, INPUT);
  pinMode(HAIL_SENSOR_PIN, INPUT_PULLUP);
  pinMode(WIND_SPEED_PIN, INPUT_PULLUP);
  pinMode(BULK_RAIN_PIN, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(WIND_SPEED_PIN), rpm_anemometer, RISING);
  attachInterrupt(digitalPinToInterrupt(BULK_RAIN_PIN), countRainTip, FALLING);
  attachInterrupt(digitalPinToInterrupt(HAIL_SENSOR_PIN), countHailImpact, FALLING);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  if (mpu.begin(0x68, &Wire))
  {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setFilterBandwidth(MPU6050_BAND_10_HZ);
    calibrateVerticalPosition();
  }

  if (bme.begin(0x76, &Wire) || bme.begin(0x77, &Wire))
  {
    isBmeAvailable = true;
  }
}

void loop()
{
  ArduinoOTA.handle();

  if (!mqttClient.connected())
  {
    reconnectMQTT();
  }
  mqttClient.loop();

  while (gpsSerial.available() > 0)
    gps.encode(gpsSerial.read());
  readWindDirection();

  int analogSoil = analogRead(SOIL_AO_PIN);
  currentPercentSoil = constrain(map(analogSoil, 3200, 1200, 0, 100), 0, 100);

  // Jalankan Evaluasi Gempa & Longsor
  processMPUAndEvaluateThreats();

  // Hitung RPM Anemometer
  if (flag_anemometer)
  {
    if ((micros() - last_micros_anemometer) >= 5000)
    {
      rpmcount++;
      last_micros_anemometer = micros();
    }
    flag_anemometer = false;
  }

  if ((millis() - timeold_anemometer) >= (timemeasure * 1000))
  {
    detachInterrupt(digitalPinToInterrupt(WIND_SPEED_PIN));
    rotasi_per_detik = (float)rpmcount / (float)timemeasure;
    kecepatan_meter_per_detik = ((-0.0181 * (rotasi_per_detik * rotasi_per_detik)) + (1.3859 * rotasi_per_detik) + 1.4055);
    if (kecepatan_meter_per_detik <= 1.5 || rotasi_per_detik == 0)
      kecepatan_meter_per_detik = 0.0;
    kecepatan_kilometer_per_jam = kecepatan_meter_per_detik * 3.6;
    rpmcount = 0;
    timeold_anemometer = millis();
    attachInterrupt(digitalPinToInterrupt(WIND_SPEED_PIN), rpm_anemometer, RISING);
  }

  // Publish MQTT & Serial Output Tiap 2 Detik
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 2000)
  {
    lastPrint = millis();

    float tempBME = 0.0, humBME = 0.0, pressBME = 0.0;
    if (isBmeAvailable)
    {
      tempBME = bme.readTemperature();
      humBME = bme.readHumidity();
      pressBME = bme.readPressure() / 100.0F;
    }

    float curahHujanTotal = rainTipCount * MM_PER_TIP;

    // JSON MQTT Payload
    JsonDocument doc;

    doc["soil"]["percent"] = currentPercentSoil;

    // Status Gempa & Longsor
    doc["disaster"]["earthquake_status"] = statusEarthquake;
    doc["disaster"]["guncangan_m_s2"] = currentGuncangan;
    doc["disaster"]["landslide_risk"] = statusLandslideRisk;
    doc["disaster"]["tilt_angle"] = maxTiltAngle;

    doc["mpu"]["pitch"] = pitch;
    doc["mpu"]["roll"] = roll;

    doc["bme"]["temp"] = tempBME;
    doc["bme"]["humidity"] = humBME;
    doc["bme"]["pressure"] = pressBME;

    doc["wind"]["speed_ms"] = kecepatan_meter_per_detik;
    doc["wind"]["direction"] = arahAngin;
    doc["rain"]["total_mm"] = curahHujanTotal;
    doc["rain"]["hail_count"] = hailImpactCount;

    if (gps.location.isValid())
    {
      doc["gps"]["lat"] = gps.location.lat();
      doc["gps"]["lng"] = gps.location.lng();
    }

    char jsonBuffer[1024];
    serializeJson(doc, jsonBuffer);
    mqttClient.publish(MQTT_TOPIC, jsonBuffer);

    // Debug Output
    Serial.println("==================================================");
    Serial.printf("[GEMPA] Guncangan: %.2f m/s^2 | Status: %s\n", currentGuncangan, statusEarthquake.c_str());
    Serial.printf("[LONGSOR] Kemiringan: %.2f° | Kelembapan Tanah: %d%% | Status: %s\n", maxTiltAngle, currentPercentSoil, statusLandslideRisk.c_str());
    Serial.printf("[HUJAN ES] Deteksi Dampak Es: %lu kali | Curah Hujan: %.2f mm\n", hailImpactCount, curahHujanTotal);
  }
}