# BOM — Merkezi panel (B)

Kaynak: SafeLink-Q-AI-Plan-BOM-TODO.pdf · Robotistan fiyatları yaklaşık; sipariş öncesi stok/kur kontrol edin.  
UNO Q ödüldür (sepete yazılmaz). ~50 USD çek ≈ 2400–2500 TL.

## Panel çekirdek

| # | Ürün | Adet | ~TL | Not |
|---|------|------|-----|-----|
| 6 | 0.96" OLED SSD1306 (I2C) | 1 | ~155 | D20/D21 |
| 7 | 2 kanal 5V röle kartı | 1 | ~76 | CH1 = enable |
| 8 | 16mm mantar e-stop | 3 | ~279 | Zone 1–3, NC |
| 9 | 12mm kilit anahtarı ON-OFF | 1 | ~27 | KEY RESET |
| 10 | Yeşil START butonu (anlık) | 1 | ~5 | ARMED→NORMAL |

## Prototip / güç / muhafaza

| # | Ürün | Adet | ~TL | Not |
|---|------|------|-----|-----|
| 12 | Orta boy breadboard | 1 | ~30 | |
| 13 | Jumper M-M + M-F (40) | 1+1 | ~100 | veya set (#14) |
| 15 | 5V 2A DC adaptör | 1 | ~119 | Panel güç |
| 16 | Proje kutusu 96×158×53 | 1 | ~262 | Panel |

## Paylaşımlı göstergeler (A BOM ile birlikte)

| Ürün | Adet | Not |
|------|------|-----|
| Pasif buzzer | 1 | Panel |
| 5mm RGB LED | 1 | Panel |
| 330R direnç paketi | 1 | RGB |

## Alınmayanlar (v1)

- HC-SR04 (ultrason yok)
- Ek kamera / Media Carrier / Pi CSI
- Node kutusu (#17) ve ESP/FTDI → **A**

## Sepet notu

A’nın RHYX + FTDI + node parçaları ile **tek sepet** tercih edilir. Minimum panel çekirdek + kablo ≈ düşük band; kutu+adaptör ile çeki doldurma.
