# Yapım günlüğü — SafeLink Q

Projenin baştan sona nasıl geliştiğini, nerede takıldığımızı ve nasıl çözdüğümüzü sırasıyla anlatır. Test çıktıları: [tests.md](tests.md).

**Zaman aralığı:** Kasım – Aralık 2026 · **Ekip:** ASIS-Team-UnoQ

---

## 1. Fikir ve protokol (Kasım 2026)

**Yaptık:** Forklift arka kör noktası için “kamera uyarır, kablo keser” fikrini iki bağımsız yola böldük. Kamera düğümü ile UNO Q arasında sözleşmeyi en başta yazdık ([PROTOCOL.md](PROTOCOL.md)):

- ESP → UNO Q: UDP **5005**, QVGA JPEG + ~300 ms JSON heartbeat
- UNO Q → ESP: UDP **5006**, düz metin `WARN_CLEAR` | `WARN_YELLOW` | `WARN_ORANGE` | `WARN_RED`
- Linux ↔ MCU: Bridge RPC (`set_warn_level`, `set_link_lost`, `get_state`, `get_stop_zone`)

**Karar:** Wi‑Fi üzerinden gelen hiçbir komut röleyi kesmez. Bu kural sonraki tüm tasarımı belirledi.

**Neden önce protokol:** İki kişi iki ayrı kartta paralel çalıştı. Port ve metinler baştan sabit olunca entegrasyon günü sürpriz çıkmadı.

---

## 2. Donanım gelmeden PC’de deneme

**Yaptık:** Parçalar gelmeden önce Linux tarafını PC’de tam çalışır hâle getirdik:

- `tools/sim_node.py` — ESP’yi taklit eder (heartbeat + JPEG yollar, `WARN_*` dinler)
- Stub detector — sabit bir kutu üretir, akışı modelsiz test etmeye yarar
- MobileNet-SSD (OpenCV DNN) — `tools/download_models.py` ile indirilir, `tools/test_detector.py` ile denenir
- `tools/test_zones.py` — şerit hesabının birim testi

**Sorun:** OpenCV 5’te Caffe model desteği kaldırıldı. **Çözüm:** `opencv-python-headless>=4.8,<5` ile sabitledik.

<!-- TODO: ekran görüntüsü — PC’de web arayüzü + simülatör -->

---

## 3. UNO Q panel kurulumu (Aralık 2026)

**Yaptık:** MCU firmware’ini ([firmware/unoq-mcu](../firmware/unoq-mcu/)) yükleyip paneli adım adım bağladık: önce yalnızca Serial çıktısı, sonra OLED, röle, KEY, START ve üç mantar buton.

**Sorunlar ve çözümler:**

- **Röle ters çalışıyordu.** Kullandığımız röle kartı active-LOW. `pins.h` içinde `RELAY_ACTIVE_HIGH 0` yaptık; Serial’deki `relay=` değeri esas alındı.
- **Açılışta bir buton basılı görünüyordu.** Kod hatası sandık; buton fiziksel olarak basılı kalmıştı. Ders: önce Serial durum satırına bak, sonra koda.
- **Kararlı okuma** için tüm girişlere 30 ms debounce ekledik (`INPUT_DEBOUNCE_MS`).

**Sonuç:** Tam döngü geçti: `ARMED → NORMAL → STOP → ARMED → NORMAL`, röle 1 ↔ 0.

<!-- TODO: foto — panel ilk kablolama (breadboard) -->
<!-- TODO: foto — OLED STOP · Zone 1 -->

---

## 4. ESP32-CAM + RHYX M21-45 kamera

**Yaptık:** Kamera düğümü kendi Wi‑Fi hotspot’unu (`SafeLink-Q`, `192.168.4.1`) kurar; UNO Q ona statik `192.168.4.2` ile bağlanır. Böylece sahada router gerekmez.

**Sorunlar ve çözümler:**

- **Kamera JPEG vermiyordu.** RHYX M21-45’teki GC2145 sensöründe donanım JPEG yok. Firmware RGB565 yakalayıp JPEG’i yazılımda kodluyor, kaliteyi kare başına ≲14 KB olacak şekilde otomatik ayarlıyor. Akış: QVGA, ~9–10 fps.
- **Kart açılışta çöküyordu.** Varsayılan QIO/80 MHz flash ayarı bu kartta `esp_flash_spi_init` hatası veriyordu; **DIO / 40 MHz** ile çözüldü.
- **Ortak GND çalışmıyordu.** Kartımızda U0T altındaki “GND” etiketli pin gerçekte toprak değil; 5V yanındaki GND kullanıldı.
- **Brownout reset:** Hotspot + kamera akım tepesi yapıyor; ≥ 2 A 5 V besleme şart.

