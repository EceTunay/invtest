# Hermod ESP32 Projesi - TODO Listesi

## 📋 Genel Bakış
Bu proje STM32 kodlarını ESP32'ye port ediyor ve USB Serial üzerinden bilgisayar arayüzü ile iletişim kuruyor.

---

## Phase 1: ESP32 Firmware Hazırlığı

### 1.1 platformio.ini
- [ ] ESP32 environment ekle
- [ ] STM32 environment koru (ikiside çalışsın)

### 1.2 include/config.h
- [ ] ESP32 pin tanımları ekle
- [ ] Makro ile STM32/ESP32 ayrımı yap
- [ ] GPIO numaralarını ESP32'ye çevir

### 1.3 src/main.cpp
- [ ] HardwareSerial düzelt (ESP32 için)
- [ ] USB Serial iletişim kodu ekle
- [ ] Bilgisayardan gelen komutları işle

---

## Phase 2: Sensör Driver Güncelleme

### 2.1 src/sensors/imu.cpp
- [ ] Wire.begin() kontrolü (ESP32'de otomatik)

### 2.2 src/sensors/encoder.cpp
- [ ] Pin tanımları ESP32 GPIO'larına çevir

### 2.3 src/sensors/optical.cpp
- [ ] Interrupt pini ESP32 GPIO'suna çevir

### 2.4 src/sensors/ntc.cpp
- [ ] Wire.begin() kontrolü (ESP32'de otomatik)

---

## Phase 3: Bilgisayar Arayüzü (Python)

### 3.1 computer_interface/ klasörü oluştur
- [ ] hermod_gui.py dosyası oluştur
- [ ] pyserial bağımlılığı

### 3.2 Arayüz Elementleri
- [ ] COM Port seçimi
- [ ] Start butonu (hız: 10000)
- [ ] Stop butonu
- [ ] Acil Dur butonu
- [ ] Hız göstergesi
- [ ] Konum göstergesi
- [ ] İvme göstergesi (X, Y, Z)
- [ ] Sıcaklık göstergesi

---

## Phase 4: İletişim Protokolü

### 4.1 Bilgisayar → ESP32 Komutları
- [ ] `START` - İnverter başlat
- [ ] `STOP` - İnverter durdur
- [ ] `SPEED,<değer>` - Hız ayarla
- [ ] `BRAKE` - Fren uygula
- [ ] `RESET` - Reset
- [ ] `EMERGENCY` - Acil durum

### 4.2 ESP32 → Bilgisayar Verileri
- [ ] `STATUS,<hız>,<konum>,<ax>,<ay>,<az>,<temp>,<durum>`

---

## Phase 5: Test ve Doğrulama

### 5.1 Modbus RTU Testi
- [ ] ESP32 → Inverter iletişimi test et
- [ ] CRC doğrulaması çalışıyor mu?

### 5.2 Sensör Testleri
- [ ] IMU (MPU6050) okuma
- [ ] Encoder okuma
- [ ] Optik sensör interrupt
- [ ] NTC (ADS1115) okuma

### 5.3 USB Serial Testi
- [ ] Bilgisayar → ESP32 komut gönderimi
- [ ] ESP32 → Bilgisayar veri gönderimi
- [ ] Arayüz bağlantısı

---

## 📁 Dosya Yapısı

```
hermod_project/
├── 📂 esp32_firmware/
│   ├── platformio.ini              ← ESP32 + STM32
│   ├── src/
│   │   ├── main.cpp                ← USB Serial iletişim
│   │   ├── sensors/
│   │   │   ├── imu.cpp
│   │   │   ├── encoder.cpp
│   │   │   ├── optical.cpp
│   │   │   └── ntc.cpp
│   │   ├── drivers/
│   │   │   ├── modbus_rtu.cpp      ← ESP32'd çalışır!
│   │   │   └── inverter_driver.cpp
│   │   └── logic/
│   │       ├── state_machine.cpp
│   │       ├── shared_data.cpp
│   │       ├── navigation.cpp
│   │       └── control_loop.cpp
│   └── include/
│       ├── config.h                ← ESP32 Pin tanımları
│       ├── sensors/
│       ├── drivers/
│       └── logic/
│
└── 📂 computer_interface/
    ├── hermod_gui.py               ← Python arayüzü
    └── README.md
```

---

## ✅ Durum: HAZIR - BAŞLANACAK

Tarih: 2024
Proje: Hermod ESP32 Port

