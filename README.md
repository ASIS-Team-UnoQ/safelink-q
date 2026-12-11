# SafeLink Q

**Forklift arkasını görür. Tehlikeyi uyarır. Acili kabloyla keser.**

Forklift rear-view proximity warnings over Wi‑Fi — wired e-stop on Arduino UNO Q.

<p align="center">
  <img src="assets/dual-path.svg" alt="SafeLink Q dual path: Wi-Fi warn vs wired e-stop" width="880"/>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-prototype-F5A623?style=for-the-badge&labelColor=0B1220" alt="Prototype"/>
  <img src="https://img.shields.io/badge/license-MIT-2A9D8F?style=for-the-badge&labelColor=0B1220" alt="MIT License"/>
  <img src="https://img.shields.io/badge/Arduino-UNO%20Q-2A9D8F?style=for-the-badge&labelColor=0B1220" alt="Arduino UNO Q"/>
  <img src="https://img.shields.io/badge/ESP32--CAM-node-E87B1A?style=for-the-badge&labelColor=0B1220" alt="ESP32-CAM"/>
  <img src="https://img.shields.io/badge/team-ASIS--Team--UnoQ-E8EEF4?style=for-the-badge&labelColor=0B1220" alt="ASIS-Team-UnoQ"/>
</p>

<p align="center">
  <a href="docs/TODO-B.md"><strong>TODO-B</strong></a>
  ·
  <a href="docs/PROTOCOL.md"><strong>PROTOCOL</strong></a>
  ·
  <a href="docs/scope.md"><strong>Kapsam</strong></a>
  ·
  <a href="LICENSE"><strong>MIT</strong></a>
  ·
  <a href="docs/LICENSE-NOTES.md"><strong>Lisans notları</strong></a>
</p>

---

## Nasıl çalışır

İki bağımsız yol — karıştırılmaz:

| | Yol | Ne yapar | Taşıma |
|--|-----|----------|--------|
| <img src="assets/icon-lanes.svg" width="40" alt=""/> | **AI + sabit şeritler** | Sarı / turuncu / kırmızı uyarı | Wi‑Fi (telemetri + `WARN_*`) |
| <img src="assets/icon-relay.svg" width="40" alt=""/> | **Mantar e-stop** | Hat / makine kesme | **Kablolu** GPIO → röle |

> **Wi‑Fi stop yolu değildir.** `WARN_RED` bile yalnızca uyarı + log üretir; röleyi kesmez.

```mermaid
flowchart LR
  subgraph warnPath [WiFi_uyari]
    cam[ESP32_CAM]
    linux[UNO_Q_Linux]
    cam -->|"UDP_5005 JPEG_hb"| linux
    linux -->|"UDP_5006 WARN"| cam
  end
  subgraph stopPath [Kablolu_estop]
    btn[Mantar_Zone]
    mcu[UNO_Q_MCU]
    relay[Role]
    btn --> mcu --> relay
  end
  linux -.->|"Bridge_RPC OLED_UYARI"| mcu
```

---

## Sistem haritası

<p align="center">
  <img src="assets/icon-camera.svg" width="56" alt="Camera node"/>
  &nbsp;&nbsp;&nbsp;
  <img src="assets/icon-lanes.svg" width="56" alt="AI lanes"/>
  &nbsp;&nbsp;&nbsp;
  <img src="assets/icon-panel.svg" width="56" alt="Cabin panel"/>
  &nbsp;&nbsp;&nbsp;
  <img src="assets/icon-relay.svg" width="56" alt="Relay"/>
</p>

| Ünite | Nerede | Görev | Owner |
|-------|--------|--------|-------|
| **ESP32-CAM** | Çatı / forklift arkası | QVGA JPEG, yerel LED/buzzer, WARN dinleme, heartbeat | **A** |
| **UNO Q Linux** | Kabin terminali | Human detection, şerit, log, web UI | **B** |
| **UNO Q MCU + pano** | Kabin terminali | OLED, 3× e-stop, KEY, START, röle | **B** |

HC-SR04 ultrason **v1’de yok**.

---

## Şerit tepkileri

