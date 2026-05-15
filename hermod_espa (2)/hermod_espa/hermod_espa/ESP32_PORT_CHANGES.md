# ESP32 Port Etme - Değişiklik Özeti

## 📋 Genel Bakış

Bu dosya, STM32 kodlarının ESP32'ye port edilirken yapılan tüm değişiklikleri özetler.

---

## ✅ DEĞİŞTİRİLEN DOSYALAR

### 1. `platformio.ini`

**Değişiklik:** ESP32 environment eklendi

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps = Wire
build_flags = 
    -DARDUINO_ARCH_ESP32
    -DESP32
```

**Eski:** Sadece STM32 environment vardı

---

### 2. `include/config.h`

**Değişiklik:** Platform tanımı ve pin tanımları eklendi

**Eski:**
```c
#define LED_PIN PC13
#define UART2_TX PA2
#define UART2_RX PA3
#define RS485_DE_PIN PB11
#define I2C_SCL_PIN PB6
#define I2C_SDA_PIN PB7
#define ENCODER_PIN_A PA6
#define ENCODER_PIN_B PA7
#define OPTICAL_INTERRUPT_PIN PA0
```

**Yeni:**
```c
#if defined(ESP32)
    #define LED_PIN              2
    #define UART2_TX            17
    #define UART2_RX            16
    #define RS485_DE_PIN        4
    #define I2C_SCL_PIN         22
    #define I2C_SDA_PIN         21
    #define ENCODER_PIN_A       35
    #define ENCODER_PIN_B       36
    #define OPTICAL_INTERRUPT_PIN   39
#else
    // STM32 pin tanımları...
#endif
```

---

### 3. `src/main.cpp`

**Değişiklikler:**

#### a) HardwareSerial tanımı
```cpp
// Eski:
// HardwareSerial Serial2(PA2, PA3);

// Yeni:
#if PLATFORM_ESP32
HardwareSerial Serial2(2);  // UART2 numarası
#endif
```

#### b) UART2 başlatma
```cpp
// Eski:
Serial2.begin(9600);

// Yeni:
#if PLATFORM_ESP32
    Serial2.begin(9600, SERIAL_8N1, UART2_RX_PIN, UART2_TX_PIN);
#else
    Serial2.begin(9600);
#endif
```

#### c) I2C başlatma
```cpp
// Eski:
Wire.begin();

// Yeni:
#if PLATFORM_ESP32
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
#else
    Wire.begin();
#endif
```

#### d) USB Serial komut işleme eklendi
- `START`, `STOP`, `SPEED,<değer>`, `BRAKE`, `RESET`, `EMERGENCY` komutları eklendi
- Bilgisayara veri gönderme fonksiyonu eklendi

---

### 4. `src/sensors/imu.cpp`

**Değişiklik:** Wire.begin() kontrolü

```cpp
// Eski:
wire.begin();

// Yeni:
#if defined(ESP32)
    // ESP32: Wire config.h'de başlatıldı
#elif defined(STM32_CORE_VERSION_MAJOR)
    // STM32 için gerekmez
#else
    wire.begin();
#endif
```

---

### 5. `src/sensors/encoder.cpp`

**Değişiklik:** Pin tanımları `config.h`'den geliyor, kod değişmedi

- Encoder A: GPIO 35
- Encoder B: GPIO 36
- Encoder Z: GPIO 39 (opsiyonel)

---

### 6. `src/sensors/optical.cpp`

**Değişiklik:** Interrupt pini `config.h`'den geliyor

- Optical Interrupt: GPIO 39
- `attachInterrupt()` aynı

---

### 7. `src/sensors/ntc.cpp`

**Değişiklik:** Wire.begin() kontrolü

```cpp
#if defined(ESP32)
    // ESP32: Wire başlatıldı
#elif defined(STM32_CORE_VERSION_MAJOR)
    // STM32 için gerekmez
#else
    Wire.begin();
