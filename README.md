# SafeLink Q

**Forklift arkasını görür. Tehlikeyi uyarır. Acili kabloyla keser.**

Forklift arka görüş güvenlik prototipi — Arduino UNO Q üzerinde yapay zekâ ile insan tespiti + kablolu acil stop; ESP32-CAM kamera düğümü.

<p align="center">
  <img src="assets/dual-path.svg" alt="SafeLink Q iki yol: Wi-Fi uyarı ve kablolu e-stop" width="880"/>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-prototype-F5A623?style=for-the-badge&labelColor=0B1220" alt="Prototype"/>
  <img src="https://img.shields.io/badge/license-MIT-2A9D8F?style=for-the-badge&labelColor=0B1220" alt="MIT License"/>
  <img src="https://img.shields.io/badge/Arduino-UNO%20Q-2A9D8F?style=for-the-badge&labelColor=0B1220" alt="Arduino UNO Q"/>
  <img src="https://img.shields.io/badge/ESP32--CAM-node-E87B1A?style=for-the-badge&labelColor=0B1220" alt="ESP32-CAM"/>
  <img src="https://img.shields.io/badge/team-ASIS--Team--UnoQ-E8EEF4?style=for-the-badge&labelColor=0B1220" alt="ASIS-Team-UnoQ"/>
</p>

<p align="center">
  <a href="#video"><strong>Video</strong></a> ·
  <a href="#arduino-uno-qnun-rolü"><strong>Mimari</strong></a> ·
  <a href="docs/tests.md"><strong>Testler</strong></a> ·
  <a href="docs/BOM.md"><strong>BOM</strong></a> ·
  <a href="#devre-şemaları"><strong>Devre</strong></a> ·
  <a href="docs/scope.md"><strong>Kapsam</strong></a> ·
  <a href="LICENSE"><strong>MIT</strong></a>
</p>

---

## Video

**TODO: demo videosu linki** (45 sn senaryo: [docs/demo-45s.md](docs/demo-45s.md))

<!-- TODO: video kapak görseli — docs/images/demo-cover.jpg -->

---

## Problem

Forkliftlerde arka taraf kör noktadır. Geri manevra sırasında arkadan geçen bir yaya sürücü tarafından geç fark edilebilir ve bu an ciddi yaralanmalara yol açabilir. Ayna ve geri vites bip sesi kişinin **ne kadar yakın** olduğunu söylemez, sürekli öttüğü için de zamanla duyulmaz hâle gelir.

## Çözüm

SafeLink Q, forkliftin arkasına takılan bir kamera ile yayayı tespit eder, mesafeye göre **kademeli uyarı** verir ve sürücü kabinine bir kontrol paneli koyar. Tasarımın temeli **iki bağımsız yol**dur:

| | Yol | Ne yapar | Taşıma |
|--|-----|----------|--------|
| <img src="assets/icon-lanes.svg" width="40" alt=""/> | **AI + sabit şeritler** | Sarı / turuncu / kırmızı uyarı (LED, buzzer, OLED) | Wi‑Fi (`WARN_*`) |
| <img src="assets/icon-relay.svg" width="40" alt=""/> | **Mantar e-stop (Z1)** | Makine enable hattını keser | **Kablolu** GPIO → röle |

> **Wi‑Fi asla stop yolu değildir.** `WARN_RED` bile yalnızca uyarı üretir; röleyi sadece kablolu Z1 butonu keser. Ağ koparsa uyarı sistemi “link kaybı” gösterir, acil stop yine çalışır.

## Özgün yönler

