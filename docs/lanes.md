# Sabit şerit geometrisi (v1)

**Owner:** B · **Reviewer:** A  
Frame: QVGA (320×240). Y ekseni: **0 = üst**, **height-1 = alt** (OpenCV).  
Şeritler **alttan** (forklift’e yakın = kırmızı).

## Varsayılan bantlar (yükseklik %)

| Seviye | y aralığı (alttan %) | Anlam |
|--------|----------------------|--------|
| RED | 0–25% from bottom | Yakın |
| ORANGE | 25–45% from bottom | Orta |
| YELLOW | 45–70% from bottom | Uzak |
| CLEAR | above 70% from bottom | Bant dışı |

`linux/config.py` ve `zones.py` ile aynı sayılar.

## Kutu × şerit

- İnsan kutusunun **alt kenarı** (feet/yakın kenar proxy) hangi banda düşüyorsa o seviye.
- Birden fazla banda değiyorsa **en yüksek şiddet** kazanır: RED > ORANGE > YELLOW > CLEAR.
- İnsan yok → `CLEAR` / `WARN_CLEAR`.

## Kalibrasyon

Demo günü sahne yüksekliğine göre `%` değerlerini güncelleyin; PROTOCOL string’leri değişmez.
