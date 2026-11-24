# Entegrasyon checklist — A + B

Demo fallback: AI yoksa sahte WARN + kablolu e-stop yeterli.

## 1. Protokol freeze

- [ ] [PROTOCOL.md](PROTOCOL.md) v1 A ve B tarafından okundu
- [ ] Portlar: Node→Terminal **5005**, Terminal→Node **5006**
- [ ] WARN string’leri: `WARN_CLEAR|YELLOW|ORANGE|RED`
- [ ] Heartbeat ~300 ms; LINK LOST ≥500 ms (röle kesilmez)

## 2. Sahte WARN (AI gerekmez)

- [ ] B panel: MCU flash, START → `NORMAL`
- [ ] B Linux: `cd linux && python -m tools.send_fake_warn RED --ip <ESP_IP>`
- [ ] A node: yerel LED/buzzer alarm
- [ ] B OLED: Bridge ile `UYARI` / RED (Linux `main.py` veya manuel Bridge call)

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
