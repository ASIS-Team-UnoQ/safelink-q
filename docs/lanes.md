# Sabit şerit geometrisi (v1)

Frame: QVGA (320×240). Y ekseni: **0 = üst**, **height-1 = alt** (OpenCV).  
Şeritler **alttan** (forklift’e yakın = kırmızı).

## Varsayılan bantlar (yükseklik %)

| Seviye | y aralığı (alttan %) | Anlam |
|--------|----------------------|--------|
| RED | 0–25% from bottom | Yakın |
| ORANGE | 25–45% from bottom | Orta |
| YELLOW | 45–70% from bottom | Uzak |
| CLEAR | above 70% from bottom | Bant dışı |

`linux/config.py` varsayılanları; `.env` ile ezilebilir: `LANE_RED_MAX=0.25`, `LANE_ORANGE_MAX=0.45`, `LANE_YELLOW_MAX=0.70` (şart: 0 < red < orange < yellow ≤ 1, yoksa `main.py` açılmaz).

## Kutu × şerit

- İnsan kutusunun **alt kenarı** (feet/yakın kenar proxy) hangi banda düşüyorsa o seviye.
- Birden fazla banda değiyorsa **en yüksek şiddet** kazanır: RED > ORANGE > YELLOW > CLEAR.
- İnsan yok → `CLEAR` / `WARN_CLEAR`.

## Gürültü filtresi

- MobileNet: `DETECT_CONF` (0.45), `DETECT_NMS` (0.4), `DETECT_MIN_BOX_H_FRAC` (0.08 → QVGA’da ~19 px’ten kısa kutu atılır).
- Seviye histerezisi: yükselme `LEVEL_RAISE_FRAMES` (2 kare), düşme `LEVEL_CLEAR_FRAMES` (6 kare ≈ 0.6 s @ 10 fps). Tek karelik titreme WARN göndermez.

## Kalibrasyon (web overlay)

1. `python main.py` çalışırken `http://192.168.4.2:8080` aç (PC’de `127.0.0.1`).
2. Karede kesikli çizgiler: kırmızı / turuncu / sarı şerit sınırları; camgöbeği kutular = tespit edilen insanlar. Altta `level`, `raw` ve aktif `LANE_*` değerleri.
3. Kişiyi forkliftten istenen mesafelerde durdur; ayaklarının (kutunun alt kenarı) doğru banda düştüğünü kontrol et.
4. Gerekirse `.env`’de `LANE_*` değerlerini değiştir, `main.py`’yi yeniden başlat.

PROTOCOL string’leri değişmez.
