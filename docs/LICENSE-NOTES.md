# Lisans notları — SafeLink Q

**Yazılım lisansı:** [MIT](../LICENSE) · Copyright © 2026 ASIS-Team-UnoQ  

Bu dosya yasal MIT metninin **Türkçe özeti ve proje kapsamı**dır. Çelişki olursa İngilizce `LICENSE` geçerlidir.

---


| İzin | Açıklama |
|------|----------|
| Kullanmak | Kodu kendi bilgisayarında / lab’de çalıştırabilirsin |
| Kopyalamak | Repoyu fork / clone edebilirsin |
| Değiştirmek | Firmware, `linux/`, dokümanı kendi ihtiyacına göre düzenleyebilirsin |
| Paylaşmak | Değiştirdiğin veya orijinal kopyayı dağıtabilirsin |
| Ticari kullanım | MIT ticari kullanıma izin verir (aşağıdaki **güvenlik / kapsam** sınırları ayrıca geçerlidir) |
| Sublicense | Aynı koşullarla başkasına da verebilirsin |

**Koşul:** MIT bildirimini (copyright + permission notice) kopyaladığın / dağıttığın yazılımda **koru**.

---


| Sınır | Açıklama |
|-------|----------|
| Garanti yok | Yazılım **“AS IS”**; çalışır / güvenlidir diye söz verilmez |
| Sorumluluk yok | Yazarlar / takım; kullanımından doğan hasar, kaza, üretim kaybı için sorumlu tutulamaz (MIT’deki liability reddi) |
| SIL / PL iddiası yok | Bu lisans **endüstriyel güvenlik sertifikası vermez**. SafeLink Q eğitim / prototiptir — [scope.md](scope.md) |
| Wi‑Fi ≠ e-stop | Protokol ve tasarım gereği Wi‑Fi ile makine kesilmez; lisans bunu “güvenli e-stop” diye pazarlama hakkı vermez |
| Üretim hattına bağlama | Sertifikasız e-stop yerine kullanılmamalıdır |
| Marka / isim | “SafeLink Q” / “ASIS-Team-UnoQ” adını MIT, ticari marka lisansı olarak vermez; yanıltıcı “resmi ürün / sertifikalı güvenlik” sunumu yapma |
| Gizli bilgiler | `.env`, `wifi_secrets.h`, SSID/şifre, gerçek IP’ler **lisans kapsamında redistribüte edilecek içerik değildir** — commit etme, paylaşma |
| Karşı tarafın klasörü | A↔B sahiplik kuralı (esp-node / unoq-mcu) ekip içi süreçtir; MIT bunu silmez ama team kuralına uy |

---

Bu repodaki bağımlılıklar **kendi lisanslarına** tabidir. Örnekler (tam liste kurulumuna göre değişir):

| Bileşen | Not |
|---------|-----|
| Arduino / Zephyr board core | Arduino / ilgili paket lisansları |
| Adafruit SSD1306 / GFX | Adafruit lisansları (genelde BSD benzeri) |
| OpenCV / MobileNet ağırlıkları | OpenCV ve model kaynak lisansları — [linux/models/README.md](../linux/models/README.md) |
| ESP32 Arduino core | Espressif / Arduino-ESP32 lisansları |
| shields.io rozetleri | Harici servis; README’de hotlink |

Dağıtırken üçüncü taraf NOTICE / LICENSE dosyalarını gerektiği gibi koru.

---

## Donanım / BOM

BOM ve kablo şemaları dokümantasyondur. Fiziksel parçalar (UNO Q, ESP32-CAM, röle, butonlar) üretici koşullarına ve satın alma sözleşmelerine tabidir; MIT yalnızca **bu repodaki yazılım ve doküman metinlerini** kapsar.

---

## Özet tek cümle

**Kodu öğren, fork et, geliştir — ama SafeLink Q’yu sertifikalı fabrika e-stop’u sanma; sırları paylaşma; MIT bildirimini silme.**

Sorular: takım içi süreç için `docs/TODO-B.md` · kapsam için `docs/scope.md`.
