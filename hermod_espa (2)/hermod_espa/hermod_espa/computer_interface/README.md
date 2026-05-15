# Hermod Bilgisayar Arayüzü

Bu klasör, ESP32 ile USB Serial üzerinden iletişim kurmak için Python arayüzünü içerir.

## 📁 Dosya Yapısı

```
computer_interface/
├── hermod_gui.py         # Ana arayüz programı
└── README.md             # Bu dosya
```

## 🚀 Kurulum ve Çalıştırma

### 1. Python Yükleme

**Windows:**
1. [python.org](https://www.python.org/downloads/) adresinden Python 3.x indir
2. Kurulumu çalıştır
3. **Önemli:** "Add Python to PATH" seçeneğini işaretle
4. "Install Now" tıkla

**macOS:**
```bash
brew install python3
```

**Linux (Ubuntu/Debian):**
```bash
sudo apt update
sudo apt install python3 python3-pip
```

### 2. Gerekli Kütüphaneyi Yükleme

Terminal veya Command Prompt'u aç ve şu komutu çalıştır:

```bash
pip install pyserial
```

### 3. Arayüzü Çalıştırma

```bash
# Klasöre git
cd hermod_yazılım_test/computer_interface

# Arayüzü çalıştır
python hermod_gui.py
```

Veya VS Code'da:
1. `hermod_gui.py` dosyasını aç
2. Sağ üstteki "Run" butonuna tıkla
3. F5 ile çalıştır

## 📋 Kullanım

### 1. COM Port Seçimi
- "Yenile" butonuna tıkla
- ESP32'nin bağlı olduğu COM portu seç
- "Bağlan" butonuna tıkla

### 2. Komutlar

| Buton | Komut | Açıklama |
|-------|-------|----------|
| START | `START` | İnverter başlat (hız: 10000) |
| STOP | `STOP` | İnverter durdur |
| BRAKE | `BRAKE` | Fren uygula |
| RESET | `RESET` | Sistem reset |
| EMERGENCY | `EMERGENCY` | Acil durum |

### 3. Hız Ayarı

Hız değerini (-10000 ile 10000 arası) girip "Ayarla" butonuna tıkla:

```
Pozitif: İleri yön (0 = dur, 10000 = tam ileri)
Negatif: Geri yön (-10000 = tam geri)
```

### 4. Gösterge Tablosu

- **HIZ:** Anlık hız (km/h)
- **KONUM:** Konum (metre)
- **İVME X/Y/Z:** 3 eksen ivme (g)
- **SICAKLIK:** Ortalama sıcaklık (°C)
- **DURUM:** Sistem durumu (IDLE/READY/RUNNING/BRAKING/EMERGENCY)

## 🔌 USB Bağlantı

```
┌─────────────┐      USB       ┌─────────────┐
│    ESP32    │ ════════════  │  BİLGİSAYAR │
│   🟦        │   Serial      │    💻       │
└─────────────┘               └─────────────┘
```

## ⚠️ Sorun Giderme

### "COM port bulunamadı" hatası
- ESP32'nin USB'ye takılı olduğundan emin ol
- Sürücülerin yüklü olduğunu kontrol et
- Farklı USB portunu dene

### "Bağlantı kurulamadı" hatası
- Doğru COM portu seçtiğinden emin ol
- Başka program (Arduino IDE) portu kullanıyor olabilir
- Portu değiştirip tekrar dene

### Veri gelmiyor
- ESP32'nin çalıştığını kontrol et
- Baud rate'in 115200 olduğunu doğrula
- Serial Monitor'u kapat (aynı portu kullanamaz)

## 📞 Destek

Sorunlar için proje ana dizinindeki TODO_ESP32_PORT.md dosyasına bak.

## 📝 Notlar

- Arayüz ESP32 USB Serial (CDC) modunu kullanır
- STM32 Blue Pill için de çalışır (USBComposite ile)
- Aynı anda sadece bir program portu kullanabilir

