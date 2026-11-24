# SafeLink Q

Fabrika içi forklift arka görüş + sabit güvenlik şeritleri ile yakın insan uyarısı; Arduino UNO Q merkezli kablolu e-stop paneli.

**Takım:** ASIS-Team-UnoQ  
**Kapsam:** Eğitim / prototip. SIL/PL sertifikalı endüstriyel e-stop yerine geçmez.

## Kritik tasarım ilkesi

| Yol | Ne yapar | Taşıma |
|-----|----------|--------|
| AI + sabit şeritler | Sarı / turuncu / kırmızı uyarı | Wi‑Fi (telemetri + komut) |
| Mantar e-stop | Hat/makine kesme (röle) | **Kablolu** (panel → MCU GPIO → röle) |

Wi‑Fi stop yolu değildir.

## Mimari

| Ünite | Nerede | Görev |
|-------|--------|--------|
| ESP32-CAM | Forklift arkası | QVGA JPEG, yerel LED/buzzer, WARN komutu dinleme, heartbeat |
| UNO Q Linux | Merkezi panel | Human detection, şerit overlay, log, web/telefon izleme |
| UNO Q MCU + pano | Merkezi panel | OLED, 3× e-stop, kilit RESET, START, röle |

**Ultrason (HC-SR04) bu v1’de yok.** Algılama: arka kamera + insan tespiti + sabit şeritler.

### Reaksiyon

| Şerit | Anlam | ESP | Panel |
|-------|--------|-----|--------|
| Sarı | Uzak banda insan | Yavaş bip | OLED UYARI + log |
| Turuncu | Orta | Hızlı bip | UYARI + log |
| Kırmızı | Yakın | Sürekli alarm | KRİTİK uyarı + log *(röleyi Wi‑Fi’ye bağlama)* |
| E-stop | Acil | — | Röle OFF, `STOP · Zone X` |

## Repo yapısı

Tek repo; klasör sınırlarına uyun.

```text
safelink-q/
├── docs/                 # Protokol, BOM, kablo, demo storyboard
├── firmware/
│   ├── esp-node/         # A — ESP32-CAM
│   └── unoq-mcu/         # B — UNO Q MCU (durum makinesi, GPIO, OLED)
├── linux/                # B — UNO Q Linux (AI, şerit, log, web)
└── README.md
