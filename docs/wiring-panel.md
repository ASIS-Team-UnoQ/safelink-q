# Kablo — UNO Q panel

Header pinleri **STM32 MCU** tarafındadır (3.3 V mantık). OLED I2C: D20=SDA, D21=SCL. Pin tanımları: [firmware/unoq-mcu/pins.h](../firmware/unoq-mcu/pins.h).

![UNO Q panel bağlantı şeması](../assets/wiring-panel.svg)

<!-- TODO: foto — panel iç kablolama (images/panel-inside.jpg) -->

## Pin map

| Fonksiyon | Pin | Not |
|-----------|-----|-----|
| OLED SDA | D20 | SSD1306, adres `0x3C` |
| OLED SCL | D21 | |
| OLED VCC | 3V3 | Modüle göre 5V da olabilir; etikete bakın |
| OLED GND | GND | |
| Z1 E-stop | D2 | NO → GND, `INPUT_PULLUP`, **LOW = basılı**; tek STOP butonu |
| Z2 ACK | D3 | aynı bağlantı; UYARI buzzer’ını o seviye için susturur (`PIN_BTN_ACK`) |
| Z3 MUTE | D4 | aynı bağlantı; buzzer sessiz aç/kapa (`PIN_BTN_MUTE`) |
| KEY RESET | D5 | Kilit; STOP’tan çıkış yolu |
| START | D6 | Momentary → GND, LOW = basılı |
| Relay IN1 | D7 | `RELAY_ACTIVE_HIGH 0` (active-LOW kart, varsayılan) |
| Relay VCC/GND | 5V / GND | Röle kartı güç |
| Buzzer + | D8 | **Aktif buzzer** (düz HIGH/LOW, `tone()` yok); − uç GND |
| RGB R / G / B | D9 / D10 / D11 | Common cathode + 330R |

## Mantar butonlar (NO)

Her mantar: **NO** kontağı — bir uç GPIO, diğer uç GND. Normalde açık → pin HIGH (pull-up). Basılınca kapanır → pin LOW.

- **Z1 (D2)** tek e-stop: röle OFF + `STOP · Zone 1`. Wi-Fi’den bağımsız, kablolu.
- **Z2 (D3) ACK**: UYARI’dayken basılınca buzzer o uyarı seviyesi için susar; seviye değişince / CLEAR’da tekrar öter. Röleye dokunmaz.
- **Z3 (D4) MUTE**: her basışta buzzer sessiz ↔ açık. OLED’de `MUTE`. STOP’a girince otomatik kapanır; **STOP buzzer’ı asla susmaz**.

## Röle

- CH1 = “makine enable”: NORMAL/UYARI iken röle **ON**; STOP’ta **OFF**.
- COM/NO: kesilecek hatta göre bağlayın (prototipte LED/indikatör yeterli).
- Active-LOW modül varsayılan (`#define RELAY_ACTIVE_HIGH 0`); active-HIGH kartta `1` yapın.

## Smoke test (W1)

1. OLED + Zone1 (D2) + Relay IN1 (D7) bağla.
2. Flash `firmware/unoq-mcu`.
3. OLED “SafeLink Q” / durum görünsün.
4. Zone1 bas → röle OFF + OLED `STOP · Zone 1`.
5. Z2/Z3 bağlı değilse D3/D4 boş kalabilir: dahili pull-up “basılı değil” okur.
6. Z2/Z3’e basmak röleyi **kesmez** (Serial: `[ack]`, `[mute] buzzer=0|1`).

## Linux ↔ MCU

Bridge / Arduino Router (`/var/run/arduino-router.sock`). Uygulama `ttyHS1` açmaz.
