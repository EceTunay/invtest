#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Hermod Hyperloop Kontrol Arayüzü
================================

Bu program ESP32 ile USB Serial üzerinden iletişim kurar
ve Hyperloop navigasyon sistemini kontrol eder.

Kullanım:
    python hermod_gui.py

Gerekli:
    pip install pyserial

Özellikler:
    - COM Port seçimi
    - Start/Stop butonları
    - Acil Dur butonu
    - Hız girişi (-10000 ile 10000)
    - Hız, Konum, İvme ve Sıcaklık göstergeleri
    - Gerçek zamanlı veri güncelleme

Author: Hyperloop Takımı
Date: 2024
"""

import tkinter as tk
from tkinter import scrolledtext, messagebox, ttk
import serial
import serial.tools.list_ports
import threading
import time
from datetime import datetime

#=============================================================================
# KONSTANTLAR
#=============================================================================

# Seri iletişim ayarları
BAUD_RATE = 115200
DEFAULT_TIMEOUT = 0.1

# Komutlar
CMD_START = "START"
CMD_STOP = "STOP"
CMD_BRAKE = "BRAKE"
CMD_RESET = "RESET"
CMD_EMERGENCY = "EMERGENCY"
CMD_SPEED_PREFIX = "SPEED,"

# GUI davranış ayarları
# Ekran güncelleme hızı (ms) - yüksek değer = daha yavaş, daha az CPU
DISPLAY_UPDATE_INTERVAL_MS = 500
SPEED_MIN = -1000
SPEED_MAX = 10000

# Profesyonel Koyu Tema Renkleri
COLOR_BG = "#1a1a2e"           # Ana arka plan
COLOR_PANEL = "#16213e"        # Panel arka planı
COLOR_CARD = "#0f3460"         # Kart arka planı
COLOR_FG = "#ffffff"           # Ana yazı rengi
COLOR_FG_DIM = "#a0a0a0"       # Soluk yazı rengi
COLOR_ACCENT = "#e94560"       # Kırmızı vurgu
COLOR_SUCCESS = "#00d26a"      # Yeşil
COLOR_WARNING = "#ffc107"      # Sarı
COLOR_INFO = "#00b4d8"         # Mavi bilgi

# Buton renkleri
COLOR_BUTTON_START = "#00d26a"
COLOR_BUTTON_START_HOAD = "#00ff7f"
COLOR_BUTTON_STOP = "#ff4757"
COLOR_BUTTON_BRAKE = "#ffa502"
COLOR_BUTTON_RESET = "#5352ed"
COLOR_BUTTON_EMERGENCY = "#ff3838"
COLOR_BUTTON_CONNECT = "#00d26a"

#=============================================================================
# ANA UYGULAMA SINIFI
#=============================================================================

class HermodGUI:
    """
    Hermod Hyperloop Kontrol Arayüzü
    """
    
    def __init__(self, root):
        """
        Arayüzü başlat
        """
        self.root = root
        self.root.title("Hermod Hyperloop")
        self.root.geometry("1000x700")
        self.root.configure(bg=COLOR_BG)
        self.root.resizable(True, True)
        
        # Pencereyi ekranın ortasına al
        self.root.update_idletasks()
        x = (self.root.winfo_screenwidth() // 2) - (1000 // 2)
        y = (self.root.winfo_screenheight() // 2) - (700 // 2)
        self.root.geometry(f"1000x700+{x}+{y}")
        
        # Seri port değişkenleri
        self.serial_port = None
        self.is_connected = False
        self.receive_thread = None
        self.running = True
        self.display_interval_ms = DISPLAY_UPDATE_INTERVAL_MS
        self.last_display_time = 0
        self.autoscroll_var = tk.BooleanVar(value=False)
        
        # Son veriler
        self.last_status = {
            'speed': 0,
            'position': 0.0,
            'accel_x': 0.0,
            'accel_y': 0.0,
            'accel_z': 0.0,
            'temperature': 0.0,
            'state': 'IDLE'
        }
        
        # Arayüzü oluştur
        self.create_widgets()
        
        # COM portları tara
        self.refresh_ports()
        
        # Pencere kapatma olayı
        self.root.protocol("WM_DELETE_WINDOW", self.on_closing)
        
    def create_widgets(self):
        """
        Arayüz elementlerini oluştur - Modern Düzen
        """
        # ========== ÜST BAR (Bağlantı) ==========
        top_bar = tk.Frame(self.root, bg=COLOR_PANEL, height=60)
        top_bar.pack(side=tk.TOP, fill=tk.X)
        top_bar.pack_propagate(False)
        
        # Logo/Başlık
        tk.Label(top_bar, text="🚄 HERMOD", bg=COLOR_PANEL, fg=COLOR_FG,
                font=("Arial", 16, "bold")).pack(side=tk.LEFT, padx=20, pady=10)
        
        # Boşluk
        tk.Frame(top_bar, bg=COLOR_PANEL).pack(side=tk.LEFT, expand=True)
        
        # Bağlantı kontrolleri
        tk.Label(top_bar, text="Port:", bg=COLOR_PANEL, fg=COLOR_FG,
                font=("Arial", 10)).pack(side=tk.LEFT, padx=(0, 5))
        
        self.port_var = tk.StringVar()
        self.port_combo = ttk.Combobox(top_bar, textvariable=self.port_var, width=15, state="readonly")
        self.port_combo.pack(side=tk.LEFT, padx=(0, 10))
        
        self.refresh_btn = tk.Button(top_bar, text="🔄", bg=COLOR_CARD, fg=COLOR_FG,
                                    font=("Arial", 10), width=3, command=self.refresh_ports,
                                    relief="flat", bd=0)
        self.refresh_btn.pack(side=tk.LEFT, padx=(0, 10))
        
        self.connect_btn = tk.Button(top_bar, text="Bağlan", bg=COLOR_BUTTON_CONNECT, fg="white",
                                    font=("Arial", 10, "bold"), width=10, command=self.toggle_connection,
                                    relief="flat", bd=0)
        self.connect_btn.pack(side=tk.LEFT, padx=(0, 15))
        
        self.status_label = tk.Label(top_bar, text="● Bağlı Değil", bg=COLOR_PANEL, fg=COLOR_ACCENT,
                                    font=("Arial", 10))
        self.status_label.pack(side=tk.LEFT, padx=(0, 20))

        # Hız hızlı erişim (üst bar) - görünürlüğü artırmak için
        speed_bar = tk.Frame(top_bar, bg=COLOR_PANEL)
        speed_bar.pack(side=tk.LEFT, padx=(0,10))

        tk.Label(speed_bar, text="Hız:", bg=COLOR_PANEL, fg=COLOR_FG, font=("Arial", 10)).pack(side=tk.LEFT)
        self.top_speed_var = tk.StringVar(value="0")
        self.top_speed_entry = tk.Entry(speed_bar, textvariable=self.top_speed_var, width=8,
                        font=("Arial", 10), bg=COLOR_CARD, fg=COLOR_FG,
                        relief="flat", justify="center")
        self.top_speed_entry.pack(side=tk.LEFT, padx=(5,3))
        tk.Label(speed_bar, text=f"({SPEED_MIN}/{SPEED_MAX})", bg=COLOR_PANEL, fg=COLOR_FG_DIM,
            font=("Arial", 8)).pack(side=tk.LEFT, padx=(0,5))

        top_set_btn = tk.Button(speed_bar, text="Ayarla", bg=COLOR_INFO, fg="white",
                       font=("Arial", 9, "bold"), command=self.on_set_speed_top,
                       relief="flat", bd=0)
        top_set_btn.pack(side=tk.LEFT)

        # Refresh interval kontrolü
        tk.Label(top_bar, text="Güncelle (ms):", bg=COLOR_PANEL, fg=COLOR_FG, font=("Arial", 9)).pack(side=tk.LEFT, padx=(10,3))
        self.refresh_var = tk.IntVar(value=self.display_interval_ms)
        self.refresh_spin = tk.Spinbox(top_bar, from_=50, to=5000, increment=50, textvariable=self.refresh_var, width=5,
                           command=self.on_refresh_change)
        self.refresh_spin.pack(side=tk.LEFT)
        
        # ========== ANA İÇERİK ALANI (Ortalanmış, %80 ekran) ==========
        main_container = tk.Frame(self.root, bg=COLOR_BG)
        main_container.pack(fill=tk.BOTH, expand=True, padx=50, pady=30)
        
        # ========== SOL PANEL (Veriler) ==========
        left_panel = tk.Frame(main_container, bg=COLOR_PANEL, width=300)
        left_panel.pack(side=tk.LEFT, fill=tk.BOTH, expand=True, padx=(0, 15))
        left_panel.pack_propagate(False)
        
        # Veri başlığı
        tk.Label(left_panel, text="TELEMETRİ", bg=COLOR_PANEL, fg=COLOR_INFO,
                font=("Arial", 12, "bold")).pack(pady=15)
        
        # Veri kartları oluştur
        self.create_data_row(left_panel, "💨 Hız", "0.0", "m/s", "speed_value")
        self.create_data_row(left_panel, "📍 Konum", "0.00", "m", "position_value")
        self.create_data_row(left_panel, "🌡️ Sıcaklık", "0.0", "°C", "temp_value")
        self.create_data_row(left_panel, "↔️ İvme X", "0.0000", "g", "accel_x_value")
        self.create_data_row(left_panel, "↕️ İvme Y", "0.0000", "g", "accel_y_value")
        self.create_data_row(left_panel, "🔄 İvme Z", "0.0000", "g", "accel_z_value")
        
        # Sistem Durumu
        self.create_status_row(left_panel)
        
        # ========== SAĞ PANEL (Kontrol) ==========
        right_panel = tk.Frame(main_container, bg=COLOR_PANEL, width=300)
        right_panel.pack(side=tk.RIGHT, fill=tk.BOTH, expand=True, padx=(15, 0))
        right_panel.pack_propagate(False)
        
        # Kontrol başlığı
        tk.Label(right_panel, text="KONTROL", bg=COLOR_PANEL, fg=COLOR_WARNING,
                font=("Arial", 12, "bold")).pack(pady=15)
        
        # Büyük butonlar
        self.create_big_button(right_panel, "▶ BAŞLAT", COLOR_BUTTON_START, self.on_start, 180, 50)
        self.create_big_button(right_panel, "⏹ DURDUR", COLOR_BUTTON_STOP, self.on_stop, 180, 50)
        self.create_big_button(right_panel, "🛑 FREN", COLOR_BUTTON_BRAKE, self.on_brake, 180, 45)
        self.create_big_button(right_panel, "🔄 SIFIRLA", COLOR_BUTTON_RESET, self.on_reset, 180, 45)
        self.create_big_button(right_panel, "⚠️ ACİL DUR", COLOR_BUTTON_EMERGENCY, self.on_emergency, 180, 50)
        
        # Hız girişi
        tk.Label(right_panel, text="Hız Ayarı:", bg=COLOR_PANEL, fg=COLOR_FG,
                font=("Arial", 11)).pack(pady=(20, 5))
        
        speed_frame = tk.Frame(right_panel, bg=COLOR_PANEL)
        speed_frame.pack(pady=5)
        
        self.speed_var = tk.StringVar(value="0")
        self.speed_entry = tk.Entry(speed_frame, textvariable=self.speed_var, width=12,
                                    font=("Arial", 14, "bold"), bg=COLOR_CARD, fg=COLOR_FG,
                                    relief="flat", justify="center")
        self.speed_entry.pack(side=tk.LEFT, padx=5)
        
        tk.Label(speed_frame, text="(-10000/10000)", bg=COLOR_PANEL, fg=COLOR_FG_DIM,
                font=("Arial", 8)).pack(side=tk.LEFT)
        
        set_btn = tk.Button(right_panel, text="Ayarla", bg=COLOR_INFO, fg="white",
                           font=("Arial", 10, "bold"), command=self.on_set_speed,
                           relief="flat", bd=0, width=10)
        set_btn.pack(pady=10)
        
        # ========== ALT BAR (Log) ==========
        log_bar = tk.Frame(self.root, bg=COLOR_PANEL, height=150)
        log_bar.pack(side=tk.BOTTOM, fill=tk.X)
        log_bar.pack_propagate(False)
        
        tk.Label(log_bar, text="LOGS", bg=COLOR_PANEL, fg=COLOR_FG_DIM,
            font=("Arial", 9, "bold")).pack(side=tk.LEFT, anchor="w", padx=10, pady=(5, 0))
        # Auto-scroll checkbox (default off so log doesn't jump)
        tk.Checkbutton(log_bar, text="Otomatik kaydır", variable=self.autoscroll_var,
                   bg=COLOR_PANEL, fg=COLOR_FG, selectcolor=COLOR_PANEL,
                   font=("Arial", 9)).pack(side=tk.RIGHT, padx=10, pady=(5,0))
        
        self.log_text = scrolledtext.ScrolledText(log_bar, height=6, width=100,
                                                   bg="#0a0a15", fg=COLOR_FG,
                                                   font=("Consolas", 9),
                                                   relief="flat")
        self.log_text.pack(fill=tk.BOTH, expand=True, padx=10, pady=5)
        
    def create_data_row(self, parent, label, default, unit, key):
        """Veri satırı oluştur"""
        frame = tk.Frame(parent, bg=COLOR_CARD)
        frame.pack(fill=tk.X, padx=15, pady=5)
        
        tk.Label(frame, text=label, bg=COLOR_CARD, fg=COLOR_FG,
                font=("Arial", 10)).pack(side=tk.LEFT, padx=10, pady=8)
        
        value_label = tk.Label(frame, text=default, bg=COLOR_CARD, fg=COLOR_INFO,
                              font=("Arial", 12, "bold"), width=10, anchor="e")
        value_label.pack(side=tk.RIGHT, padx=(10, 5))
        
        tk.Label(frame, text=unit, bg=COLOR_CARD, fg=COLOR_FG_DIM,
                font=("Arial", 9)).pack(side=tk.RIGHT)
        
        setattr(self, f"{key}_label", value_label)
        
    def create_status_row(self, parent):
        """Durum satırı oluştur"""
        frame = tk.Frame(parent, bg=COLOR_CARD)
        frame.pack(fill=tk.X, padx=15, pady=10)
        
        tk.Label(frame, text="📊 DURUM", bg=COLOR_CARD, fg=COLOR_FG,
                font=("Arial", 10, "bold")).pack(side=tk.LEFT, padx=10)
        
        self.state_label = tk.Label(frame, text="BİLİNMIYOR", bg=COLOR_ACCENT, fg="white",
                                    font=("Arial", 11, "bold"), padx=15, pady=5)
        self.state_label.pack(side=tk.RIGHT, padx=10)
        
    def create_big_button(self, parent, text, color, command, width, height):
        """Büyük buton oluştur"""
        btn = tk.Button(parent, text=text, bg=color, fg="white",
                       font=("Arial", 11, "bold"), width=width, height=height,
                       command=command, relief="flat", bd=0)
        btn.pack(pady=5)
        
        def on_enter(e): btn.config(bg=self._lighter_color(color))
        def on_leave(e): btn.config(bg=color)
        
        btn.bind("<Enter>", on_enter)
        btn.bind("<Leave>", on_leave)
        
    def _lighter_color(self, color):
        """Rengi açık tonuna çevir"""
        color_map = {
            COLOR_BUTTON_START: "#00ff7f",
            COLOR_BUTTON_STOP: "#ff6b7a",
            COLOR_BUTTON_BRAKE: "#ffbe33",
            COLOR_BUTTON_RESET: "#6b6bef",
            COLOR_BUTTON_EMERGENCY: "#ff5555",
            COLOR_BUTTON_CONNECT: "#00ff7f",
            COLOR_INFO: "#33ccff"
        }
        return color_map.get(color, color)
        
    # =========================================================================
    # SERİ İLETİŞİM FONKSİYONLARI
    # =========================================================================
    
    def refresh_ports(self):
        """
        Mevcut COM portlarını tara
        """
        ports = serial.tools.list_ports.comports()
        port_list = [port.device for port in ports]
        
        self.port_combo['values'] = port_list
        
        if port_list:
            self.port_combo.set(port_list[0])
            self.log(f"Bulunan portlar: {', '.join(port_list)}")
        else:
            self.log("Hiç COM port bulunamadı!")
            
    def toggle_connection(self):
        """
        Bağlantıyı aç/kapa
        """
        if self.is_connected:
            self.disconnect()
        else:
            self.connect()
            
    def connect(self):
        """
        Seçilen port'a bağlan
        """
        port = self.port_var.get()
        
        if not port:
            messagebox.showerror("Hata", "Lütfen bir COM port seçin!")
            return
            
        try:
            self.serial_port = serial.Serial(port, BAUD_RATE, timeout=DEFAULT_TIMEOUT)
            self.is_connected = True
            
            self.connect_btn.config(text="Kes", bg=COLOR_BUTTON_STOP)
            self.status_label.config(text="● Bağlandı", fg=COLOR_SUCCESS)
            
            self.log(f"Bağlantı kuruldu: {port} @ {BAUD_RATE} baud")
            
            # Gönderme thread'ini başlat
            self.receive_thread = threading.Thread(target=self.receive_data, daemon=True)
            self.receive_thread.start()
            
        except Exception as e:
            messagebox.showerror("Bağlantı Hatası", str(e))
            self.log(f"Bağlantı hatası: {e}")

    def on_refresh_change(self):
        try:
            v = int(self.refresh_var.get())
            if v < 50: v = 50
            self.display_interval_ms = v
            self.log(f"Güncelleme aralığı ayarlandı: {v} ms")
        except Exception:
            pass

    def on_set_speed_top(self):
        # Top-bar speed set uses same handler but from different entry
        self.speed_var.set(self.top_speed_var.get())
        self.on_set_speed()
            
    def disconnect(self):
        """
        Bağlantıyı kes
        """
        self.running = False
        
        if self.serial_port and self.serial_port.is_open:
            self.serial_port.close()
            
        self.is_connected = False
        self.connect_btn.config(text="Bağlan", bg=COLOR_BUTTON_CONNECT)
        self.status_label.config(text="● Bağlı Değil", fg=COLOR_ACCENT)
        
        self.log("Bağlantı kesildi")
        
    def send_command(self, cmd):
        """
        Komut gönder
        """
        if not self.is_connected or not self.serial_port:
            self.log("Hata: Bağlı değil!")
            return False
            
        try:
            full_cmd = cmd + "\n"
            self.serial_port.write(full_cmd.encode('utf-8'))
            self.log(f"Gönderilen: {cmd}")
            return True
        except Exception as e:
            self.log(f"Gönderme hatası: {e}")
            return False
            
    def receive_data(self):
        """
        Veri alım thread'i
        """
        buffer = ""
        
        while self.running:
            try:
                if self.serial_port and self.serial_port.is_open:
                    if self.serial_port.in_waiting > 0:
                        data = self.serial_port.read(self.serial_port.in_waiting).decode('utf-8', errors='ignore')
                        buffer += data
                        
                        # Satır satır işle
                        while '\n' in buffer:
                            line, buffer = buffer.split('\n', 1)
                            line = line.strip()
                            
                            if line:
                                self.log(f"Alınan: {line}")
                                # Parse status and schedule UI update respecting display interval
                                self.parse_status(line)
                                
            except Exception as e:
                self.log(f"Alım hatası: {e}")
                
            time.sleep(0.01)
            
    def parse_status(self, line):
        """
        STATUS mesajını parse et
        Format: STATUS,<hiz>,<konum>,<ax>,<ay>,<az>,<sicaklik>,<durum>
        """
        try:
            if line.startswith("STATUS,"):
                parts = line.split(',')
                
                if len(parts) >= 8:
                    self.last_status['speed'] = int(parts[1])
                    self.last_status['position'] = float(parts[2])
                    self.last_status['accel_x'] = float(parts[3])
                    self.last_status['accel_y'] = float(parts[4])
                    self.last_status['accel_z'] = float(parts[5])
                    self.last_status['temperature'] = float(parts[6])
                    self.last_status['state'] = parts[7]
                    # Throttle UI updates: schedule update on main thread only every display_interval_ms
                    now = int(time.time() * 1000)
                    if (now - self.last_display_time) >= self.display_interval_ms:
                        self.last_display_time = now
                        try:
                            self.root.after(0, self.update_display)
                        except Exception:
                            # fallback: direct call (best-effort)
                            self.update_display()
                    
        except Exception as e:
            self.log(f"Parse hatası: {e} - Line: {line}")
            
    def update_display(self):
        """
        Veri göstergelerini güncelle
        """
        # Hız
        speed_value = self.last_status['speed'] / 1000.0
        self.speed_value_label.config(text=f"{speed_value:.1f}")
        
        # Konum
        self.position_value_label.config(text=f"{self.last_status['position']:.2f}")
        
        # Sıcaklık
        self.temp_value_label.config(text=f"{self.last_status['temperature']:.1f}")
        
        # İvme
        self.accel_x_value_label.config(text=f"{self.last_status['accel_x']:.4f}")
        self.accel_y_value_label.config(text=f"{self.last_status['accel_y']:.4f}")
        self.accel_z_value_label.config(text=f"{self.last_status['accel_z']:.4f}")
        
        # Durum
        state = self.last_status['state']
        self.state_label.config(text=state)
        
        # Renk güncelleme
        if state == "RUNNING":
            self.state_label.config(background=COLOR_SUCCESS)
        elif state == "BRAKING":
            self.state_label.config(background=COLOR_WARNING)
        elif state == "EMERGENCY":
            self.state_label.config(background=COLOR_ACCENT)
        elif state == "READY":
            self.state_label.config(background=COLOR_INFO)
        else:
            self.state_label.config(background=COLOR_ACCENT)
            
    # =========================================================================
    # BUTON OLAYLARI
    # =========================================================================
    
    def on_start(self):
        """
        Start butonu tıklandığında
        """
        self.send_command(CMD_START)
        
    def on_stop(self):
        """
        Stop butonu tıklandığında
        """
        self.send_command(CMD_STOP)
        
    def on_brake(self):
        """
        Brake butonu tıklandığında
        """
        self.send_command(CMD_BRAKE)
        
    def on_reset(self):
        """
        Reset butonu tıklandığında
        """
        self.send_command(CMD_RESET)
        
    def on_emergency(self):
        """
        Emergency butonu tıklandığında
        """
        if messagebox.askyesno("Acil Durum", "Acil durum komutu gönderilsin mi?"):
            self.send_command(CMD_EMERGENCY)
            
    def on_set_speed(self):
        """
        Hız ayarla butonu tıklandığında
        """
        try:
            speed = int(self.speed_var.get())
            
            if speed < -10000 or speed > 10000:
                messagebox.showerror("Hata", "Hız -10000 ile 10000 arasında olmalı!")
                return
                
            cmd = f"{CMD_SPEED_PREFIX}{speed}"
            self.send_command(cmd)
            
        except ValueError:
            messagebox.showerror("Hata", "Geçersiz hız değeri!")
            
    # =========================================================================
    # YARDIMCI FONKSİYONLAR
    # =========================================================================
    
    def log(self, message):
        """
        Log mesajı ekle
        """
        timestamp = datetime.now().strftime("%H:%M:%S")
        self.log_text.insert(tk.END, f"[{timestamp}] {message}\n")
        if self.autoscroll_var.get():
            self.log_text.see(tk.END)
        
    def on_closing(self):
        """
        Pencere kapatıldığında
        """
        if self.is_connected:
            if messagebox.askyesno("Çıkış", "Bağlantıyı kesip çıkmak istiyor musunuz?"):
                self.running = False
                self.disconnect()
                self.root.destroy()
        else:
            self.root.destroy()


#=============================================================================
# ANA PROGRAM
#=============================================================================

def main():
    """
    Ana program
    """
    root = tk.Tk()
    app = HermodGUI(root)
    root.mainloop()


if __name__ == "__main__":
    main()