#endif
```

---

### 8. `src/drivers/modbus_rtu.cpp`

**Değişiklik:** ESP32 HardwareSerial desteği eklendi

- `modbus_send_request_and_receive()` fonksiyonunda ESP32 için UART2 kullanılıyor
- STM32 HAL kodu korundu

---

## ✅ DEĞİŞTİRİLMEYEN DOSYALAR

Aşağıdaki dosyalar **hiç değişiklik gerektirmedi**:

| Dosya | Açıklama |
|-------|----------|
| `src/logic/state_machine.cpp` | Pure C++ logic |
| `src/logic/shared_data.cpp` | Pure C++ logic |
| `src/logic/navigation.cpp` | Pure C++ logic |
| `src/logic/control_loop.cpp` | Pure C++ logic |
| `src/drivers/inverter_driver.cpp` | Arduino API kullanıyor |

---

## 📊 Pin Karşılaştırma Tablosu

| Fonksiyon | STM32 Pin | ESP32 GPIO | ESP32 Pin |
|-----------|-----------|------------|-----------|
| LED | PC13 | 2 | D2 |
| UART2 TX | PA2 | 17 | D17 |
| UART2 RX | PA3 | 16 | D16 |
| RS485 DE | PB11 | 4 | D4 |
| I2C SCL | PB6 | 22 | D22 |
| I2C SDA | PB7 | 21 | D21 |
| Encoder A | PA6 | 35 | D35 |
| Encoder B | PA7 | 36 | D36 |
| Optical IRQ | PA0 | 39 | D39 |

---

## 🖥️ Bilgisayar Arayüzü (Yeni Eklendi)

### Dosya: `computer_interface/hermod_gui.py`

**Özellikler:**
- COM Port seçimi
- Start/Stop butonları
- Acil Dur butonu
- Hız girişi (-10000 ile 10000)
- Hız, Konum, İvme (X,Y,Z), Sıcaklık göstergeleri
- Sistem durumu gösterimi
- Gerçek zamanlı veri güncelleme

### Kullanım:

```bash
# pip install pyserial
cd computer_interface
python hermod_gui.py
```

---

## 📡 İletişim Protokolü

### Bilgisayar → ESP32 Komutları

| Komut | Format | Açıklama |
|-------|--------|----------|
| Start | `START\n` | İnverter başlat (10000 hız) |
| Stop | `STOP\n` | İnverter durdur |
| Speed | `SPEED,<değer>\n` | Hız ayarla |
| Brake | `BRAKE\n` | Fren uygula |
| Reset | `RESET\n` | Sistem reset |
| Emergency | `EMERGENCY\n` | Acil durum |

### ESP32 → Bilgisayar Verileri

```
STATUS,<hiz>,<konum>,<ivme_x>,<ivme_y>,<ivme_z>,<sicaklik>,<durum>
```

**Örnek:**
```
STATUS,5000,12.50,0.152,-0.021,1.023,32.5,RUNNING
```

---

## 🔧 Kurulum

### ESP32 Firmware Derleme

```bash
# PlatformIO ile derle
pio run -e esp32dev -t upload

# veya VS Code'da
# PlatformIO: Build → Upload
```

### Bilgisayar Arayüzü Çalıştırma

```bash
# pip install pyserial
python computer_interface/hermod_gui.py
```

---

## 📝 Notlar

1. **Modbus RTU:** ESP32'də çalışır (Arduino HardwareSerial kullanıyor)
2. **I2C:** ESP32'de Wire.begin(SDA, SCL) kullanılıyor
3. **Serial:** ESP32 USB CDC otomatik olarak çalışıyor
4. **Interrupt:** ESP32'de aynı `attachInterrupt()` fonksiyonu

---

## ⚠️ Dikkat

- ESP32 GPIO 34-39 **input only** pinlerdir
- ESP32'de ADC ve DAC kullanımı farklıdır (bu projede kullanılmıyor)
- ESP32'nin 3.3V seviyesine dikkat edin (sensörler 5V ise level shifter kullanın)

---

## 📞 Destek

Sorunlar için:
1. `TODO_ESP32_PORT.md` dosyasına bak
2. `computer_interface/README.md` dosyasına bak
3. Serial Monitor'den hata mesajlarını kontrol et

