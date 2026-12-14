# Demo storyboard — 45 saniye

Sonuç kayıtları: [tests.md](tests.md) · Video: TODO — demo videosu linki

| sn | Kim | Aksiyon | Beklenen |
|----|-----|---------|----------|
| 0–5 | Sürücü (panel) | Panel anlatımı: kablolu e-stop vs Wi‑Fi uyarı | Kapsam net |
| 5–10 | Sürücü (panel) | KEY + START | OLED `NORMAL`, röle ON |
| 10–22 | Ekip | Yaya kameraya arkadan yaklaşır (canlı MobileNet) — gecikirse sahte `WARN_RED` | OLED `UYARI`, panel + node alarm, web’de kutu + şerit |
| 22–25 | Sürücü (panel) | Z3 MUTE bas (opsiyonel: Z2 ACK) | Panel buzzer susar, OLED `MUTE`; röle ON kalır |
| 25–35 | Sürücü (panel) | **Z1** mantar e-stop | Röle OFF, `STOP · Zone 1`, buzzer tekrar öter (mute temizlenir) |
| 35–40 | Sürücü (panel) | Kilit RESET | `ARMED` |
| 40–45 | Sürücü (panel) | START | Tekrar `NORMAL` |

## Başarı kriteri

1. START → NORMAL  
2. Uyarı (canlı AI veya sahte) → UYARI + node alarm  
3. Z3 MUTE yalnızca buzzer’ı susturur, röleye dokunmaz  
4. Z1 → röle OFF + `STOP · Zone 1`; STOP buzzer’ı susturulamaz  
5. RESET → START ile dönüş  
6. [scope.md](scope.md) beyanı görünür  

## Fallback (AI gecikirse)

`main.py`’yi durdur, sonra `python -m tools.send_fake_warn RED --ip 192.168.4.1` (çalışan `main.py` keepalive ile üzerine yazar). Kablolu Z1 e-stop her durumda çalışır; demo ayakta kalır.
