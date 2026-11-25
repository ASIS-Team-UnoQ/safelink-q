# TODO — Role B (UNO Q Panel)

**Owner:** B · **Repo bel kemiği:** Bu dosya güncel tutulur; iş bitince `[x]`, yeni iş eklenir.  
**Kapsam dışı:** `firmware/esp-node/` (A), ultrason, SIL/PL, Project Hub cilası.  
**İlke:** Wi‑Fi = uyarı · E-stop = kablolu röle.

**Durum özeti:** Linux offline dry-run hazır (`sim_node` + `test_zones`). Sırada MCU flash (§2.2) ve A ile PROTOCOL freeze (§2.3).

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

- [ ] App Lab / IDE’de sketch açılır, kütüphaneler net (SSD1306, GFX)
- [ ] UNO Q varsa: derle + flash (OLED/röle olmasa da boot) — notlar: [firmware/unoq-mcu/README.md](../firmware/unoq-mcu/README.md)
- [ ] OLED fail → sketch çökmesin (mevcut davranışı doğrula)
- [ ] (İsteğe bağlı) Serial debug satırları: state / zone / warn
- [ ] (İsteğe bağlı) E-stop **debounce** 20–50 ms
- [x] State senaryo checklist’i dokümante — [firmware/unoq-mcu/README.md](../firmware/unoq-mcu/README.md)

### 2.3 A ile (kod/protokol, donanım şart değil)

- [ ] PROTOCOL v1’i A’ya gönder → freeze
- [ ] Ortak Wi‑Fi / IP planı (SSID, ESP statik IP)
- [ ] Sahte WARN entegrasyon randevusu (A node hazır olunca)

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
- [ ] (Sonra) MobileNet-SSD weights + `DETECTOR=mobilenet_ssd`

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

1. UNO Q flash — parça olmasa da (§2.2)
2. PROTOCOL freeze (A) (§2.3)
3. Parça → smoke → entegrasyon → demo (§3–5)
