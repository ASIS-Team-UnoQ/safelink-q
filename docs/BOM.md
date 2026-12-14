# Malzeme listesi (BOM) — SafeLink Q

Projede **gerçekten kullanılan** parçalar. Robotistan’da satılan ürünler Robotistan ürün sayfasına bağlanır; yalnızca orada olmayanlar için başka kaynak verilir.

Bağlantılar: [wiring-panel.md](wiring-panel.md) · [wiring-esp-node.md](wiring-esp-node.md)

---

## 1. Kabin paneli (Arduino UNO Q)

| # | Ürün | Adet | Görevi | Link | Not |
|---|------|------|--------|------|-----|
| 1 | Arduino UNO Q | 1 | Merkez kart: Linux (AI, web, UDP) + MCU (panel I/O) | TODO: Robotistan linki | |
| 2 | 0.96" OLED SSD1306 (I2C, 128×64) | 1 | Durum ekranı (`NORMAL`, `UYARI`, `STOP · Zone 1`, `MUTE`) | TODO: Robotistan linki | D20 SDA / D21 SCL, adres `0x3C` |
| 3 | 2 kanal 5V röle kartı | 1 | Makine enable hattı (CH1) | TODO: Robotistan linki | Active-LOW, D7 |
| 4 | 16 mm mantar buton | 3 | Z1 acil stop · Z2 ACK · Z3 MUTE | TODO: Robotistan linki | NO kontak → GND; D2 / D3 / D4 |
| 5 | 12 mm ON-OFF kilit anahtarı | 1 | KEY RESET (STOP’tan çıkış) | TODO: Robotistan linki | D5 |
| 6 | Yeşil anlık buton | 1 | START (`ARMED → NORMAL`) | TODO: Robotistan linki | D6 |
| 7 | Aktif buzzer | 1 | Panel uyarı / STOP sesi | TODO: Robotistan linki | D8; düz HIGH/LOW. TODO: takılı mı doğrula |
| 8 | 5 mm RGB LED (ortak katot) | 1 | Panel durum rengi | TODO: Robotistan linki | D9 / D10 / D11. TODO: takılı mı doğrula |
| 9 | 330 Ω direnç | 3 | Panel RGB akım sınırlama | TODO: Robotistan linki | Direnç paketinden |
| 10 | Orta boy breadboard | 1 | Prototip bağlantı | TODO: Robotistan linki | |
| 11 | Jumper kablo (E-E + E-D) | 1 set | Bağlantılar | TODO: Robotistan linki | |
| 12 | 5V 2A DC adaptör | 1 | Panel besleme | TODO: Robotistan linki | |

## 2. Kamera düğümü (ESP32-CAM, forklift arkası)

| # | Ürün | Adet | Görevi | Link | Not |
|---|------|------|--------|------|-----|
| 13 | ESP32-CAM (AI Thinker) | 1 | Kamera düğümü, Wi‑Fi hotspot, yerel alarm | TODO: Robotistan linki | |
| 14 | RHYX M21-45 kamera modülü (GC2145) | 1 | Görüntü kaynağı | TODO: Robotistan linki | Donanım JPEG yok → yazılım JPEG, QVGA |
| 15 | FTDI USB-seri dönüştürücü (3.3V/5V) | 1 | ESP32-CAM programlama | TODO: Robotistan linki | Yalnızca yükleme için |
| 16 | 5 mm RGB LED (ortak anot) | 1 | Seviye rengi (yeşil/sarı/turuncu/kırmızı, link kaybı mavi) | TODO: Robotistan linki | R GPIO 14 · G GPIO 2 · B GPIO 15; uzun bacak 3V3 |
| 17 | 330 Ω direnç | 3 | RGB akım sınırlama | TODO: Robotistan linki | Direnç paketinden |
| 18 | Transistörlü pasif buzzer modülü | 1 | Seviye bip desenleri | TODO: Robotistan linki | S → GPIO 13, VCC 3V3; sonradan alındı (ilk sepette transistör yoktu) |
| 19 | 5V ≥ 2A besleme | 1 | ESP32-CAM besleme | TODO: Robotistan linki | Zayıf beslemede brownout reset |

## 3. Muhafaza

| # | Ürün | Adet | Görevi | Not |
|---|------|------|--------|-----|
| 20 | 3D baskı panel kutusu | 1 | UNO Q, OLED, butonlar, röle, buzzer | Fusion 360 ile kendi tasarımımız, kendi yazıcımızda basılacak (planlandı) |
| 21 | 3D baskı ESP düğüm kutusu | 1 | ESP32-CAM, kamera, RGB, buzzer | Fusion 360 ile kendi tasarımımız (planlandı) |

---

## Bilinçli olarak kullanılmayanlar

- HC-SR04 ultrason sensörü — v1 kapsamı dışında ([scope.md](scope.md))
- Ek kamera / ek işlem kartı — tüm AI UNO Q üzerinde çalışır
