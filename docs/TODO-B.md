# TODO — Role B (UNO Q Panel)

**Owner:** B · **Repo bel kemiği:** Bu dosya güncel tutulur; iş bitince `[x]`, yeni iş eklenir.  
**Kapsam dışı:** `firmware/esp-node/` (A) sketch’i, ultrason, SIL/PL, Project Hub cilası.  
**İlke:** Wi‑Fi = uyarı · E-stop = kablolu röle.

**Durum özeti:** §2.1–2.4 PC/offline hazır. Sonraki: A’ya freeze mesajı yapıştır → `ACK v1` (after-ack: [PROTOCOL-FREEZE.md](PROTOCOL-FREEZE.md)); UNO Q gelince desk flash Pass/Fail ([firmware/unoq-mcu/README.md](../firmware/unoq-mcu/README.md)); sonra parçalar §3.

---

## 0. Bel kemiği kuralları

- [ ] Her oturum başında bu dosyayı oku
- [ ] Bitirdiğin maddeyi `[x]` yap; tarih/not kısaca yaz
- [ ] PROTOCOL değişirse A ile onay + bu TODO’ya not
- [ ] Commit ancak sen isteyince

---

## 1. Repo / doküman (iskelet)

- [x] README sahiplik + demo kriteri
- [x] `.gitignore` + secrets örneği
- [x] `docs/PROTOCOL.md` v1
- [x] `docs/scope.md`, BOM, wiring, state-machine, lanes, demo-45s
- [x] `docs/integration-checklist.md`
- [x] Bu dosya: `docs/TODO-B.md` (bel kemiği)
- [x] README’ye `TODO-B.md` linki

---

## 2. Parça gelmeden — kodu “kuru hazır” yap

### 2.1 Linux (PC’de)

- [x] `linux/` venv + `pip install -r requirements.txt` doğrula — runbook: [linux/README.md](../linux/README.md)
- [x] `.env` lokal kopya (commit etme); offline: `ESP_IP=127.0.0.1` ([.env.example](../linux/.env.example))
- [x] UDP 5005 **simülatör**: `python -m tools.sim_node`
- [x] `python main.py` simülatör ile: last-frame, stub → seviye, log
- [x] `python -m tools.send_fake_warn RED --ip 127.0.0.1` (sim WARN listener)
- [x] Web UI (`:8080`) status + events — `main.py` içinde gömülü
- [x] `zones.py` testi: `python -m tools.test_zones`
- [x] Bridge yokken no-op (`BRIDGE_ENABLED=0` veya socket yok)

### 2.2 MCU (kart veya en azından derleme)

- [x] App Lab / IDE’de sketch açılır, kütüphaneler net (SSD1306, GFX) — [firmware/unoq-mcu/README.md](../firmware/unoq-mcu/README.md)
- [x] Derleme/flash runbook hazır (OLED/röle olmasa da boot) — code+docs; donanımda bir kez doğrula
- [ ] Desk: UNO Q’ya bir kez flash et; Serial/ARMED Pass/Fail — [firmware/unoq-mcu/README.md](../firmware/unoq-mcu/README.md) **Desk flash acceptance** (`SAFELINK_SERIAL_DEBUG 1`)
- [x] OLED fail → sketch çökmesin (early-return + debug satırı)
- [x] Serial debug: `SAFELINK_SERIAL_DEBUG` (varsayılan 0); state/zone/warn/link/relay
- [x] E-stop + START + KEY **debounce** 30 ms (`INPUT_DEBOUNCE_MS`)
- [x] State senaryo checklist’i dokümante — [firmware/unoq-mcu/README.md](../firmware/unoq-mcu/README.md)

### 2.3 A ile (kod/protokol, donanım şart değil)

- [x] PROTOCOL v1 share pack hazır — [PROTOCOL-FREEZE.md](PROTOCOL-FREEZE.md) (mesaj taslağı dahil)
- [x] Ortak Wi‑Fi / IP planı dokümante — [network-plan.md](network-plan.md)
- [x] Sahte WARN entegrasyon ajandası hazır (~15 dk)
- [ ] A’ya freeze mesajını yapıştır / gönder — [PROTOCOL-FREEZE.md](PROTOCOL-FREEZE.md) **How to send** + Message to A
- [ ] A acknowledged PROTOCOL v1 freeze (`PROTOCOL-FREEZE` → `FROZEN`) — **After A replies `ACK v1`**
- [ ] Fake WARN session completed with A — aynı dosyadaki agenda

### 2.4 Offline AI (PC, UNO Q şart değil)

- [x] `python -m tools.download_models` (prototxt + caffemodel + sample_person.jpg)
- [x] Ağırlıklar / komutlar dokümante — [linux/models/README.md](../linux/models/README.md)
- [x] `python -m tools.test_detector` — sample’da ≥1 person box
- [x] `sim_node --jpeg-file` ile gerçek JPEG UDP replay
- [x] `opencv-python-headless>=4.8,<5` (OpenCV 5 Caffe yok)

---

## 3. Sipariş / donanım gelince

- [ ] Panel BOM sipariş/teslim kontrol ([BOM-panel.md](BOM-panel.md))
- [ ] Kablo: OLED D20/D21, Zone1 D2, röle D7 ([wiring-panel.md](wiring-panel.md))
- [ ] **Smoke:** OLED hello → Zone1 → röle OFF + `STOP · Zone 1`
- [ ] START + KEY + Zone 2/3
- [ ] RGB + buzzer durumları
- [ ] `RELAY_ACTIVE_HIGH` ince ayar (gerekirse 0)

---

## 4. Linux + Bridge (kart + ağ)

- [ ] UNO Q Linux’ta venv + `.env` gerçek `ESP_IP`
- [ ] `python main.py` + Bridge `set_warn_level` → OLED UYARI
- [ ] `set_link_lost` → LINK LOST (röle düşmez)
- [ ] Stub detector ile uçtan uca WARN
- [x] MobileNet-SSD weights + `DETECTOR=mobilenet_ssd` — **§2.4 PC’de hazır**; UNO Q Linux’ta tekrar doğrula

---

## 5. Entegrasyon A + demo

- [ ] Sahte `WARN_RED` → ESP alarm + panel UYARI
- [ ] Gerçek JPEG UDP 5005
- [ ] Wi‑Fi koparma: LINK LOST + e-stop hâlâ keser
- [ ] 45 sn demo prova ([demo-45s.md](demo-45s.md))
- [ ] Kapsam beyanı gösterildi ([scope.md](scope.md))

---

## 6. Bilinçli erteleme

- HC-SR04, 3D/Hub cilası, SIL/PL iddiası
- AI gecikirse: sahte WARN + kablolu e-stop ile demo

---

## Hızlı “şimdi ne?”

1. [PROTOCOL-FREEZE.md](PROTOCOL-FREEZE.md) **How to send** → Message to A’yı yapıştır → `ACK v1` → **After A replies**
2. UNO Q gelince: [firmware/unoq-mcu/README.md](../firmware/unoq-mcu/README.md) **Desk flash acceptance** (§2.2)
3. UNO Q Linux’ta `download_models` + `DETECTOR=mobilenet_ssd` re-test
4. Parça → smoke → entegrasyon → demo (§3–5)