| | Seviye | Anlam | ESP node | Panel |
|--|--------|--------|----------|--------|
| 🟡 | **YELLOW** | Uzak bant | Yavaş bip | OLED UYARI + log |
| 🟠 | **ORANGE** | Orta bant | Hızlı bip | UYARI + log |
| 🔴 | **RED** | Yakın bant | Sürekli alarm | Kritik uyarı + log — **röle yok** |
| ⬛ | **E-STOP** | Acil | — | Röle OFF · `STOP · Zone X` |

Ayrıntı: [docs/lanes.md](docs/lanes.md)

---

## Demo başarı kriteri

1. Panelden **START** → `NORMAL`
2. Gerçek veya sahte uyarı → OLED `UYARI` + node alarm
3. Herhangi mantar → röle **OFF** + `STOP · Zone X`
4. Kilit **RESET** → START ile dönüş
5. [Kapsam beyanı](docs/scope.md) görünür

---

## Repo ve sahiplik

```text
safelink-q/
├── assets/               # README görselleri / ikonlar
├── docs/                 # Ortak — PROTOCOL, BOM, kablo, demo
├── firmware/
│   ├── esp-node/         # A ONLY
│   └── unoq-mcu/         # B ONLY
├── linux/                # B ONLY — AI, şerit, UDP, log, web
└── README.md
```

- Karşı kişinin firmware klasörüne commit yok.
- Protokol değişince **A ve B** onaylar: [docs/PROTOCOL.md](docs/PROTOCOL.md).

---

## Dokümanlar

| Doc | İçerik |
|-----|--------|
| [docs/TODO-B.md](docs/TODO-B.md) | **B bel kemiği** — checklist |
| [docs/PROTOCOL.md](docs/PROTOCOL.md) | UDP 5005/5006, WARN_*, Bridge, LINK LOST |
| [docs/PROTOCOL-FREEZE.md](docs/PROTOCOL-FREEZE.md) | v1 freeze + A mesajı |
| [docs/network-plan.md](docs/network-plan.md) | Wi‑Fi / IP planı |
| [docs/scope.md](docs/scope.md) | Kapsam · SIL/PL yok |
| [docs/BOM-panel.md](docs/BOM-panel.md) | Panel BOM |
| [docs/wiring-panel.md](docs/wiring-panel.md) | Pin map |
| [docs/state-machine.md](docs/state-machine.md) | ARMED…STOP |
| [docs/lanes.md](docs/lanes.md) | Sabit şerit % |
| [docs/demo-45s.md](docs/demo-45s.md) | 45 sn demo |
| [docs/integration-checklist.md](docs/integration-checklist.md) | A+B entegrasyon |
| [docs/WEEKLY-TODO-2026-12-06.md](docs/WEEKLY-TODO-2026-12-06.md) | Haftalık A/B TODO |
| [assets/palette.md](assets/palette.md) | README renk paleti |
| [LICENSE](LICENSE) | MIT (yasal metin) |
| [docs/LICENSE-NOTES.md](docs/LICENSE-NOTES.md) | Ne olur / ne olmaz (TR) |

---

## Hızlı başlangıç

Runbook’lar klasör README’lerinde — buraya yapıştırılmadı:

| Rol | Nereden |
|-----|---------|
| **B** Linux / AI / web | [linux/README.md](linux/README.md) |
| **B** MCU flash / desk / smoke | [firmware/unoq-mcu/README.md](firmware/unoq-mcu/README.md) |
| **A** ESP hotspot / BENCH / kamera | [firmware/esp-node/README.md](firmware/esp-node/README.md) |

---

## Kapsam / uyarı

**SafeLink Q bir eğitim / prototip sistemidir.**

- **SIL / PL** sertifikalı endüstriyel e-stop yerine geçmez.
- Wi‑Fi **asla** stop yolu değildir.
- Üretim hattına güvenlik bileşeni olarak bağlanmamalıdır.

Tam metin: [docs/scope.md](docs/scope.md) · Lisans özeti: [docs/LICENSE-NOTES.md](docs/LICENSE-NOTES.md)

---

<p align="center">
  <sub>ASIS-Team-UnoQ · Kasım–Aralık 2026 · Palette: amber <code>#F5A623</code> · red <code>#D62828</code> · ink <code>#0B1220</code></sub>
</p>
