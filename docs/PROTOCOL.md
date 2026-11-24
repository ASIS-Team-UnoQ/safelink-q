# PROTOCOL v1 — SafeLink Q

**Sözleşme:** Node (ESP32-CAM, A) ↔ Terminal (UNO Q Linux + MCU, B).  
Değişiklikler **A ve B onayına** bağlıdır. Identifier’lar İngilizce.

## Özet diyagram

```text
ESP32-CAM  --UDP 5005 JPEG+hb-->  UNO Q Linux
ESP32-CAM  <--UDP 5006 WARN_*--  UNO Q Linux
UNO Q Linux --Bridge RPC------>  UNO Q MCU
E-stop buttons --GPIO--------->  UNO Q MCU --> Relay (wired only)
```

## Node → Terminal (UDP 5005)

| Alan | Değer |
|------|--------|
| Port | **5005** |
| Taşıma | UDP datagram |
| İçerik A | **JPEG** QVGA, başlar `FF D8` … biter `FF D9` |
| İçerik B | **JSON heartbeat** ~her **300 ms** |

### Heartbeat örneği

```json
{"type":"hb","node_id":"forklift-1","seq":42,"ts_ms":123456789}
```

### Ayırt etme

1. İlk iki bayt `0xFF 0xD8` → JPEG (son kare buffer’ına yaz; **kuyruk yok**).
2. Aksi halde UTF-8 JSON dene; `type == "hb"` → heartbeat zaman damgası güncelle.

## Terminal → Node (UDP 5006)

| Alan | Değer |
|------|--------|
| Port | **5006** |
| Format | Düz ASCII metin, tek satır / tek datagram |
| Komutlar | `WARN_CLEAR` \| `WARN_YELLOW` \| `WARN_ORANGE` \| `WARN_RED` |

Node yerel LED/buzzer ile tepki verir. **Röle bu kanaldan etkilenmez.**

## LINK LOST

- Terminal ~**500 ms** boyunca ne hb ne JPEG almazsa → `LINK LOST`.
- Linux MCU’ya `set_link_lost(true)` çağırır; OLED/bip gösterilir.
- **Röle kesilmez.**

## Bridge RPC (Linux ↔ MCU)

Socket: `/var/run/arduino-router.sock` (Arduino Router). Ham `ttyHS1` / `Serial1` açılmaz.

| Yön | Method | Argümanlar | Dönüş |
|-----|--------|------------|--------|
| Linux → MCU | `set_warn_level` | `string`: `CLEAR` \| `YELLOW` \| `ORANGE` \| `RED` | ok |
| Linux → MCU | `set_link_lost` | `bool` | ok |
| MCU → Linux | `get_state` | — | `ARMED` \| `NORMAL` \| `UYARI` \| `STOP` |
| MCU → Linux | `get_stop_zone` | — | `0` (yok) \| `1` \| `2` \| `3` |

`set_warn_level` yalnızca OLED/RGB/buzzer (NORMAL↔UYARI) etkiler; **röleyi sürmez**.

## Güvenlik ilkesi (protokol)

- Acil stop = **kablolu** e-stop → GPIO → röle.
- `WARN_RED` dahil Wi‑Fi komutları **stop değildir**.

## Sırlar

- Wi‑Fi SSID/şifre ve node IP repoda yok.
- Örnekler: `linux/.env.example`; ESP tarafı `wifi_secrets.h.example` (A).

## Versiyon

- **v1** — 2026-11. Port veya string değişirse sürüm bump + takım onayı.
