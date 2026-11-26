# Entegrasyon checklist — A + B

Demo fallback: AI yoksa sahte WARN + kablolu e-stop yeterli.

Freeze pack: [PROTOCOL-FREEZE.md](PROTOCOL-FREEZE.md) · [network-plan.md](network-plan.md) · [PROTOCOL.md](PROTOCOL.md)

## 1. Protokol freeze

Ack sonrası adımlar: [PROTOCOL-FREEZE.md](PROTOCOL-FREEZE.md) → **After A replies `ACK v1`**.

- [ ] [PROTOCOL.md](PROTOCOL.md) v1 A ve B tarafından okundu
- [ ] [PROTOCOL-FREEZE.md](PROTOCOL-FREEZE.md) status → `FROZEN` (A ack)
- [ ] Portlar: Node→Terminal **5005**, Terminal→Node **5006**
- [ ] WARN string’leri: `WARN_CLEAR|YELLOW|ORANGE|RED` (alias yok)
- [ ] Heartbeat ~300 ms; LINK LOST ≥500 ms (röle kesilmez)
- [ ] [network-plan.md](network-plan.md) IP/STA planı + gizli SSID (repoda değil)

## 2. Fake WARN day (~15 dk, AI gerekmez)

| Min | Kim | Aksiyon | Geçti |
|-----|-----|---------|-------|
| 0–3 | İkisi | Aynı Wi‑Fi; B `linux/.env` → `ESP_IP` | ESP erişilebilir |
| 3–8 | A | Node ayakta; UDP **5006** dinliyor; LED/buzzer hazır | Hazır |
| 8–12 | B | `cd linux && python -m tools.send_fake_warn RED --ip <ESP_IP>` | A’da alarm |
| 12–15 | B | `python -m tools.send_fake_warn CLEAR --ip <ESP_IP>` | Alarm kapandı |

Ek (panel hazırsa):

- [ ] B MCU: START → `NORMAL`
- [ ] B OLED/Bridge: `UYARI` / RED (isteğe bağlı bu oturumda)

**Fail:** Farklı WARN string’leri → PROTOCOL’e dön; uydurma komut yok.

## 3. Gerçek kare + detection

- [ ] A: QVGA JPEG UDP 5005 akıyor
- [ ] B: `python main.py` — son kare alınıyor (`DETECTOR=stub` veya `mobilenet_ssd`)
- [ ] Şerit → seviye → `WARN_*` + OLED
- [ ] Web: `http://<unoq>:8080` olaylar + kare

## 4. Wi‑Fi koparma (kritik)

- [ ] Node veya AP Wi‑Fi’yi kes
- [ ] OLED/link: `LINK LOST` (bip); **röle hâlâ önceki durumda**
- [ ] Mantar e-stop bas → röle **OFF** + `STOP · Zone X` (kablolu yol bağımsız)

## 5. 45 sn demo prova

- [ ] [demo-45s.md](demo-45s.md) senaryosu bir kez prova
- [ ] START → UYARI → e-stop STOP → RESET → START
- [ ] [scope.md](scope.md) beyanı gösterildi

## Sahiplik hatırlatması

| Klasör | Owner |
|--------|-------|
| `firmware/esp-node/` | A |
| `firmware/unoq-mcu/` + `linux/` | B |
