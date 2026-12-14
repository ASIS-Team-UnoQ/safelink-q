# Ağ planı — SafeLink Q

Router gerekmez: **ESP32-CAM kendi Wi‑Fi hotspot’unu kurar**, UNO Q ona bağlanır. Sözleşme: [PROTOCOL.md](PROTOCOL.md).

**SSID şifresi asla repoya girmez** (`wifi_secrets.h` ve `linux/.env` gitignore’da).

```text
ESP32-CAM   = hotspot "SafeLink-Q"   192.168.4.1   (sabit)
UNO Q Linux = hotspot'a bağlanır    192.168.4.2   (statik, UNO Q'da ayarlanır)
Laptop/telefon (opsiyonel, web UI)  192.168.4.10+ (DHCP)

ESP   --UDP 5005 JPEG + heartbeat-->  UNO Q
UNO Q --UDP 5006 WARN_*----------->   ESP
```

## Ayarlar

| Nerede | Ayar | Değer |
|--------|------|-------|
| ESP `wifi_secrets.h` | `AP_SSID` / `AP_PASSWORD` | hotspot adı + şifre (8–63 karakter) |
| ESP `wifi_secrets.h` | `TERMINAL_IP` | `192.168.4.2` |
| UNO Q `linux/.env` | `ESP_IP` | `192.168.4.1` |
| UNO Q Wi‑Fi | manuel IP | `192.168.4.2/24`, gateway yok |

UNO Q hotspot’tayken **internet yoktur**. `pip install` ve `python -m tools.download_models` hotspot’a bağlanmadan önce yapılır. Komutlar: [linux/README.md](../linux/README.md) (UNO Q Linux runbook).

## Zamanlama

| Öğe | Değer |
|-----|-------|
| Heartbeat (ESP → UNO Q) | ~300 ms |
| WARN keepalive (UNO Q → ESP) | ~300 ms (`WARN_KEEPALIVE_MS`) |
| LINK LOST (UNO Q tarafı) | ≥ 500 ms sessizlik → yalnızca gösterge; **röle kesilmez** |
| LINK LOST (ESP tarafı) | hotspot’ta cihaz yoksa; `TERMINAL_KEEPALIVE_EXPECTED 1` ise ayrıca 1000 ms WARN sessizliği |

## Hızlı kontrol

1. UNO Q’da `ip addr` → `192.168.4.2`, `ping 192.168.4.1`.
2. `python -m tools.send_fake_warn RED --ip 192.168.4.1` → ESP kırmızı + alarm (`main.py` kapalıyken; açıksa keepalive üzerine yazar).
3. `python main.py` → `link → LINK_OK`.

Test listesi: [tests.md](tests.md).
