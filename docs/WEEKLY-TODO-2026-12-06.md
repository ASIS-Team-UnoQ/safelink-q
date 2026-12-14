# SafeLink Q — Haftalık TODO (ayrı çalışma)

| | |
|--|--|
| **Dönem** | 6–13 Aralık 2026 (yaklaşık) |
| **Buluşma** | Gelecek hafta — birlikte entegrasyon |
| **A** | ESP32-CAM forklift node |
| **B** | UNO Q panel + Linux terminal |
| **İlke** | Wi‑Fi = uyarı · E-stop = kablolu röle · Secrets asla commit edilmez |

---

## 0. Bugün itibarıyla durum (6 Ara 2026)

| Madde | Durum |
|--------|--------|
| UNO Q MCU flash + Serial debug | OK |
| OLED + Zone1 + START/KEY jumper smoke | OK (`ARMED → NORMAL → STOP`) |
| ESP flash + GC2145 + hotspot `SafeLink-Q` | OK |
| Windows `main.py` + web kare (`:8080`) | OK |
| USB-TTL ile brownout riski | Adaptör kullan |
| PROTOCOL freeze ACK / fake WARN oturumu | Açık |
| Bridge → OLED UYARI | Açık |
| Zone2/3, RGB/buzzer kalıcı, 3D | Açık / erteleme |

---

## 1. Malzeme dağılımı

### A alır (ESP / node)

- ESP32-CAM (RHYX)
- FTDI USB-TTL
- 5V 2A adaptör (+ barrel bağlantı gerekiyorsa)
- Pasif buzzer ×1
- RGB LED ×1 + birkaç 330R
- Birkaç jumper

### B alır (panel)

- Arduino UNO Q
- OLED SSD1306
- Röle kartı
- IC180 kırmızı ×3 (Zone 1–3)
- START anlık buton
- 12 mm kilit (KEY)
- Pasif buzzer ×1
- RGB LED ×1 + kalan 330R
- Jumper setleri + breadboard
- Havya / lehim (ortak — kim kullanacaksa)

**Buluşma günü:** tüm malzeme masaya gelsin.

---

## 2. A — Bu haftaki TODO

- [ ] ESP’yi **5V 2A** ile besle; FTDI’den güç alma (sadece TX/RX/GND + Serial)
- [ ] Her açılışta Serial (115200): `[SLQ]`, `[cam] GC2145`, `[net] hotspot SafeLink-Q 192.168.4.1` — **Brownout yok**
- [ ] `wifi_secrets.h`: `TERMINAL_IP=192.168.4.2`, AP şifresi not (commit etme)
- [ ] RGB + buzzer GPIO bağla (`firmware/esp-node/README.md` pin map)
- [ ] Serial: `BENCH` → `RED` / `CLEAR` — LED + bip OK
- [ ] B’ye kanıt at: Serial ekran görüntüsü veya kısa video
- [ ] Chat’te B’ye yaz: **`ACK v1`** (protokol freeze)

### A bu hafta yapmasın

- Mac’te localhost zorlamak
- Panel kablosu / UNO Q
- 3D muhafaza
- PROTOCOL port veya `WARN_*` string değiştirmek

### A “bitti” mesajı

`BENCH RED OK + hotspot OK + ACK v1`

---

## 3. B — Bu haftaki TODO

- [ ] START butonunu kalıcı bağla: **D6 + GND** (anlık)
- [ ] KEY kilidi: **D5 + GND** (ON = kısa)
- [ ] Zone2: **D3+GND** · Zone3: **D4+GND** — her zone `STOP · Zone X`
- [ ] (İsteğe) panel RGB D9/D10/D11 + 330R; buzzer D8
- [ ] Windows: SafeLink-Q + IP `192.168.4.2` + `main.py` (`BRIDGE_ENABLED=0`, `ESP_IP=192.168.4.1`) — kare tekrarlanabilir
- [ ] `python -m tools.send_fake_warn` komutunu hazır tut (buluşmada A ile)
- [ ] Mümkünse UNO Q Linux: venv + Bridge → OLED UYARI
- [ ] `docs/TODO-B.md`: desk flash + smoke maddelerini `[x]`
- [ ] A `ACK v1` gelince `PROTOCOL-FREEZE.md` → `FROZEN` + tarih

### Röle notu

SW LED 3.3V mantık yüzünden yanıltıcı olabilir; Serial `relay=0/1` esas alınır. Active-LOW kartta `RELAY_ACTIVE_HIGH 0`.

### B bu hafta yapmasın

- `firmware/esp-node/` üzerine commit
- PROTOCOL uydurma / alias

### B “bitti” mesajı

`START/KEY/Zone2-3 OK + main.py kare OK`

---

## 4. Buluşma günü ajandası (~1–2 saat)

| Dk | Kim | İş | Geçti |
|----|-----|-----|--------|
| 0–10 | İkisi | Malzeme birleştir, freeze `FROZEN` tick | ACK var |
| 10–25 | İkisi | Hotspot + `main.py` + web kare | `frame=true` |
| 25–40 | İkisi | Fake WARN: `send_fake_warn RED/CLEAR` → A alarm | On/off |
| 40–60 | B | Panel START→NORMAL→Zone STOP→KEY | OLED/Serial |
| 60–90 | İkisi | Bridge varsa UYARI; yoksa sonraki haftaya not | — |
| Son | İkisi | 20 Ara öncesi liste: mobilenet, 45 sn prova | Not |

### Fake WARN komutları (B, Windows, hotspot’tayken)

```text
cd linux
python -m tools.send_fake_warn RED --ip 192.168.4.1
python -m tools.send_fake_warn CLEAR --ip 192.168.4.1
```

---

## 5. Gelecek haftaya / 20 Ara’ya kalanlar

- MobileNet gerçek tespit (`DETECTOR=mobilenet_ssd`)
- Bridge + OLED UYARI / LINK LOST
- Wi‑Fi koparma: LINK LOST ama e-stop hâlâ keser
- 45 sn demo prova + scope beyanı
- 3D muhafaza (cilâ — demo blocker değil)

---

## 6. Pin hatırlatma

### Panel (B) — UNO Q MCU

| Fonksiyon | Pin |
|-----------|-----|
| OLED SDA / SCL | D20 / D21 |
| Zone 1 / 2 / 3 | D2 / D3 / D4 |
| KEY RESET | D5 |
| START | D6 |
| Röle IN | D7 |
| Buzzer | D8 |
| RGB R/G/B | D9 / D10 / D11 |

OLED VCC → 3.3V · Röle VCC → 5V · GND ortak.

### ESP (A)

| Parça | Pin |
|-------|-----|
| Buzzer (transistor ile) | GPIO 13 |
| RGB R / G / B (ortak anot, uzun bacak 3V3) | GPIO 14 / 2 / 15 |
| FTDI TX → U0R, RX → U0T | — |
| Güç | ESP **5V** + GND (adaptör) |

Hotspot: SSID `SafeLink-Q` · ESP `192.168.4.1` · Terminal `192.168.4.2`.

---

## 7. Belge linkleri (repo)

- `docs/TODO-B.md` — B bel kemiği
- `docs/PROTOCOL-FREEZE.md` — freeze mesajı + after-ack
- `docs/wiring-panel.md` — panel kablo
- `firmware/esp-node/README.md` — ESP flash / BENCH / hotspot
- `linux/README.md` — `main.py` / dry-run

---

*SafeLink Q · ASIS-Team-UnoQ · Aralık 2026*
