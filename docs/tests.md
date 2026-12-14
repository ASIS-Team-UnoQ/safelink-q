# Testler ve sonuçlar — SafeLink Q

Yazılım testleri PC’de (Windows, Python 3.11) çalıştırıldı; donanım testleri UNO Q panel ve ESP32-CAM düğümü üzerinde yapıldı. Yapım süreci: [development-log.md](development-log.md).

---

## 1. Yazılım testleri (geçti)

### 1.1 Şerit + seviye filtresi birim testleri

```bash
cd linux
python -m tools.test_zones
```

```text
zones OK · lanes env OK · level filter OK
```

Kapsam: kutu → şerit eşlemesi, `LANE_*` ortam değişkenleri (sırasız değer verilirse hata), seviye filtresi (tek kare titreme yok sayılır, 2 karede yükselir, kesintisiz 6 karede düşer, karışık seri, reset).

### 1.2 MobileNet-SSD örnek görüntü

```bash
python -m tools.download_models
python -m tools.test_detector
```

```text
params: DETECT_CONF=0.45 DETECT_NMS=0.4 DETECT_MIN_BOX_H_FRAC=0.08 lanes=LaneBands(red_max=0.25, orange_max=0.45, yellow_max=0.7)
OK: 1 person box(es); lane_level=RED (lane depends on feet Y)
  [0] (71,63)-(459,328)
```

### 1.3 PC uçtan uca (simülatör + gerçek model)

İki terminal: `python -m tools.sim_node --jpeg-file models/sample_person.jpg` ve `DETECTOR=mobilenet_ssd ESP_IP=127.0.0.1 BRIDGE_ENABLED=0 python main.py`.

```text
INFO main: listening UDP 5005; WARN → 127.0.0.1:5006 every 300ms; detector=mobilenet_ssd
INFO main: link → LINK_LOST
INFO main: link → LINK_OK
INFO main: warn → RED
```

Simülatör tarafında `WARN_RED` ~300 ms aralıkla tekrar geldi (keepalive). Stub detector ile de aynı akış doğrulandı (`WARN_CLEAR` → `WARN_RED`).

### 1.4 MCU durum makinesi host testi

`state_machine.cpp` ve `outputs.cpp`, sahte bir `Arduino.h` ile PC’de g++ (C++17) ile derlenip senaryo testinden geçirildi:

| Senaryo | Beklenen | Sonuç |
|---------|----------|-------|
| START | `ARMED → NORMAL`, röle ON | Geçti |
| Z3 MUTE iki kez | mute aç/kapa, röle değişmez | Geçti |
| `RED` + Z2 ACK | buzzer susar | Geçti |
| Aynı seviye tekrar (Bridge resync) | ACK korunur | Geçti |
| Seviye değişimi / CLEAR | ACK temizlenir | Geçti |
| NORMAL’de Z2 | yok sayılır | Geçti |
| MUTE açıkken Z1 | `STOP · Zone 1`, röle OFF, mute kalkar, buzzer öter | Geçti |
| STOP’ta Z2/Z3 | yok sayılır, buzzer öter | Geçti |
| Z2 + Z3 aynı anda | STOP olmaz, röle ON kalır | Geçti |

```text
state machine OK
```

---

## 2. Donanım testleri (geçti)

| Test | Nasıl | Sonuç |
|------|-------|-------|
| Panel açılış | USB besleme, Serial 115200 | `state=ARMED … relay=0` |
| START | D6 butonu | `NORMAL`, röle ON |
| Mantar e-stop | D2 | `STOP · Zone 1`, röle OFF |
| KEY RESET + START | D5, D6 | `ARMED` → `NORMAL` |
| Tam döngü | yukarıdakiler art arda | `NORMAL ↔ STOP ↔ ARMED`, röle 1 ↔ 0 |
| ESP kareler | ESP hotspot + `main.py` | Kareler UDP 5005’ten alındı |
| Sahte uyarı | `send_fake_warn RED` / `CLEAR` | ESP kırmızı + alarm / yeşil + sessiz |
| ESP RGB | seviye seviye | Doğru renkler |
| ESP buzzer | transistörlü pasif modül | Seviye desenleri çalışıyor |

<!-- TODO: foto — Serial Monitor çıktısı -->
<!-- TODO: video — panel tam döngü -->
<!-- TODO: video — ESP RGB + buzzer -->

---

## 3. Tezgâh test listesi (prova öncesi)

Tüm sistem bağlıyken (ESP hotspot + UNO Q Linux + panel):

- [ ] Yeni MCU firmware yüklendi; Serial’de `mute=0 ack=0`
- [ ] UNO Q’da `python main.py` → `link → LINK_OK` ([linux/README.md](../linux/README.md))
- [ ] Canlı AI → ESP RGB/buzzer `WARN_*`; web’de kutu + şerit; gerekirse `LANE_*` ayarı
- [ ] Keepalive: `main.py` durunca ESP ~1 s içinde LINK LOST
- [ ] Bridge: OLED `UYARI` + seviye; KEY RESET + START sonrası UYARI geri gelir
- [ ] Z1 → `STOP · Zone 1`, röle OFF
- [ ] Z2 ACK: UYARI buzzer’ı susar, seviye değişince tekrar öter
- [ ] Z3 MUTE: buzzer susar, OLED `MUTE`; Z1’e basınca mute kalkar, STOP öter
- [ ] KEY + START → `NORMAL`
- [ ] **Wi‑Fi koparma:** ESP kapatılır → LINK LOST, röle aynı kalır; Z1 hâlâ keser
- [ ] 45 sn demo provası ([demo-45s.md](demo-45s.md))

**Sonuçlar:** TODO — tezgâh testi tarih / notlar

<!-- TODO: video — tezgâh testi -->

---

## Bilinen sınırlar

- QVGA, yazılım JPEG ve ~9–10 fps nedeniyle uzak/kısmi görünen kişiler kaçabilir; şerit bantları sahneye göre kalibre edilmelidir.
- AI yolu olasılıksaldır; bu yüzden röleyi hiçbir zaman sürmez. Acil kesme yalnızca kablolu Z1’dedir.
