# Kablo — UNO Q panel (B)

Header pinleri **STM32 MCU** tarafındadır (3.3 V mantık). OLED I2C: D20=SDA, D21=SCL.

## Pin map

| Fonksiyon | Pin | Not |
|-----------|-----|-----|
| OLED SDA | D20 | SSD1306, adres `0x3C` |
| OLED SCL | D21 | |
| OLED VCC | 3V3 | Modüle göre 5V da olabilir; etikete bakın |
| OLED GND | GND | |
| E-stop Zone 1 | D2 | NC → GND, `INPUT_PULLUP`, **LOW = basılı** |
| E-stop Zone 2 | D3 | aynı |
| E-stop Zone 3 | D4 | aynı |
| KEY RESET | D5 | Kilit; STOP’tan çıkış yolu |
| START | D6 | Momentary → GND, LOW = basılı |
| Relay IN1 | D7 | `RELAY_ACTIVE_HIGH` (varsayılan 1); jumper’a göre `pins.h` |
| Relay VCC/GND | 5V / GND | Röle kartı güç |
| Buzzer + | D8 | Diğer uç GND (aktif) veya tone |
| RGB R / G / B | D9 / D10 / D11 | Common cathode + 330R |

## E-stop (NC)

Her mantar: **NC** kontağı serisi — bir uç GPIO, diğer uç GND. Normalde kapalı → pin HIGH (pull-up). Basılınca açılır → pin LOW.

## Röle

- CH1 = “makine enable”: NORMAL/UYARI iken röle **ON**; STOP’ta **OFF**.
- COM/NO: kesilecek hatta göre bağlayın (prototipte LED/indikatör yeterli).
- Active-LOW modülde `pins.h` içinde `#define RELAY_ACTIVE_HIGH 0`.

## Smoke test (W1)

1. OLED + Zone1 (D2) + Relay IN1 (D7) bağla.
2. Flash `firmware/unoq-mcu`.
3. OLED “SafeLink Q” / durum görünsün.
4. Zone1 bas → röle OFF + OLED `STOP · Zone 1`.
5. Zone2/3 yoksa açık bırakmayın: yazılım pull-up ile “basılı değil” sayar; fiziksel NC yoksa pin yüzen kalmasın — geçici olarak D3/D4’ü boş bırakıp kodda unused veya jumper ile VCC’ye çekmeyin; pull-up yeterli.

## Linux ↔ MCU

Bridge / Arduino Router (`/var/run/arduino-router.sock`). Uygulama `ttyHS1` açmaz.