**Sonuç:** Windows’ta ve UNO Q’da `main.py` kareleri UDP 5005’ten aldı.

<!-- TODO: foto — ESP32-CAM düğümü -->

---

## 5. ESP yerel göstergeler (RGB LED + buzzer)

**RGB LED:** İlk denemede renkler ters çıktı (RED’de yeşil, CLEAR’da kırmızı yanıyordu). Önce LED bacaklarının yönü düzeltildi (GPIO + direnç + LED doğru sırada), sonra renk–pin eşlemesi firmware’de düzeltildi. Son hâl: ortak anot RGB, uzun bacak 3V3, R = GPIO 14, G = GPIO 2, B = GPIO 15 (her biri 330 Ω).

**Buzzer:** İlk sepette transistör yoktu; çıplak buzzer’ı ESP32 pini doğrudan yeterince süremedi. **Çözüm:** Sonradan transistörlü pasif buzzer modülü alındı (S → GPIO 13, VCC → 3V3). Seviyeye göre bip desenleri çalışıyor.

<!-- TODO: video — ESP buzzer + RGB seviye testi -->

---

## 6. Uyarı yolu: sahte ve gerçek WARN

**Yaptık:** Yapay zekâdan bağımsız olarak önce uyarı yolunu kanıtladık: `tools/send_fake_warn.py RED` → ESP kırmızı + sürekli alarm, `CLEAR` → yeşil + sessiz. Ardından gerçek kareler ESP hotspot’u üzerinden terminale aktı.

**Neden:** Demo günü AI gecikirse sahte WARN + kablolu e-stop ile sistem yine gösterilebilir ([demo-45s.md](demo-45s.md)).

---

## 7. Yapay zekâyı bu kameraya göre sıkılaştırma

Düşük çözünürlüklü, yazılım JPEG’li bir akışta ham MobileNet çıktısı titriyordu. Yeni model yerine mevcut modeli ayarladık:

| Ayar | Değer | Etki |
|------|-------|------|
| `DETECT_CONF` | 0.45 | Zayıf tespitleri eler |
| `DETECT_NMS` | 0.4 | Aynı kişiye ait çift kutuları birleştirir |
| `DETECT_MIN_BOX_H_FRAC` | 0.08 | QVGA’da ~19 px’ten kısa kutuları atar |
| `LEVEL_RAISE_FRAMES` / `LEVEL_CLEAR_FRAMES` | 2 / 6 | Seviye 2 karede yükselir, 6 karede düşer |
| `WARN_KEEPALIVE_MS` | 300 | Seviye değişmese de ESP’ye tekrar yollanır |
| `BRIDGE_SYNC_MS` | 1000 | MCU’ya seviye her saniye yeniden eşitlenir |
| `LANE_*_MAX` | 0.25 / 0.45 / 0.70 | Şerit sınırları `.env` ile ayarlanır |

Ek olarak web arayüzüne kutu ve şerit çizgileri çizen bir overlay ekledik; şerit kalibrasyonu artık ekrana bakarak yapılıyor ([lanes.md](lanes.md)).

**Sorun:** Örnek fotoğraf (73 KB) tek UDP paketine sığmadığı için simülatör çöktü. **Çözüm:** Simülatör büyük dosyaları kameranın gerçek çözünürlüğü olan QVGA’ya küçültüp yolluyor.

<!-- TODO: ekran görüntüsü — web arayüzünde kutu + şerit overlay -->

---

## 8. Mantar butonların yeniden tasarımı

**İlk tasarım:** Üç mantar butonun üçü de e-stop idi (Zone 1–3).

**Sorun:** Tek bir sürücü kabininde üç ayrı acil stop gereksizdi; buna karşılık sürekli öten uyarı buzzer’ını susturacak bir yol yoktu.

**Yeni tasarım:**

| Buton | Görev |
|-------|-------|
| Z1 (D2) | Tek acil stop — röle OFF, `STOP · Zone 1` |
| Z2 (D3) | ACK — o anki uyarı seviyesinin buzzer’ını susturur; seviye değişince tekrar öter |
| Z3 (D4) | MUTE — panel buzzer’ını aç/kapa |

**Güvenlik kuralı:** STOP alarmı hiçbir butonla susturulamaz; STOP’a girince mute kendiliğinden kalkar. Z2/Z3 röleye dokunmaz.

Yeni mantık kartsız olarak g++ ile host testinden geçirildi ([tests.md](tests.md)).

<!-- TODO: video — Z3 MUTE ve Z1 STOP anı -->

---

## Sırada

- Tezgâh test listesinin tamamı ve 45 sn demo provası ([tests.md](tests.md))
- Panel ve ESP düğümü için 3D baskı kutu — Fusion 360 ile tasarlanıp kendi yazıcımızda basılacak

<!-- TODO: render — Fusion 360 kutu tasarımı -->
