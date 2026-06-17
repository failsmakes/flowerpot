# 🌱 FlowerPot — Akıllı Otomatik Bitki Sulama Sistemi v2.0

[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP8266%20%7C%20ESP32-orange)](https://platformio.org/)
[![MQTT](https://img.shields.io/badge/MQTT-Home%20Assistant%20Discovery-blue)](https://www.home-assistant.io/)
[![License](https://img.shields.io/badge/License-MIT-green)](LICENSE)

ESP8266 ve ESP32 üzerinde çalışan; toprak nemi, su deposu ve batarya durumunu izleyen, gerektiğinde otomatik sulama yapan, Telegram ve WhatsApp bildirimleri gönderen DIY IoT sulama sistemi.

---

## ✨ Özellikler

| Özellik | Açıklama |
|--------|----------|
| 🌡️ Toprak Nem Ölçümü | Capacitive veya resistive sensör, web arayüzünden kalibrasyon |
| 💧 Su Deposu İzleme | ZP7510 analog seviye sensörü (opsiyonel) |
| 🔋 Batarya Yönetimi | 2S/3S LiPo & Li-Ion, voltaj kalibrasyonu, düşük batarya koruması |
| ⚙️ Sulama Kontrolü | Histerezis tabanlı nem eşiği, sabit süreli sulama, güvenlik limitleri |
| 🔄 Servo Desteği | Özelleştirilebilir PWM (SG90, MG996R, DS3218 presetleri) |
| 🌐 Web Arayüzü | 5 sekmeli AJAX arayüz: Durum / Sulama / Kalibrasyon / Bildirimler / Güç |
| 📡 MQTT Discovery | Home Assistant otomatik entity oluşturma |
| 📱 Telegram | Bot üzerinden bildirim ve alarm |
| 💬 WhatsApp | CallMeBot API ile bildirim ve alarm |
| 💤 Deep Sleep | 3 çalışma modu: Sürekli / Hibrit / Tam Uyku |
| 🚨 Alarm Sistemi | Nem / su / batarya kritik alarmları, 12h periyodik rapor |
| 🛡️ Güvenlik | Maks pompa süresi, su/batarya koruması, watchdog, LWT |

---

## 🏗️ Mimari

```
┌──────────────────────────────────────────────────┐
│               Home Assistant                     │
│   sensor / switch / button / number entity'ler   │
└───────────────────┬──────────────────────────────┘
                    │ MQTT
        ┌───────────▼──────────┐
        │     MQTT Broker      │   (Mosquitto vb.)
        └───────────┬──────────┘
                    │
      ┌─────────────▼─────────────┐
      │      ESP8266 / ESP32      │
      │                           │
      │  ConfigManager  ←→ EEPROM │
      │  AnalogManager  ← Sensörler│
      │  WateringController       │
      │  MqttManager   → MQTT     │
      │  WebManager    → HTTP     │
      │  NotifyManager → TG / WA  │
      │  SleepManager  → DeepSleep│
      └───────────────────────────┘
             │          │
        Telegram    WhatsApp
        Bot API     CallMeBot
```

---

## 📦 Donanım

### ESP8266 Pin Haritası

```
CD4051 MUX
  S0 → D5  |  S1 → D6  |  S2 → D7  |  OUT → A0

Kanal Eşlemesi:
  CH0 → Toprak Nem Sensörü
  CH1 → Batarya Voltaj Bölücü
  CH2 → ZP7510 Su Seviye Sensörü

Diğer:
  D3 → SOIL_POWER_PIN    D1 → PUMP_PIN    D2 → SERVO_PIN

⚠️ Deep Sleep için D0 (GPIO16) → RST bağlantısı zorunludur!
```

### ESP32 Pin Haritası

```
GPIO34 → Toprak Nem    GPIO35 → Batarya    GPIO32 → Su Seviye
GPIO25 → SOIL_POWER    GPIO26 → PUMP       GPIO27 → SERVO
```

### Batarya Voltaj Bölücü

```
Batarya(+) ── R1(100kΩ) ──┬── ADC
                           R2(10kΩ)
                           GND
Oran = 11x  |  ESP8266 A0 max 1.0V!
```

---

## 🚀 Kurulum

### 1. Gereksinimler

- VS Code + PlatformIO eklentisi
- MQTT Broker (Mosquitto / Home Assistant eklentisi)

### 2. Yükle

```bash
git clone https://github.com/kullanici/flowerpot.git
cd flowerpot

# ESP8266
pio run -e esp8266 -t upload

# ESP32
pio run -e esp32 -t upload
```

### 3. İlk Açılış — WiFiManager

Cihaz **`FlowerPot-XXXXXX`** Access Point'i açar.

`192.168.4.1` adresinden şu bilgileri girin:

| Alan | Açıklama |
|------|----------|
| Cihaz Adı | MQTT topic öneki (`flowerpot1`) |
| MQTT Sunucu | Broker IP |
| MQTT Port | `1883` |
| MQTT Kullanıcı / Şifre | Gerekiyorsa |

---

## 🌐 Web Arayüzü

`http://<IP_ADRESI>/` adresine gidin. **5 sekme:**

### 📊 Durum Sekmesi
Toprak nemi, su deposu, batarya, WiFi RSSI'yi anlık gösterir. 2 saniyede bir otomatik güncellenir.

### 💧 Sulama Sekmesi
- Nem alt/üst limiti ve sulama süresi ayarı
- Manuel sulama başlat / durdur
- Otomatik sulama aç / kapat
- Güvenlik eşikleri (min batarya, min su seviyesi)

### 🔧 Kalibrasyon Sekmesi

**Toprak nem kalibrasyonu:**
1. Sensörü havada tutun → "📷 Kuru Değer Al" butonuna basın
2. Sensörü suya daldırın → "📷 Islak Değer Al" butonuna basın
3. "💾 Kaydet"

**Batarya kalibrasyonu:**
1. Multimetre ile gerçek voltajı ölçün
2. "Gerçek Voltaj" alanına girin → "🔢 Hesapla"
3. Faktör otomatik hesaplanır → "💾 Kaydet"

**Servo:** Preset seçin (SG90/MG996R/DS3218) veya custom μs değerleri girin.

### 🔔 Bildirimler Sekmesi

**Telegram kurulumu:**
1. BotFather'dan yeni bot oluşturun → Token alın
2. Bota bir mesaj gönderin, Chat ID'yi `https://api.telegram.org/bot<TOKEN>/getUpdates` ile öğrenin
3. Token ve Chat ID'yi web arayüzüne girin
4. İstediğiniz bildirimleri açın / kapatın

**WhatsApp (CallMeBot) kurulumu:**
1. `+34 644 68 24 06` numarasını WhatsApp'tan ekleyin
2. "I allow callmebot to send me messages" mesajını gönderin
3. API key'i içeren yanıtı bekleyin
4. Telefon numaranızı ve API key'i web arayüzüne girin

**Bildirim türleri:**

| Olay | Mesaj |
|------|-------|
| Sulama başladı | ✅ Sulama BAŞLADI + nem/su/batarya |
| Sulama bitti | ⏹ Sulama BİTTİ + nem/su/batarya |
| Nem çok düşük | 🚨 ALARM: Nem kritik + değerler |
| Nem çok yüksek | 🚨 ALARM: Nem yüksek + değerler |
| Su deposu kritik | 🚨 ALARM: Su kritik + değerler |
| Batarya kritik | 🚨 ALARM: Batarya kritik + değerler |
| 12h rapor | 📊 Güncel nem/su/batarya raporu |

### 💤 Güç Sekmesi

**3 çalışma modu:**

| Mod | Açıklama | Batarya |
|-----|----------|---------|
| ⚡ Sürekli Açık | WiFi + web sürekli aktif | Düşük |
| 🔄 Hibrit | Ölç→Gönder→Portal(Xsn)→Uyu | Orta |
| 💤 Deep Sleep | Ölç→Gönder→Uyu | Maksimum |

**Hibrit mod akışı:**
```
Uyan → WiFi bağlan → Ölç → MQTT/Bildirim gönder
  → Sulama gerekiyorsa bitir → Web portali aç (portal_sec)
  → [Bu sürede HA veya web'den komut alınabilir]
  → Uyu (sleep_min dakika) → Döngü
```

**Deep Sleep notu (ESP8266):** D0 pini RST'e bağlı olmalıdır!

---

## 📡 MQTT Topic Yapısı

```
{deviceName}/state/soil        → Toprak nemi (%)
{deviceName}/state/water       → Su deposu (%)
{deviceName}/state/battery_v   → Batarya voltajı (V)
{deviceName}/state/battery_pct → Batarya (%)
{deviceName}/state/rssi        → WiFi (dBm)
{deviceName}/state/pump        → Pompa (ON/OFF)
{deviceName}/state/auto        → Oto. sulama (ON/OFF)
{deviceName}/state/online      → Bağlantı (LWT)

{deviceName}/config/min        ← Nem alt limiti
{deviceName}/config/max        ← Nem üst limiti
{deviceName}/config/duration   ← Sulama süresi (sn)

{deviceName}/command/water     ← ON/OFF
{deviceName}/command/auto      ← ON/OFF
{deviceName}/command/restart   ← RESTART
```

---

## 📁 Proje Yapısı

```
flowerpot/
├── platformio.ini
├── include/
│   ├── ConfigStruct.h       EEPROM yapısı ve varsayılanlar
│   ├── ConfigManager.h
│   ├── AnalogManager.h      ADC soyutlama (CD4051/doğrudan)
│   ├── WateringController.h Sulama motoru + servo
│   ├── MqttManager.h        MQTT + HA Discovery
│   ├── WebManager.h         AsyncWebServer + REST
│   ├── NotifyManager.h      Telegram + WhatsApp
│   └── SleepManager.h       Deep sleep yönetimi
└── src/
    ├── main.cpp             Setup + Loop + alarm + 12h rapor
    ├── ConfigManager.cpp    EEPROM okuma/yazma
    ├── AnalogManager.cpp    CD4051 (8266) + ADC (32)
    ├── WateringController.cpp Pompa + servo + algoritma
    ├── MqttManager.cpp      MQTT Discovery + callback
    ├── WebManager.cpp       HTTP + AJAX UI (5 sekme)
    ├── NotifyManager.cpp    TG + WhatsApp HTTP
    └── SleepManager.cpp     deepSleep / wakeReason
```

---

## 📚 Kütüphaneler

| Kütüphane | Versiyon | Kullanım |
|-----------|----------|----------|
| ArduinoJson | ^7.0 | JSON |
| PubSubClient | ^2.8 | MQTT |
| WiFiManager | ^2.0.17 | WiFi konfigürasyon |
| ESPAsyncWebServer | ^3.1 | Async HTTP |
| ESP32Servo | ^3.0 | Servo (ESP32) |

---

## 🛡️ Güvenlik Özellikleri

- **Maks pompa süresi** — Pompa asla bu süreden fazla çalışmaz
- **Depoda su yoksa sulama engeli** — Kuru çalıştırmaya karşı koruma
- **Düşük batarya koruması** — Kritik seviyede sulama durdurulur
- **Cooldown** — Sulamadan sonra 60sn bekleme
- **LWT** — Cihaz çevrimdışı olunca HA bilgilenir
- **Watchdog** — Yazılım takılmasına karşı otomatik reset
- **HA bağımsızlığı** — HA kapalı olsa bile sistem çalışır
- **Alarm tekrar göndermeme** — Alarm durumu geçene kadar tekrar mesaj atılmaz

---

## 🗺️ Yol Haritası

- [ ] OTA güncelleme (ElegantOTA)
- [ ] Çoklu saksı desteği
- [ ] Sulama geçmişi logu
- [ ] RTC ile deep sleep 12h rapor takibi
- [ ] Pushover bildirim desteği

---

## 📄 Lisans

MIT License

---
<p align="center">Made with ❤️ for plants 🌿</p>
