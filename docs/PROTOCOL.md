# PROTOCOL v1 — SafeLink Q

**Sözleşme:** Node (ESP32-CAM) ↔ Terminal (Arduino UNO Q Linux + MCU).  
Port veya metin değişikliği iki tarafın (ESP düğümü ve UNO Q) birlikte güncellenmesini gerektirir. Identifier’lar İngilizce.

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

**Keepalive:** Terminal mevcut seviyeyi değişmese de ~her **300 ms** tekrar yollar (`WARN_KEEPALIVE_MS`). Yeni string yok — aynı `WARN_*`. Node bunu link göstergesi olarak kullanabilir (`TERMINAL_KEEPALIVE_EXPECTED 1`, sessizlik > `LINK_LOST_MS` 1000 ms → LINK LOST). Kaybolan bir `WARN_CLEAR` alarmı takılı bırakmaz.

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
| MCU → Linux | `get_stop_zone` | — | `0` (yok) \| `1` (Z1 e-stop); `2`/`3` rezerve |

`set_warn_level` yalnızca OLED/RGB/buzzer (NORMAL↔UYARI) etkiler; **röleyi sürmez**. Linux, MCU KEY RESET sonrası seviyeyi kaybetmesin diye `set_warn_level` + `set_link_lost`’u ~her **1 s** tekrar çağırır (`BRIDGE_SYNC_MS`).

Mantar remap (Dec 2026): STOP’u yalnızca **Z1** latch’ler; Z2 = ACK, Z3 = buzzer MUTE (panel içi, RPC yok). Method adları ve tipler değişmedi; `get_stop_zone` sadece artık `2`/`3` dönmez.

## Güvenlik ilkesi (protokol)

- Acil stop = **kablolu** e-stop → GPIO → röle.
- `WARN_RED` dahil Wi‑Fi komutları **stop değildir**.

## Sırlar

- Wi‑Fi SSID/şifre ve node IP repoda yok.
- Örnekler: `linux/.env.example`; ESP tarafı `firmware/esp-node/wifi_secrets.h.example`. Ağ kurulumu: [network-plan.md](network-plan.md).

## Versiyon

- **v1** — 2026-11. Port veya string değişirse sürüm artırılır ve iki taraf birlikte güncellenir.
- **v1 açıklama** — 2026-12-14: WARN keepalive ve `get_stop_zone` 0|1 notu. Port/string değişmedi → sürüm bump yok.
