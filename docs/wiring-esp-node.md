# Kablo — ESP32-CAM düğümü

AI Thinker ESP32-CAM + RHYX M21-45 (GC2145) kamera. Pin tanımları: [firmware/esp-node/config.h](../firmware/esp-node/config.h). Programlama (FTDI, kart ayarları): [firmware/esp-node/README.md](../firmware/esp-node/README.md).

![ESP32-CAM düğüm bağlantı şeması](../assets/wiring-esp-node.svg)

<!-- TODO: foto — ESP32-CAM düğümü (images/esp-node.jpg) -->

## Pin map

| Parça | ESP32-CAM pin | Not |
|-------|---------------|-----|
| RGB LED kırmızı | GPIO 14 | 330 Ω üzerinden; pin LOW iken yanar |
| RGB LED yeşil | GPIO 2 | 330 Ω; yükleme sırasında boot hatası olursa bu kabloyu çıkar |
| RGB LED mavi | GPIO 15 | 330 Ω |
| RGB LED ortak anot (uzun bacak) | 3V3 | 5V değil: 5V’ta renk tam sönmez |
| Buzzer modülü S | GPIO 13 | Transistörlü pasif buzzer modülü |
| Buzzer modülü VCC | 3V3 | |
| Buzzer modülü GND | 5V yanındaki GND | Bu kartta U0T altındaki “GND” pini toprak değil |
| Besleme | 5V / GND | **≥ 2 A**; zayıf beslemede hotspot + kamera brownout reset yapar |

Bilerek boş bırakılan pinler: GPIO 12 (boot strap, açılışta LOW olmalı), GPIO 4 (parlak flaş LED), GPIO 16 (PSRAM).

## Yerel alarm

| Durum | RGB | Buzzer |
|-------|-----|--------|
| `WARN_CLEAR` | yeşil | sessiz |
| `WARN_YELLOW` | sarı | yavaş bip |
| `WARN_ORANGE` | turuncu | hızlı bip |
| `WARN_RED` | kırmızı | sürekli |
| LINK LOST | yanıp sönen mavi | 2 s’de bir çift bip |

Wi‑Fi uyarısı **acil stop değildir**; düğüm yalnızca gösterir ve öter. Röle kabindeki UNO Q panelindedir.

> Not: Bağlantılar ileride Fritzing (`.fzz`) dosyası olarak da eklenebilir.