- **İki yollu güvenlik ilkesi:** Yapay zekâ “gözdür”, karar veren değil. Kablosuz ve olasılıksal olan tespit yolu röleye hiçbir zaman dokunamaz; güvenlik kritik kesme yalnızca kablolu ve deterministik yoldan yapılır.
- **Ayak hizasına göre şerit:** Kişinin kutusunun **alt kenarı** (ayakları) hangi bantta ise seviye odur. Böylece uzun ya da kısa insan, yakın ya da uzak kişi doğru şeride düşer; pahalı derinlik sensörü gerekmez.
- **Router gerektirmeyen ağ:** ESP32-CAM kendi hotspot’unu (`SafeLink-Q`) kurar, UNO Q ona bağlanır. Forklift sahada hiçbir altyapıya ihtiyaç duymaz.
- **Güvenli tarafta kalan ağ protokolü:** Seviye histerezisi (2 kare yüksel / 6 kare düş) tek karelik titremeyi süzer; terminal mevcut seviyeyi her **300 ms** tekrar yollar. Kaybolan bir paket alarmı takılı bırakmaz, sessizlik “LINK LOST” olarak görünür.
- **Operatör ergonomisi:** Z2 **ACK** o anki uyarıyı onaylayıp susturur, Z3 **MUTE** buzzer’ı kapatır — ama **STOP alarmı asla susturulamaz** ve STOP’a girince mute kendiliğinden kalkar. Uyarı yorgunluğu azalır, acil durum gözden kaçmaz.
- **Düşük maliyetli kamera ile çalışan AI:** Donanım JPEG’i olmayan GC2145 sensörlü RHYX M21-45 kamera, yazılım JPEG ile QVGA ~9–10 fps akış verir; MobileNet-SSD bu gürültülü akışa göre eşik/NMS/min-kutu ayarlarıyla sıkılaştırıldı.

---

## Arduino UNO Q’nun rolü

UNO Q projenin **merkezidir**: aynı kart üzerinde hem yapay zekâyı (Linux tarafı) hem de güvenlik kritik gerçek zamanlı I/O’yu (MCU tarafı) çalıştırır. Ayrı bir PC veya ikinci bir mikrodenetleyici gerekmez.

```mermaid
flowchart LR
  subgraph espNode [ESP32-CAM düğümü - forklift arkası]
    cam[RHYX M21-45 kamera]
    espAlarm[RGB LED + buzzer]
  end
  subgraph unoq [Arduino UNO Q - kabin paneli]
    subgraph linuxSide [Linux MPU - Debian]
      rx[UDP alıcı]
      detect[MobileNet-SSD insan tespiti]
      lanes[Şerit + seviye filtresi]
      web[Web arayüzü :8080]
    end
    subgraph mcuSide [STM32 MCU - gerçek zamanlı]
      sm[Durum makinesi]
      io["Z1 Z2 Z3 KEY START"]
      out["Röle OLED buzzer RGB"]
    end
  end
  cam -->|"UDP 5005 JPEG + heartbeat"| rx
  rx --> detect --> lanes
  lanes -->|"UDP 5006 WARN_*"| espAlarm
  lanes -->|"Bridge RPC set_warn_level"| sm
  lanes --> web
  io --> sm --> out
```

| UNO Q tarafı | Görevi | Kod |
|--------------|--------|-----|
| **Linux (MPU, Debian)** | ESP’den gelen JPEG kareleri alır; OpenCV DNN ile MobileNet-SSD insan tespiti; kutu → şerit → seviye; histerezis; ESP’ye `WARN_*` + 300 ms keepalive; olay logu; kutu ve şerit çizgili canlı web arayüzü | [`linux/`](linux/) |
| **MCU (STM32)** | Z1 e-stop, Z2 ACK, Z3 MUTE, KEY, START girişleri (30 ms debounce); `ARMED → NORMAL → UYARI → STOP` durum makinesi; röle, OLED SSD1306, aktif buzzer, RGB | [`firmware/unoq-mcu/`](firmware/unoq-mcu/) |
| **Bridge RPC** | Linux ↔ MCU haberleşmesi; Arduino Router üzerinden MessagePack (`/var/run/arduino-router.sock`): `set_warn_level`, `set_link_lost`, `get_state`, `get_stop_zone` | [`linux/bridge_client.py`](linux/bridge_client.py) · [`bridge_rpc.cpp`](firmware/unoq-mcu/bridge_rpc.cpp) |

