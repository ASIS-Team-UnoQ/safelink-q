# Demo storyboard — 45 saniye

**Owner:** B · **Reviewer:** A

| sn | Kim | Aksiyon | Beklenen |
|----|-----|---------|----------|
| 0–5 | B | Panel anlatımı: kablolu e-stop vs Wi‑Fi uyarı | Kapsam net |
| 5–10 | B | KEY + START | OLED `NORMAL`, röle ON |
| 10–25 | A/B | Yayayı arkadan yaklaştır **veya** sahte `WARN_RED` | OLED `UYARI`, node alarm |
| 25–35 | B | Herhangi mantar e-stop | Röle OFF, `STOP · Zone X` |
| 35–40 | B | Kilit RESET | `ARMED` |
| 40–45 | B | START | Tekrar `NORMAL` |

## Başarı kriteri

1. START → NORMAL  
2. Uyarı (gerçek/sahte) → UYARI + node alarm  
3. Mantar → röle OFF + STOP · Zone X  
4. RESET → START ile dönüş  
5. [scope.md](scope.md) beyanı görünür  

## Fallback (AI gecikirse)

`python -m tools.send_fake_warn RED` veya Bridge `set_warn_level("RED")` + kablolu e-stop. Demo ayakta kalır.
