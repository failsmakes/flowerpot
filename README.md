# 🌱 FlowerPot — Akıllı Otomatik Bitki Sulama Sistemi

[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP8266%20%7C%20ESP32-orange)](https://platformio.org/)
[![MQTT](https://img.shields.io/badge/MQTT-Home%20Assistant%20Discovery-blue)](https://www.home-assistant.io/)
[![License](https://img.shields.io/badge/License-MIT-green)](LICENSE)

ESP8266 ve ESP32 üzerinde çalışan, toprak nemi, su seviyesi ve batarya durumunu izleyen; gerektiğinde otomatik sulama yapan DIY IoT sistemi.

---

## ✨ Özellikler

| Özellik | Açıklama |
|--------|----------|
| 🌡️ Toprak Nem Ölçümü | Capacitive veya resistive sensör, ayarlanabilir kalibrasyon |
| 💧 Su Deposu İzleme | ZP7510 analog seviye sensörü (opsiyonel) |
| 🔋 Batarya Yönetimi | 2S/3S LiPo & Li-Ion, voltaj kalibrasyonu, düşük batarya koruması |
| ⚙️ Sulama Kontrolü | Histerezis tabanlı nem eşiği, sabit süreli sulama, güvenlik limitleri |
| 🔄 Servo Desteği | Özelleştirilebilir PWM zamanlaması (SG90, MG996R vb.) |
| 🌐 Web Arayüzü | AJAX tabanlı, karanlık tema, gerçek zamanlı güncelleme |
| 📡 MQTT | Home Assistant MQTT Discovery ile otomatik entity oluşturma |
| 📱 REST API | JSON tabanlı `/api/status` ve `/api/config` endpoint'leri |
| 🔌 WiFiManager | İlk açılışta Access Point + yapılandırma portalı |
| 🛡️ Güvenlik | Maks pompa süresi, depoda su yoksa engelleme, watchdog |
| 🔧 OTA Ready | ArduinoOTA / ElegantOTA ile kablosuz güncelleme eklenebilir |

---

## 🏗️ Mimari

```
┌─────────────────────────────────────────────────────┐
│                  Home Assistant                     │
│  sensor / switch / button / number entity'leri      │
└─────────────────────┬───────────────────────────────┘
                      │ MQTT
          ┌───────────▼───────────┐
          │     MQTT Broker       │
          │  (Mosquitto vb.)      │
          └───────────┬───────────┘
                      │
        ┌─────────────▼─────────────┐
        │    ESP8266 / ESP32        │
        │                           │
        │  ┌─────────────────────┐  │
        │  │  ConfigManager      │  │  ← EEPROM ayar yönetimi
        │  │  AnalogManager      │  │  ← CD4051 (8266) / ADC (32)
        │  │  WateringController │  │  ← Sulama algoritması
        │  │  MqttManager        │  │  ← MQTT + HA Discovery
        │  │  WebManager         │  │  ← AsyncWebServer + REST
        │  └─────────────────────┘  │
        │                           │
        │  Toprak Nem Sensörü       │
        │  Su Seviye Sensörü (opt.) │
        │  Batarya Bölücü           │
        │  Pompa Rölesi             │
        │  Servo (opsiyonel)        │
        └───────────────────────────┘
```

---

## 📦 Donanım Bağlantıları

### ESP8266 (NodeMCU v2)

```
CD4051 MUX
  S0  → D5
  S1  → D6
  S2  → D7
  OUT → A0

CD4051 Kanal Eşlemesi:
  CH0 → Toprak Nem Sensörü
  CH1 → Batarya Voltaj Bölücü
  CH2 → ZP7510 Su Seviye Sensörü

Diğer:
  D3  → SOIL_POWER_PIN (sensör besleme)
  D1  → PUMP_PIN (pompa röle)
  D2  → SERVO_PIN
```

### ESP32 (DevKitC)

```
GPIO34 → Toprak Nem Sensörü (ADC1)
GPIO35 → Batarya Voltaj Bölücü (ADC1)
GPIO32 → ZP7510 Su Seviye Sensörü (ADC1)
GPIO25 → SOIL_POWER_PIN (sensör besleme)
GPIO26 → PUMP_PIN (pompa röle)
GPIO27 → SERVO_PIN
```

### Batarya Voltaj Bölücü

```
Batarya(+) ─── R1(100kΩ) ─┬─ ADC Pin
                            │
                           R2(10kΩ)
                            │
                           GND
```

> **Not:** ESP8266 A0 pini max 1.0V kabul eder. Bölücü oranını buna göre hesaplayın.

---

## 🚀 Kurulum

### 1. Gereksinimler

- [PlatformIO IDE](https://platformio.org/platformio-ide) veya VS Code + PlatformIO eklentisi
- MQTT Broker (Mosquitto, Home Assistant Mosquitto eklentisi vb.)
- Home Assistant (opsiyonel, ama önerilir)

### 2. Projeyi İndirin

```bash
git clone https://github.com/kullanici/flowerpot.git
cd flowerpot
```

### 3. Derleyin ve Yükleyin

```bash
# ESP8266 için
pio run -e esp8266 -t upload

# ESP32 için
pio run -e esp32 -t upload
```

### 4. İlk Açılış — WiFiManager

Cihaz ilk açılışta **`FlowerPot-XXXXXX`** adlı bir Access Point oluşturur.

1. Telefonunuzdan bu ağa bağlanın
2. Tarayıcıda `192.168.4.1` adresine gidin
3. Aşağıdaki bilgileri girin:

| Alan | Açıklama |
|------|----------|
| Cihaz Adı | MQTT topic öneki (örn: `flowerpot1`) |
| WiFi SSID | Ev ağınız |
| WiFi Şifre | Ağ şifresi |
| MQTT Sunucu | Broker IP (örn: `192.168.1.10`) |
| MQTT Port | Genellikle `1883` |
| MQTT Kullanıcı | Broker kullanıcı adı (boş bırakılabilir) |
| MQTT Şifre | Broker şifresi (boş bırakılabilir) |

4. "Kaydet" butonuna basın — cihaz yeniden başlar ve bağlanır.

---

## 🌐 Web Arayüzü

Cihaz ağa bağlandıktan sonra IP adresini Serial Monitor'dan veya router'ınızdan öğrenin.

Tarayıcıda `http://<IP_ADRESI>/` adresine gidin:

```
┌─────────────────────────────────────────┐
│  🌱 FlowerPot                           │
│                                         │
│  Toprak Nemi    Su Deposu    Batarya    │
│     45%           78%         82%       │
│  ████████░░  ██████████  ████████░     │
│                                         │
│  Nem Alt Limiti: [35]                   │
│  Nem Üst Limiti: [55]                   │
│  Sulama Süresi : [10] sn                │
│  [ 💾 Kaydet ]                          │
│                                         │
│  [ 💧 Manuel Sulama ]                   │
│  [ ⛔ Sulamayı Durdur ]                 │
│  [ 🔄 Oto. Sulama: AÇIK ]              │
└─────────────────────────────────────────┘
```

### REST API

```http
GET  /api/status         → Tüm sensör verisi (JSON)
POST /api/config         → Nem eşiği ve süre ayarı
POST /api/water          → Manuel sulama başlat/durdur
POST /api/auto           → Otomatik sulama aç/kapat
```

**GET /api/status** yanıt örneği:
```json
{
  "soil": 45,
  "water": 78,
  "battery_v": "7.85",
  "battery": 82,
  "rssi": -58,
  "pump": false,
  "auto": true,
  "min": 35,
  "max": 55,
  "duration": 10,
  "device": "flowerpot1",
  "uptime": 3600
}
```

---

## 📡 MQTT Entegrasyonu

### Topic Yapısı

```
{deviceName}/state/soil          → Toprak nemi (%)
{deviceName}/state/water         → Su deposu (%)
{deviceName}/state/battery_v     → Batarya voltajı (V)
{deviceName}/state/battery_pct   → Batarya (%)
{deviceName}/state/rssi          → WiFi sinyal (dBm)
{deviceName}/state/pump          → Pompa durumu (ON/OFF)
{deviceName}/state/auto          → Oto. sulama (ON/OFF)
{deviceName}/state/online        → Bağlantı durumu (true/false)

{deviceName}/config/min          → Nem alt limiti (%) ← Okunur/Yazılır
{deviceName}/config/max          → Nem üst limiti (%) ← Okunur/Yazılır
{deviceName}/config/duration     → Sulama süresi (sn) ← Okunur/Yazılır

{deviceName}/command/water       → ON = sulama başlat, OFF = durdur
{deviceName}/command/auto        → ON/OFF otomatik sulama
{deviceName}/command/restart     → RESTART komutu
```

### Home Assistant MQTT Discovery

Cihaz her bağlandığında aşağıdaki entity'leri otomatik oluşturur:

| Entity | Tip | Açıklama |
|--------|-----|----------|
| Toprak Nemi | `sensor` | % |
| Su Deposu | `sensor` | % |
| Batarya Voltajı | `sensor` | V |
| Batarya | `sensor` | % |
| WiFi RSSI | `sensor` | dBm |
| Pompa | `switch` | Manuel kontrol |
| Otomatik Sulama | `switch` | Otomasyonu aç/kapat |
| Manuel Sulama | `button` | Tek tıkla sulama |
| Yeniden Başlat | `button` | ESP'yi resetle |
| Nem Alt Limiti | `number` | 0–100% |
| Nem Üst Limiti | `number` | 0–100% |
| Sulama Süresi | `number` | 1–60 sn |

> **Discovery topic formatı:** `homeassistant/{component}/{deviceName}/{objectId}/config`

---

## ⚙️ Sulama Algoritması

```
Her {measureIntervalSec} saniyede bir:
  ├─ Toprak nemi ölç
  ├─ Su deposu ölç
  └─ Batarya kontrol et

Otomatik sulama aktifse:
  nem < minMoisture?
    ├─ Batarya < minBatteryPercent? → ENGELLE
    ├─ Su < minWaterLevelPercent?   → ENGELLE
    └─ Tamam → Sulama başlat ({wateringDurationSec} sn)
                  ↓
              Pompa AÇIK + Servo AÇ (paralel)
                  ↓
              Süre dolunca KAPAT
                  ↓
              60 sn cooldown (sensörün dengelenmesi için)
```

---

## 🔧 Ayarlar ve Kalibrasyon

### Toprak Nem Sensörü Kalibrasyonu

1. Web arayüzüne gidin → `/api/status` ile ham ADC değerini okuyun
2. Sensörü havada tutun → `soilDryValue` olarak kaydedin
3. Sensörü suya daldırın → `soilWetValue` olarak kaydedin

EEPROM'daki varsayılanlar:
```
soilDryValue = 3200   (capacitive, havada)
soilWetValue = 1200   (capacitive, suda)
```

### Batarya Kalibrasyon Faktörü

Gerçek voltaj / ölçülen voltaj = kalibrasyon faktörü

```
Örnek: Gerçek 8.20V, ölçülen 8.05V
Faktör = 8.20 / 8.05 = 1.0186
```

MQTT üzerinden ayarlamak için:
```
{deviceName}/config → batteryCalibrationFactor: 1.0186
```

### Servo Ayarları

| Servo Modeli | MinUs | MaxUs |
|-------------|-------|-------|
| SG90 / MG90S | 500 | 2400 |
| MG996R | 1000 | 2000 |
| DS3218 | 500 | 2500 |

---

## 📁 Proje Yapısı

```
flowerpot/
├── platformio.ini              # ESP8266 + ESP32 ortamları
├── include/
│   ├── ConfigStruct.h          # EEPROM yapısı ve varsayılanlar
│   ├── ConfigManager.h
│   ├── AnalogManager.h         # ADC soyutlama katmanı
│   ├── WateringController.h    # Sulama motoru
│   ├── MqttManager.h           # MQTT + HA Discovery
│   └── WebManager.h            # AsyncWebServer + REST API
└── src/
    ├── main.cpp                # Setup + Loop
    ├── ConfigManager.cpp       # EEPROM okuma/yazma
    ├── AnalogManager.cpp       # CD4051 (8266) + ADC (32)
    ├── WateringController.cpp  # Pompa + Servo + algoritma
    ├── MqttManager.cpp         # MQTT Discovery + callback
    └── WebManager.cpp          # HTTP sunucusu + AJAX UI
```

---

## 📚 Kullanılan Kütüphaneler

| Kütüphane | Versiyon | Kullanım |
|-----------|----------|----------|
| ArduinoJson | ^7.0 | JSON serializasyon |
| PubSubClient | ^2.8 | MQTT |
| WiFiManager | ^2.0.17 | WiFi yapılandırma |
| ESPAsyncWebServer | ^3.1 | Async HTTP sunucu |
| ESP32Servo | ^3.0 | Servo (ESP32) |

---

## 🛡️ Güvenlik Özellikleri

- **Maks pompa süresi:** `maxWateringDurationSec` — pompa hiçbir zaman bu süreden fazla çalışmaz
- **Depoda su yoksa engelleme:** Su seviyesi düşükse sulama başlatılmaz
- **Düşük batarya koruması:** Batarya kritik seviyenin altındaysa sulama durdurulur
- **Cooldown süresi:** Sulamadan sonra 60 sn bekleme (sensör dengelenmesi)
- **LWT (Last Will Testament):** Cihaz çevrimdışı olduğunda HA'ya bildirim
- **Watchdog Timer:** Yazılım takılmasına karşı otomatik yeniden başlatma
- **Home Assistant bağımsızlığı:** HA kapalı olsa bile sistem kendi başına çalışır

---

## 🗺️ Yol Haritası

- [ ] OTA (Over-the-Air) güncelleme (ElegantOTA)
- [ ] Deep sleep modu (batarya optimizasyonu)
- [ ] Çoklu saksı desteği (tek MQTT broker, N cihaz)
- [ ] Sensör kalibrasyonu web arayüzünden
- [ ] Sulama geçmişi logu
- [ ] Telegram / Pushover bildirim entegrasyonu

---

## 📄 Lisans

MIT License — Özgürce kullanabilir, değiştirebilir ve dağıtabilirsiniz.

---

<p align="center">Made with ❤️ for plants 🌿</p>
