# MewsCenter - Stasiun Cuaca & Sistem Peringatan Dini Bencana

![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32--S3-blue)
![License](https://img.shields.io/badge/License-MIT-green)
![Status](https://img.shields.io/badge/Status-Development-orange)

**MewsCenter** adalah sistem IoT berbasis ESP32-S3 yang dirancang untuk memantau kondisi cuaca dan memberikan peringatan dini terhadap bencana alam seperti gempa bumi dan longsor. Sistem ini mengintegrasikan berbagai sensor untuk mengumpulkan data lingkungan dan menganalisis risiko bencana secara real-time.

---

## 📋 Daftar Isi

- [🎯 Fitur Utama](#-fitur-utama)
- [📦 Persyaratan Hardware](#-persyaratan-hardware)
- [💻 Persyaratan Software](#-persyaratan-software)
- [🔧 Instalasi](#-instalasi)
- [⚙️ Konfigurasi](#-konfigurasi)
- [🚀 Cara Penggunaan](#-cara-penggunaan)
- [📡 Struktur Data MQTT](#-struktur-data-mqtt)
- [🔍 Logika Sistem](#-logika-sistem)
- [📊 Interpretasi Status](#-interpretasi-status)
- [🛠️ Troubleshooting](#-troubleshooting)
- [🤝 Kontribusi](#-kontribusi)
- [📜 Lisensi](#-lisensi)

---

## 🎯 Fitur Utama

### 🌍 Pemantauan Lingkungan
- **Suhu, Kelembapan & Tekanan Udara** - Menggunakan sensor BME280
- **Kualitas Udara** - Pemantauan kondisi atmosfer
- **Lokasi Geografis** - GPS untuk tracking lokasi stasiun

### 🌪️ Pemantauan Cuaca
- **Kecepatan Angin** - Anemometer dengan penghitungan RPM
- **Arah Angin** - 8 arah mata angin (Utara, Timur Laut, Timur, dll)
- **Curah Hujan** - Pengukuran intensitas hujan dalam mm
- **Deteksi Hujan Es** - Sensor dampak untuk mendeteksi hujan es

### ⚠️ Sistem Peringatan Dini Bencana
- **Deteksi Gempa Bumi** - 2 level peringatan (Ringan & Kuat)
- **Prediksi Risiko Longsor** - Berdasarkan kemiringan tanah dan kelembapan
- **Sistem Indikator Visual** - LED Merah/Kuning/Hijau
- **Alarm Audio** - Buzzer untuk peringatan bahaya

### 📤 Transmisi Data
- **MQTT Protocol** - Pengiriman data real-time ke broker
- **WiFi Connectivity** - Koneksi nirkabel yang stabil
- **OTA Update** - Pembaruan firmware melalui jaringan

---

## 📦 Persyaratan Hardware

### 🎛️ Mikrokontroler
| Komponen | Model | Jumlah | Keterangan |
|----------|-------|--------|------------|
| Development Board | ESP32-S3-DevKitC-1 | 1 | Main controller |

### 🔧 Sensor & Modul
| Sensor | Model | Pin | Keterangan |
|--------|-------|-----|------------|
| Akselerometer/Girosop | MPU6050 | I2C (GPIO 18, 17) | Deteksi gempa & kemiringan |
| Sensor Lingkungan | BME280 | I2C (GPIO 18, 17) | Suhu, kelembapan, tekanan |
| GPS Module | - | UART1 (GPIO 44, 43) | Lokasi geografis |
| Anemometer | - | GPIO 6 | Kecepatan angin |
| Sensor Arah Angin | - | UART2 (GPIO 10, 9) | 8 arah mata angin |
| Sensor Kelembapan Tanah | - | GPIO 5 (AO), GPIO 4 (DO) | Persentase kelembapan |
| Sensor Hujan Es | - | GPIO 7 | Deteksi dampak es |
| Sensor Curah Hujan | - | GPIO 8 | Tipping bucket |

### 💡 Output & Indikator
| Komponen | Pin | Fungsi |
|----------|-----|--------|
| LED Merah | GPIO 14 | Bahaya (Gempa Kuat / Longsor Bahaya) |
| LED Kuning | GPIO 13 | Waspada (Gempa Ringan / Longsor Siaga) |
| LED Hijau | GPIO 12 | Aman |
| Buzzer | GPIO 11 | Alarm suara |

### 🔌 Koneksi I2C
- **SDA**: GPIO 18
- **SCL**: GPIO 17
- **Pull-up**: 4.7KΩ (opsional, jika diperlukan)

---

## 💻 Persyaratan Software

### 🛠️ Tools & Platform
- [PlatformIO](https://platformio.org/) (Recommended)
- [VS Code](https://code.visualstudio.com/) dengan PlatformIO extension
- [Arduino IDE](https://www.arduino.cc/en/software) (Alternative)

### 📚 Library Dependencies
Semua library akan otomatis diunduh oleh PlatformIO berdasarkan `platformio.ini`:

```ini
lib_deps =
    adafruit/Adafruit BME280 Library @ ^2.2.4
    adafruit/Adafruit Unified Sensor @ ^1.1.14
    adafruit/Adafruit MPU6050 @ ^2.2.9
    adafruit/Adafruit NeoPixel @ ^1.12.0
    mikalhart/TinyGPSPlus @ ^1.0.3
    vshymanskyy/TinyGSM @ ^0.11.7
    knolleary/PubSubClient @ ^2.8
    bblanchon/ArduinoJson @ ^7.0.4
```

---

## 🔧 Instalasi

### 1. Clone Repository
```bash
cd D:\Coding
git clone https://github.com/your-repo/MewsCenter.git
cd MewsCenter
```

### 2. Buka di PlatformIO
- Buka VS Code
- Install PlatformIO extension
- Buka folder proyek MewsCenter
- PlatformIO akan otomatis mendeteksi proyek

### 3. Hubungkan Hardware
1. Pastikan semua sensor terhubung sesuai dengan pin configuration
2. Hubungkan ESP32-S3 ke komputer via USB
3. Pilih port COM yang benar di PlatformIO

### 4. Compile & Upload
```bash
# Melalui PlatformIO CLI
pio run -t upload

# Atau gunakan tombol upload di PlatformIO toolbar
```

---

## ⚙️ Konfigurasi

### 📝 File Konfigurasi Utama

#### 1. `platformio.ini`
Edit konfigurasi upload OTA:
```ini
[env:esp32-s3-devkitc-1]
upload_protocol = espota
upload_port = 192.168.1.100  # Ganti dengan IP ESP32 Anda
```

#### 2. `src/main.cpp` - Konfigurasi Jaringan
```cpp
// Line 14-15: Konfigurasi WiFi
const char *WIFI_SSID = "Nama_WiFi_Anda";
const char *WIFI_PASS = "Password_WiFi_Anda";

// Line 20-22: Konfigurasi MQTT
const char *MQTT_BROKER = "broker.hivemq.com"; // atau IP broker lokal
const int MQTT_PORT = 1883;
const char *MQTT_TOPIC = "weather_station/esp32s3/data";
```

### 🎛️ Parameter Threshold (Ambang Batas)

#### Deteksi Gempa
```cpp
// Line 52-53
const float QUAKE_STRONG_THRESHOLD = 2.50; // m/s² - Gempa Kuat
const float QUAKE_LIGHT_THRESHOLD = 0.80;  // m/s² - Gempa Ringan
```

#### Prediksi Longsor
```cpp
// Line 55-57
const float TILT_WARNING = 5.0;     // 5° - Sudut waspada
const float TILT_DANGER = 10.0;     // 10° - Sudut bahaya
const int SOIL_SATURATED_PCT = 80;  // 80% - Kelembapan jenuh
```

#### Durasi Alarm
```cpp
// Line 59
const unsigned long BUZZER_HOLD_MS = 5000UL; // 5 detik
```

---

## 🚀 Cara Penggunaan

### 1. Persiapan Awal
1. Pastikan semua sensor terkalibrasi dengan benar
2. Periksa koneksi WiFi dan pastikan ESP32 dapat terhubung
3. Verifikasi koneksi MQTT broker

### 2. Menjalankan Sistem
Setelah upload berhasil:
1. Buka Serial Monitor (baud rate: 115200)
2. Sistem akan otomatis:
   - Menghubungkan ke WiFi
   - Menghubungkan ke MQTT broker
   - Memulai kalibrasi MPU6050
   - Memulai pengumpulan data

### 3. Memantau Data

#### Serial Monitor
Sistem akan menampilkan output setiap 2 detik:
```
==================================================
[GEMPA] Guncangan: 0.25 m/s^2 | Status: NORMAL
[LONGSOR] Kemiringan: 2.50° | Kelembapan Tanah: 65% | Status: AMAN
[HUJAN ES] Deteksi Dampak Es: 0 kali | Curah Hujan: 0.00 mm
```

#### MQTT Client
Gunakan MQTT client (seperti MQTT Explorer, MQTTX, atau Node-RED) untuk berlangganan ke topic:
```
weather_station/esp32s3/data
```

### 4. Interpretasi Indikator LED

| LED | Status | Arti |
|-----|--------|------|
| 🟢 Hijau | NORMAL/AMAN | Semua kondisi normal |
| 🟡 Kuning | WASPADA/SIAGA | Gempa ringan atau longsor siaga |
| 🔴 Merah + 🔊 Buzzer | BAHAYA | Gempa kuat atau longsor bahaya |

### 5. OTA Update (Over-The-Air)
1. Pastikan ESP32 terhubung ke jaringan yang sama
2. Jalankan perintah upload OTA:
```bash
pio run -t upload
```
3. Sistem akan otomatis update tanpa kabel USB

---

## 📡 Struktur Data MQTT

Data dikirim dalam format JSON setiap 2 detik. Struktur lengkap:

```json
{
  "soil": {
    "percent": 65
  },
  "disaster": {
    "earthquake_status": "NORMAL",
    "guncangan_m_s2": 0.25,
    "landslide_risk": "AMAN",
    "tilt_angle": 2.50
  },
  "mpu": {
    "pitch": 1.20,
    "roll": -0.80
  },
  "bme": {
    "temp": 28.5,
    "humidity": 75.0,
    "pressure": 1013.25
  },
  "wind": {
    "speed_ms": 3.5,
    "direction": "Timur"
  },
  "rain": {
    "total_mm": 5.4,
    "hail_count": 0
  },
  "gps": {
    "lat": -6.200000,
    "lng": 106.816667
  }
}
```

### 📊 Field Descriptions

| Category | Field | Unit | Description |
|----------|-------|------|-------------|
| **Soil** | percent | % | Kelembapan tanah (0-100%) |
| **Disaster** | earthquake_status | - | NORMAL, GEMPA RINGAN, GEMPA KUAT |
| | guncangan_m_s2 | m/s² | Akselerasi gempa |
| | landslide_risk | - | AMAN, WASPADA, SIAGA, BAHAYA |
| | tilt_angle | ° | Sudut kemiringan maksimum |
| **MPU** | pitch | ° | Sudut pitch (sumbu X) |
| | roll | ° | Sudut roll (sumbu Y) |
| **BME** | temp | °C | Suhu udara |
| | humidity | % | Kelembapan udara |
| | pressure | hPa | Tekanan udara |
| **Wind** | speed_ms | m/s | Kecepatan angin |
| | direction | - | Arah angin (8 mata angin) |
| **Rain** | total_mm | mm | Total curah hujan |
| | hail_count | - | Jumlah dampak hujan es |
| **GPS** | lat | ° | Lintang |
| | lng | ° | Bujur |

---

## 🔍 Logika Sistem

### 🌍 Deteksi Gempa Bumi

Sistem menggunakan MPU6050 untuk mendeteksi getaran:

1. **Pengukuran**: Akselerasi total diukur setiap 20ms (50Hz sampling rate)
2. **Kalkulasi**: `currentGuncangan = abs(totalAccel - 9.81)` (m/s²)
3. **Klasifikasi**:
   - **NORMAL**: < 0.80 m/s²
   - **GEMPA RINGAN**: 0.80 - 2.49 m/s²
   - **GEMPA KUAT**: ≥ 2.50 m/s²

### 🏔️ Prediksi Risiko Longsor

Logika kombinasi multi-faktor:

```
BAHAYA       = (maxTiltAngle ≥ 10°) OR (maxTiltAngle ≥ 5° AND soil ≥ 80%)
SIAGA        = (soil ≥ 80% AND maxTiltAngle ≥ 5°)
WASPADA      = (maxTiltAngle ≥ 5°)
AMAN         = Semua kondisi di bawah ambang batas
```

### 🎯 Prioritas Peringatan

Sistem memprioritaskan peringatan sebagai berikut:

1. **BAHAYA UTAMA** (LED Merah + Buzzer 5 detik):
   - Gempa Kuat **ATAU**
   - Longsor Bahaya

2. **WASPADA/SIAGA** (LED Kuning):
   - Gempa Ringan **ATAU**
   - Longsor Siaga/Waspada

3. **AMAN** (LED Hijau):
   - Semua kondisi normal

### 🔄 Mute Window
Untuk mencegah feedback loop, saat buzzer berbunyi (5 detik), sistem:
- Menahan buzzer ON
- Menahan LED Merah ON
- Menghentikan pembacaan MPU sementara
- Setelah 5 detik, sistem kembali normal

---

## 📊 Interpretasi Status

### 🌍 Status Gempa (earthquake_status)

| Status | Akselerasi | Tindakan |
|--------|------------|----------|
| NORMAL | < 0.80 m/s² | Tidak ada tindakan |
| GEMPA RINGAN | 0.80 - 2.49 m/s² | LED Kuning, Waspada |
| GEMPA KUAT | ≥ 2.50 m/s² | LED Merah + Buzzer, Evakuasi |

### 🏔️ Risiko Longsor (landslide_risk)

| Status | Kondisi | Tindakan |
|--------|---------|----------|
| AMAN | Kemiringan < 5°, Kelembapan < 80% | Tidak ada tindakan |
| WASPADA | Kemiringan ≥ 5° | Pantau terus |
| SIAGA | Kemiringan ≥ 5° AND Kelembapan ≥ 80% | Siap evakuasi |
| BAHAYA | Kemiringan ≥ 10° OR (Kemiringan ≥ 5° AND Kelembapan ≥ 80%) | Evakuasi segera |

### 🎯 Kombinasi Status & Respon

| Gempa | Longsor | LED | Buzzer | Tindakan |
|-------|---------|-----|--------|----------|
| NORMAL | AMAN | 🟢 Hijau | OFF | Normal |
| NORMAL | WASPADA | 🟡 Kuning | OFF | Waspada |
| NORMAL | SIAGA | 🟡 Kuning | OFF | Siaga |
| NORMAL | BAHAYA | 🔴 Merah | ON (5s) | Evakuasi |
| RINGAN | AMAN | 🟡 Kuning | OFF | Waspada |
| RINGAN | WASPADA | 🟡 Kuning | OFF | Waspada |
| RINGAN | SIAGA | 🟡 Kuning | OFF | Siaga |
| RINGAN | BAHAYA | 🔴 Merah | ON (5s) | Evakuasi |
| KUAT | AMAN | 🔴 Merah | ON (5s) | Evakuasi |
| KUAT | WASPADA | 🔴 Merah | ON (5s) | Evakuasi |
| KUAT | SIAGA | 🔴 Merah | ON (5s) | Evakuasi |
| KUAT | BAHAYA | 🔴 Merah | ON (5s) | Evakuasi |

---

## 🛠️ Troubleshooting

### ❌ Masalah Umum & Solusi

#### 1. WiFi Tidak Terhubung
```
[WiFi] Menghubungkan...
.
.
.
```
**Solusi:**
- Periksa SSID dan password di line 14-15 `main.cpp`
- Pastikan ESP32 dalam jangkauan WiFi
- Verifikasi router tidak blocking MAC address baru

#### 2. MQTT Tidak Terhubung
```
[MQTT] Menghubungkan... Failed
```
**Solusi:**
- Periksa koneksi internet
- Coba broker alternatif: `test.mosquitto.org`
- Pastikan port 1883 tidak diblokir firewall
- Gunakan IP broker lokal jika tersedia

#### 3. MPU6050 Tidak Terdeteksi
**Solusi:**
- Periksa koneksi I2C (SDA: GPIO18, SCL: GPIO17)
- Pastikan alamat I2C benar (0x68 default)
- Tambahkan pull-up resistor 4.7KΩ jika diperlukan
- Periksa power supply (3.3V atau 5V sesuai spesifikasi)

#### 4. BME280 Tidak Terdeteksi
**Solusi:**
- Periksa koneksi I2C
- Coba alamat alternatif (0x76 atau 0x77)
- Pastikan sensor mendapatkan power yang cukup
- Periksa apakah sensor rusak

#### 5. GPS Tidak Mendapat Data
**Solusi:**
- Pastikan antenna GPS terpasang dengan benar
- Periksa koneksi UART1 (GPIO44=RX, GPIO43=TX)
- Pastikan baud rate GPS sesuai (9600 default)
- Bawa device ke luar ruangan untuk sinyal yang lebih baik

#### 6. Anemometer Tidak Berfungsi
**Solusi:**
- Periksa koneksi GPIO6
- Pastikan anemometer berputar bebas
- Verifikasi interrupt configuration
- Coba ganti mode pull-up/pull-down

#### 7. LED/Buzzer Tidak Berfungsi
**Solusi:**
- Periksa koneksi GPIO (11-14)
- Pastikan polaritas LED benar (anoda ke GPIO, katoda ke GND)
- Verifikasi buzzer aktif-high/aktif-low
- Gunakan multimeter untuk check kontinuitas

### 🔧 Debugging Tips

1. **Aktifkan Serial Monitor** (115200 baud)
2. **Periksa Output Kalibrasi MPU6050**
3. **Test Sensor Individu** dengan sketch sederhana
4. **Gunakan I2C Scanner** untuk mendeteksi device I2C
5. **Periksa Voltage** semua sensor

---

## 🤝 Kontribusi

Kontribusi sangat diterima! Silahkan ikuti langkah-langkah berikut:

1. **Fork** repository ini
2. **Buat branch** fitur baru (`git checkout -b fitur-baru`)
3. **Commit** perubahan (`git commit -m 'Tambah fitur baru'`)
4. **Push** ke branch (`git push origin fitur-baru`)
5. **Buka Pull Request**

### 📝 Panduan Kontribusi
- Gunakan naming convention yang konsisten
- Tambahkan komentar untuk kode kompleks
- Update dokumentasi jika diperlukan
- Test sebelum submit

---

## 📜 Lisensi

Proyek ini dilisensikan di bawah **MIT License** - lihat file [LICENSE](LICENSE) untuk detail.

```
MIT License

Copyright (c) 2026 MewsCenter

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

---

## 📞 Kontak

Untuk pertanyaan, saran, atau pelaporan bug:

- **Email**: [your-email@example.com](mailto:your-email@example.com)
- **GitHub Issues**: [https://github.com/your-repo/MewsCenter/issues](https://github.com/your-repo/MewsCenter/issues)

---

## 🎓 Referensi & Resources

- [ESP32-S3 Datasheet](https://www.espressif.com/en/products/socs/esp32-s3)
- [PlatformIO Documentation](https://docs.platformio.org/)
- [Adafruit MPU6050 Library](https://github.com/adafruit/Adafruit_MPU6050)
- [Adafruit BME280 Library](https://github.com/adafruit/Adafruit_BME280)
- [TinyGPS++ Library](https://github.com/mikalhart/TinyGPSPlus)
- [PubSubClient Library](https://github.com/knolleary/pubsubclient)
- [ArduinoJson Library](https://github.com/bblanchon/ArduinoJson)

---

## 📝 Catatan Rilis

### v1.0.0 (Development)
- Initial release
- Implementasi deteksi gempa bumi
- Implementasi prediksi longsor
- Integrasi MQTT
- Sistem indikator LED & buzzer
- Kalibrasi MPU6050 otomatis

---

*Dokumentasi terakhir diperbarui: Desember 2026*