**Neden UNO Q?** Yapay zekâ için Linux, güvenlik için gerçek zamanlı MCU gerekir. UNO Q ikisini tek kartta birleştirir ve aralarını Bridge ile bağlar. Mimari kararımız da bu ayrıma dayanır: Linux tarafı ne kadar karmaşık olursa olsun **röleyi yalnızca MCU, yalnızca kablolu Z1 ile** keser. Linux çökse bile panel ve acil stop çalışmaya devam eder.

---

## Nasıl çalışır

1. ESP32-CAM QVGA JPEG kareleri ve 300 ms’de bir heartbeat’i UDP **5005** ile UNO Q’ya yollar.
2. UNO Q Linux tarafı her kareyi MobileNet-SSD’den geçirir, kişinin ayak hizasına göre şeridi bulur.
3. Seviye filtresinden geçen sonuç ESP’ye UDP **5006** ile `WARN_*` olarak, MCU’ya Bridge ile `set_warn_level` olarak gider.
4. ESP kendi RGB LED ve buzzer’ı ile, panel OLED / buzzer / RGB ile uyarır. Röle değişmez.
5. Sürücü Z1’e basarsa MCU röleyi anında keser; çıkış yalnızca KEY RESET + START ile.

### Şeritler (kare yüksekliğinin alttan yüzdesi)

| | Seviye | Bant | ESP düğümü | Panel |
|--|--------|------|------------|-------|
| 🔴 | **RED** | 0–25% | Kırmızı, sürekli alarm | `UYARI` RED, sürekli bip |
| 🟠 | **ORANGE** | 25–45% | Turuncu, hızlı bip | `UYARI` ORANGE |
| 🟡 | **YELLOW** | 45–70% | Sarı, yavaş bip | `UYARI` YELLOW |
| 🟢 | **CLEAR** | 70% üstü / kimse yok | Yeşil, sessiz | `NORMAL` |

Değerler `.env` ile ayarlanır (`LANE_RED_MAX` …). Ayrıntı: [docs/lanes.md](docs/lanes.md).

### Panel butonları

| Buton | Pin | Görev |
|-------|-----|-------|
| **Z1** mantar | D2 | Acil stop: röle OFF, `STOP · Zone 1` (tek STOP kaynağı) |
| **Z2** mantar | D3 | ACK: o anki uyarı seviyesinin buzzer’ını susturur |
| **Z3** mantar | D4 | MUTE: panel buzzer’ını aç/kapa (STOP’ta etkisiz) |
| KEY | D5 | STOP’tan çıkış → `ARMED` |
| START | D6 | `ARMED` → `NORMAL`, röle ON |

Durum makinesi: [docs/state-machine.md](docs/state-machine.md) · Protokol: [docs/PROTOCOL.md](docs/PROTOCOL.md)

---

## Yapım aşamaları

| # | Aşama | Sonuç |
|---|-------|-------|
| 1 | Fikir + PROTOCOL v1 | UDP 5005/5006, `WARN_*` metinleri sabitlendi |
| 2 | PC’de donanımsız deneme | Simülatör, stub ve MobileNet-SSD ile uçtan uca akış |
| 3 | UNO Q panel kurulumu | OLED, röle, KEY, START, mantarlar — tam döngü geçti |
| 4 | ESP32-CAM + RHYX M21-45 | Yazılım JPEG, kendi hotspot’u, kareler UNO Q’ya akıyor |
| 5 | ESP göstergeler | RGB renk eşlemesi düzeltildi; buzzer transistörlü modül ile çözüldü |
| 6 | Uyarı yolu | Sahte ve gerçek `WARN_*` ile ESP alarmı doğrulandı |
| 7 | AI sıkılaştırma | Eşik/NMS/min-kutu, histerezis, keepalive, web overlay |
| 8 | Buton yeniden tasarımı | Z1 e-stop · Z2 ACK · Z3 MUTE |

Her aşamanın sorunu ve çözümü: [docs/development-log.md](docs/development-log.md)

## Testler ve sonuçlar

