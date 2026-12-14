# Kapsam beyanı / Scope

**SafeLink Q** bir **eğitim / prototip** sistemidir.

## Ne yapar

- Forklift arkası kamera + human detection + sabit sarı/turuncu/kırmızı şeritler → **uyarı** (Wi‑Fi).
- Paneldeki mantar e-stop → UNO Q MCU GPIO → **röle** (kablolu acil kesme).

## Ne yapmaz

- **SIL / PL** sertifikalı endüstriyel e-stop yerine geçmez.
- Wi‑Fi **stop yolu değildir**. Kırmızı şerit bile yalnızca uyarı + log üretir; röleyi Wi‑Fi ile kesmez.
- Ultrason (HC-SR04) **v1’de yoktur**.
- Üretim hattına güvenlik bileşeni olarak bağlanmamalıdır.

## Demo başarı kriteri

1. Panelden START → `NORMAL`.
2. Gerçek veya sahte uyarı → OLED `UYARI` + (node’da alarm).
3. Z1 mantar e-stop → röle OFF + `STOP · Zone 1` (Z2 ACK / Z3 MUTE yalnızca buzzer).
4. Kilit RESET → START ile dönüş.
5. Bu kapsam beyanı dokümanlarda görünür.

Takım: **ASIS-Team-UnoQ** · Kasım–Aralık 2026
