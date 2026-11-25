# SafeLink Q

Fabrika içi forklift arka görüş + sabit güvenlik şeritleri ile yakın insan uyarısı; Arduino UNO Q merkezli kablolu e-stop paneli.

**Takım:** ASIS-Team-UnoQ  
**Kapsam:** Eğitim / prototip. SIL/PL sertifikalı endüstriyel e-stop yerine geçmez. Ayrıntı: [docs/scope.md](docs/scope.md).

## Kritik tasarım ilkesi

| Yol | Ne yapar | Taşıma |
|-----|----------|--------|
| AI + sabit şeritler | Sarı / turuncu / kırmızı uyarı | Wi‑Fi (telemetri + komut) |
| Mantar e-stop | Hat/makine kesme (röle) | **Kablolu** (panel → MCU GPIO → röle) |

Wi‑Fi stop yolu değildir.

## Mimari

| Ünite | Nerede | Görev | Owner |
|-------|--------|--------|-------|
| ESP32-CAM | Forklift arkası | QVGA JPEG, yerel LED/buzzer, WARN dinleme, heartbeat | **A** |
| UNO Q Linux | Merkezi panel | Human detection, şerit, log, web | **B** |
| UNO Q MCU + pano | Merkezi panel | OLED, 3× e-stop, kilit RESET, START, röle | **B** |

**Ultrason (HC-SR04) bu v1’de yok.**

### Reaksiyon

| Şerit | Anlam | ESP | Panel |
|-------|--------|-----|--------|
| Sarı | Uzak banda insan | Yavaş bip | OLED UYARI + log |
| Turuncu | Orta | Hızlı bip | UYARI + log |
| Kırmızı | Yakın | Sürekli alarm | KRİTİK uyarı + log *(röleyi Wi‑Fi’ye bağlama)* |
| E-stop | Acil | — | Röle OFF, `STOP · Zone X` |

## Repo yapısı ve sahiplik

```text
safelink-q/
├── docs/                 # Ortak — PROTOCOL, BOM, kablo, demo
├── firmware/
│   ├── esp-node/         # A ONLY — B yalnızca placeholder README
│   └── unoq-mcu/         # B ONLY — durum makinesi, GPIO, OLED
├── linux/                # B ONLY — AI, şerit, UDP, log, web
└── README.md
```

- Karşı kişinin firmware klasörüne commit yok.
- Protokol değişince **A ve B** onaylar: [docs/PROTOCOL.md](docs/PROTOCOL.md).

## Dokümanlar

| Doc | İçerik |
|-----|--------|
| [docs/TODO-B.md](docs/TODO-B.md) | **B bel kemiği** — yapılacaklar checklist |
| [docs/PROTOCOL.md](docs/PROTOCOL.md) | UDP 5005/5006, WARN_*, Bridge RPC, LINK LOST |
| [docs/PROTOCOL-FREEZE.md](docs/PROTOCOL-FREEZE.md) | v1 freeze checklist + A’ya mesaj taslağı |
| [docs/network-plan.md](docs/network-plan.md) | STA Wi‑Fi / IP placeholder planı |
| [docs/scope.md](docs/scope.md) | Kapsam / SIL-PL yok |
| [docs/BOM-panel.md](docs/BOM-panel.md) | Panel sipariş listesi |
| [docs/wiring-panel.md](docs/wiring-panel.md) | Pin map |
| [docs/state-machine.md](docs/state-machine.md) | ARMED…STOP |
| [docs/lanes.md](docs/lanes.md) | Sabit şerit % |
| [docs/demo-45s.md](docs/demo-45s.md) | 45 sn demo |
| [docs/integration-checklist.md](docs/integration-checklist.md) | A ile entegrasyon + fake WARN day |

## Demo başarı kriteri

1. Panelden START → `NORMAL`.
2. Gerçek veya sahte uyarı → OLED `UYARI` + node alarm.
3. Herhangi mantar → röle OFF + `STOP · Zone X`.
4. Kilit RESET → START ile dönüş.
5. Kapsam beyanı dokümanda görünür.