| Test | Sonuç |
|------|-------|
| Şerit + seviye filtresi birim testleri (`test_zones`) | Geçti |
| MobileNet-SSD örnek görüntü (`test_detector`) | 1 kişi, RED şerit |
| PC uçtan uca (simülatör + gerçek model) | `warn → RED`, ~300 ms keepalive |
| MCU durum makinesi host testi (g++) | ACK / MUTE / STOP / resync geçti |
| Panel donanım döngüsü | `NORMAL ↔ STOP ↔ ARMED`, röle 1↔0 |
| ESP kare + `WARN_*` + RGB + buzzer | Geçti |

Ayrıntılar, çıktılar ve tezgâh test listesi: [docs/tests.md](docs/tests.md)

---

## Devre şemaları

**UNO Q panel**

<p align="center"><img src="assets/wiring-panel.svg" alt="UNO Q panel bağlantı şeması" width="880"/></p>

**ESP32-CAM düğümü**

<p align="center"><img src="assets/wiring-esp-node.svg" alt="ESP32-CAM düğüm bağlantı şeması" width="880"/></p>

Pin tabloları: [docs/wiring-panel.md](docs/wiring-panel.md) · [docs/wiring-esp-node.md](docs/wiring-esp-node.md)

## Malzeme listesi

Kullanılan tüm parçalar, görevleri ve ürün linkleri: **[docs/BOM.md](docs/BOM.md)**

## Fotoğraflar

| | |
|--|--|
| **TODO: foto** — panel önden | **TODO: foto** — panel iç kablolama |
| **TODO: foto** — ESP32-CAM düğümü | **TODO: foto** — OLED `STOP · Zone 1` |
| **TODO: foto** — OLED `UYARI RED` | **TODO: ekran görüntüsü** — web arayüzü (kutu + şerit) |
| **TODO: foto** — tüm kurulum | **TODO: render** — Fusion 360 kutu tasarımı |

Fotoğraf listesi: [docs/images/README.md](docs/images/README.md)

---

## Kurulum

| Parça | Rehber |
|-------|--------|
| UNO Q Linux (AI, web, Bridge) | [linux/README.md](linux/README.md) |
| UNO Q MCU (panel firmware) | [firmware/unoq-mcu/README.md](firmware/unoq-mcu/README.md) |
| ESP32-CAM düğümü | [firmware/esp-node/README.md](firmware/esp-node/README.md) |
| Ağ (hotspot, IP’ler) | [docs/network-plan.md](docs/network-plan.md) |

## Repo yapısı

```text
safelink-q/
├── assets/               # README görselleri, ikonlar, devre şemaları (SVG)
├── docs/                 # Protokol, şeritler, durum makinesi, kablo, BOM, testler, yapım günlüğü
│   └── images/           # Fotoğraflar
├── firmware/
│   ├── esp-node/         # ESP32-CAM kamera düğümü (Arduino)
│   └── unoq-mcu/         # UNO Q MCU panel firmware (Arduino)
├── linux/                # UNO Q Linux: AI, şeritler, UDP, Bridge, web
│   ├── detector/         # MobileNet-SSD + stub
│   ├── models/           # Model dosyaları (indirme scripti ile)
│   ├── tools/            # Simülatör, testler, sahte WARN
│   └── web/              # Flask arayüzü
├── LICENSE
└── README.md
```

## Ekip — ASIS-Team-UnoQ

| İsim | Rol |
|------|-----|
| **TODO: isim** | ESP32-CAM kamera düğümü (firmware, kamera, ağ, yerel alarm) |
| **TODO: isim** | UNO Q panel + Linux (MCU firmware, AI, Bridge, web, dokümantasyon) |

---

## Kapsam / uyarı

**SafeLink Q bir eğitim / prototip sistemidir.**

- **SIL / PL** sertifikalı endüstriyel e-stop yerine geçmez.
- Wi‑Fi **asla** stop yolu değildir.
- Üretim hattına güvenlik bileşeni olarak bağlanmamalıdır.

Tam metin: [docs/scope.md](docs/scope.md)

## Lisans

[MIT](LICENSE) · Türkçe özet ve üçüncü taraf notları: [docs/LICENSE-NOTES.md](docs/LICENSE-NOTES.md)

---

<p align="center">
  <sub>ASIS-Team-UnoQ · Kasım–Aralık 2026</sub>
</p>
