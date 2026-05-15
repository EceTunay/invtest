# TODO - Arduino Framework Port

## Hedef
STM32 Blue Pill + Arduino Framework ile çalışan Hyperloop navigasyon sistemi oluşturma.

## Değişiklik Özeti
- Sensör kodlarını STM32Cube HAL → Arduino framework port etme
- Simulation/fake data kodlarını kaldırma
- NTC: 3x sensör + ADS1115 (I2C ADC) + temp farkı + ortalama
- IMU: Sadece accelerometer (gyro kapatılacak)
- UART yapısını koruma: UART1=PC, UART2=Inverter

---

## Dosya Yapısı (TAMAMLANDI)
```
hermod_yazılım_test/
├── platformio.ini          # Arduino framework
├── include/
│   ├── config.h           # Konfigürasyon (Arduino uyumlu)
│   ├── sensors/
│   │   ├── imu.h         # MPU6050 header
│   │   ├── encoder.h     # E6B2 header
│   │   ├── optical.h     # E3FA header
│   │   └── ntc.h         # ADS1115 header (3x NTC)
│   ├── drivers/
│   │   ├── inverter_driver.h
│   │   └── modbus_rtu.h
│   └── logic/
│       ├── shared_data.h
│       ├── navigation.h
│       ├── state_machine.h
│       └── control_loop.h
├── src/
│   ├── main.cpp           # Ana program
│   ├── sensors/
│   │   ├── imu.cpp        # MPU6050 (sadece accel)
│   │   ├── encoder.cpp    # Quadrature encoder
│   │   ├── optical.cpp    # E3FA (simulation yok)
│   │   └── ntc.cpp        # ADS1115 (3x NTC)
│   ├── drivers/
│   │   ├── modbus_rtu.cpp # Modbus RTU protokolü
│   │   └── inverter_driver.cpp
│   └── logic/
│       ├── shared_data.cpp
│       ├── navigation.cpp  # Sensor fusion
│       ├── state_machine.cpp
│       └── control_loop.cpp
└── lib/
    └── README
```

---

## Yapılacaklar Listesi (TAMAMLANDI)

### Phase 1: Klasör ve Header Dosyaları
- [x] `include/sensors/` klasörü oluştur
- [x] `include/drivers/` klasörü oluştur
- [x] `include/logic/` klasörü oluştur
- [x] `src/sensors/` klasörü oluştur
- [x] `src/drivers/` klasörü oluştur
- [x] `src/logic/` klasörü oluştur
- [x] `lib/` klasörü oluştur
- [x] `include/sensors/imu.h` - IMU header (gyro olmadan)
- [x] `include/sensors/encoder.h` - Encoder header
- [x] `include/sensors/optical.h` - Optical header (simulation olmadan)
- [x] `include/sensors/ntc.h` - NTC header (ADS1115, 3x sensör)
- [x] `include/config.h` - Konfigürasyon (Arduino uyumlu)
- [x] `include/logic/shared_data.h` - Shared data yapısı
- [x] `include/logic/navigation.h` - Navigation API
- [x] `include/logic/state_machine.h` - State machine API
- [x] `include/logic/control_loop.h` - Control loop API

### Phase 1b: Driver Headers
- [x] `include/drivers/inverter_driver.h`
- [x] `include/drivers/modbus_rtu.h`

### Phase 2: Sensör Implementasyonları
- [x] `src/sensors/imu.cpp` - MPU6050 (Wire library, sadece accel)
- [x] `src/sensors/encoder.cpp` - Quadrature encoder (digitalRead)
- [x] `src/sensors/optical.cpp` - E3FA (attachInterrupt, simulation silinecek)
- [x] `src/sensors/ntc.cpp` - ADS1115 (3x NTC, fark + ortalama)

### Phase 3: Logic Implementasyonları
- [x] `src/logic/shared_data.cpp`
- [x] `src/logic/navigation.cpp` - Sensor fusion
- [x] `src/logic/state_machine.cpp` - Durum makinesi
- [x] `src/logic/control_loop.cpp` - PID ve fren kontrolü

### Phase 3b: Driver Implementasyonları
- [x] `src/drivers/modbus_rtu.cpp` - Modbus RTU protokolü
- [x] `src/drivers/inverter_driver.cpp`

### Phase 4: Main ve Entegrasyon
- [x] `src/main.cpp` - Ana program (100Hz döngü, UART komut işleme)

---

## ✅ Önemli Değişiklikler

### IMU (TAMAMLANDI)
- [x] Gyro okuma tamamen kaldırıldı
- [x] Sadece accelerometer okunuyor
- [x] Wire library kullanılıyor (DMA yok)

### NTC (TAMAMLANDI)
- [x] 3x NTC sensörü (ADS1115 ADC kanalları 0, 1, 2)
- [x] `temperature_diff_c`: max - min
- [x] `temperature_avg_c`: ortalama sıcaklık
- [x] Beta denklemi kullanılıyor

### Optical (TAMAMLANDI)
- [x] Simulation fonksiyonları tamamen kaldırıldı
- [x] `OpticalSensor_EnableSimulation()` - SILINDI
- [x] `OpticalSensor_SetSimulationSpeed()` - SILINDI
- [x] `OpticalSensor_SimulateReflector()` - SILINDI

### UART Yapısı (DEĞİŞMEYECEK)
| UART | Pinler | Kullanım |
|------|--------|----------|
| UART1 | PA9(TX), PA10(RX) | Serial Monitor (PC) |
| UART2 | PA2(TX), PA3(RX) | Inverter (RS485) |

---

## Logic Dosyaları (DEĞİŞMEDİ)
- Fonksiyon mantığı değişmedi
- Sadece platform adaptation yapıldı:
  - HAL_GetTick() → millis()
  - printf → Serial.print()
  - HAL_I2C_* → Wire.*
  - HAL_UART_* → Serial2.*

---

## Durum
**✅ TÜM DOSYALAR OLUŞTURULDU**

Sonraki adımlar:
1. `platformio.ini` dosyasını lib_deps ekle (Adafruit_ADS1X15)
2. Eski dosyaları temizle (isteğe bağlı)
3. Derleme testi yap
