# HeadTracker kutusu (3D baskı)

ESP32-C3 SuperMini + GY-87 + LiPo + XL6009 + TP4056 için kapaklı, bataryalı,
kafaya takılan kutu. Ender 3 V2 Neo (0.4 mm nozul, PLA) için desteksiz
basılacak şekilde tasarlandı.

| Dosya | Açıklama |
|---|---|
| `headtracker_case.scad` | Parametrik OpenSCAD kaynağı (`part = "box" / "lid" / "caps" / "assembly"`) |
| `headtracker_box.stl` | Kutu (ağzı yukarı, baskı yönünde) |
| `headtracker_lid.stl` | Kapak (üst yüzü tablada, baskı yönünde) |
| `headtracker_caps.stl` | 2 buton başlığı (flanş tablada) |
| `preview_*.png` | Önizlemeler (montaj, kutu önden/arkadan, kapak içi/üstü) |

STL'ler doğrudan `.scad` dosyasından OpenSCAD 2026.11.14 (Manifold) ile üretildi;
üçü de kapalı/manifold. Ölçü değiştirirsen STL'leri OpenSCAD'de yeniden
dışa aktar (F6 → Export STL) ya da:
`openscad -D "part=\"box\"" -o headtracker_box.stl headtracker_case.scad`

## Dış ölçüler

- Kutu: **83.4 x 71.4 x 20.6 mm** (X x Y x Z), kayış kulaklarıyla X = 96.4 mm
- İç hacim: 79.4 x 67.4 x 17 mm
- Kapak: 80.9 x 68.9 x 2 mm (içe doğru çıkıntılarla 12.3 mm)
- Butonlar kapaktan 2.0 mm (recenter) ve 1.2 mm (ayar) taşar
- Tahmini baskı ağırlığı: kutu ~28-30 g, kapak ~13-14 g (PLA)

## Eksenler ve takma yönü

Kutu ekseni (README ve `.scad` aynı tanımı kullanır):

- **+X = takan kişinin SAĞI**, **+Y = ÖN (bakış yönü)**, **+Z = YUKARI**
- Kutu **tabanı kafaya/şapkaya** oturur, **kapak yukarı** bakar (başın tepesinde,
  eski kulaklık bandı üstü montajıyla aynı duruş).
- **Ön duvar** = ESP32 USB-C deliği ve `</>` ikonunun olduğu duvar; kapaktaki
  iki buton ve `^` ok işareti de ön kenardadır.
- Sürgülü anahtar **sağ** duvarda, şarj portu **arka** duvarın sağ köşesinde.
- 25 mm lastik/cırt kayış sol ve sağ kulaklardan geçer (kayış kutunun altından,
  kulaktan kulağa doğrultuda).

### GY-87 yönü (firmware eksen eşlemesi için)

GY-87 kutunun **ön-sol köşesinde**, tabana **düz**, çipler **yukarı** bakacak
şekilde iki vidalı direğe oturur:

- Kartın **uzun kenarı kutunun X eksenine paralel**.
- **8 pinli header sırası ÖN duvara** (+Y) bakar; **iki montaj deliği arkada**
  (XL6009 tarafında).
- Bu duruşta beklenen serigrafi: **X oku → +X (sağ duvar / takanın sağı)**,
  **Y oku → +Y (ön duvar / ileri)**, Z yukarı (kapağa doğru).

> Kartı yerine koyunca okları kontrol et. GY-87 klonlarında serigrafi
> değişebiliyor; ben oku sayfadan doğrulayamadım. Oklar yukarıdakinden
> farklıysa iki seçenek var: (a) X oku sağa bakacak şekilde kartı 180° çevir
> ve `.scad` içinde `gy_rot180 = true` yapıp kutuyu öyle bas (direkler öne
> taşınır), ya da (b) kartı olduğu gibi bırak ve okların kutuya göre gerçek
> yönünü not et; firmware'deki `IMU_MAP_*` / `HEAD_RIGHT_AXIS` ona göre ayarlanır.
> Eşlemede **okların gerçek yönü** esas alınır.

Manyetometre için: GY-87 bataryanın kablo/koruma devresi ucundan, XL6009
bobininden ve sürgülü anahtardan en uzak köşede. Yine de mag kalibrasyonunu
(`m`) her şey monte edilmiş, kapak vidalanmış halde yap.

## Yerleşim (üstten, kapak açık, ön yukarıda)

```
            ÖN (+Y)                      [</>] ESP32 USB-C
   +-----------+--[AYAR]-o---^---o-[RECENTER]-+---====---+
   |  GY-87    |  buton vida   vida  buton    |  ESP32   |
   |  X-> Y^   +------------------------------+  C3      |
   +-----------+                              +----------+
SOL|           |                              |220uF| SW=|SAĞ -> sürgülü anahtar
   |  XL6009   |        LiPo 51x34            +----------+
   |           |   (kablo ucu ARKADA)         |  TP4056  |
   |           |                              |          |
   +-----------+-o--------------------------o-+---====---+
            ARKA (-Y)   vida            vida   [pil+şimşek] TP4056 USB-C
```

- İki Type-C farklı köşelerde ve karşı duvarlarda: ESP32 **ön-sağ**, TP4056 **arka-sağ**.
- İkonlar (0.6 mm kazıma, 0.9 mm çizgi): ESP32 portunun yanında `</>`, şarj
  portunun yanında şimşekli pil. Kapakta recenter butonunun arkasında nişangah,
  ayar butonunun arkasında yukarı-aşağı ok, ön kenarda `^` (ön işareti).
- ESP32 LED'i (GPIO8) için kapakta 2.2 mm delik. İstersen şeffaf sıcak silikon
  damlasıyla kapat (ışık borusu olur). `led_pos` ile yeri ayarlanır.

## Parçalar ve varsayılan ölçüler

| # | Parça | Varsayılan ölçü (mm) | Kaynak | Basmadan önce ölç? |
|---|---|---|---|---|
| 1 | LiPo 3.7V 1000mAh (devreli) | 34 x 51 x 5.8 | Robotistan sayfası | Kalınlık ve boy (şişkinlik payı) |
| 2 | XL6009 boost | 43 x 21, yükseklik 14 | Sayfa (43x21) + verilen 14 | **Yükseklik** (trimpot/bobin) |
| 3 | 220uF 16V kondansatör | Ø6.3 x 11 | Sayfa | Hayır |
| 4 | TP4056 Type-C | 28 x 17, PCB 1.2, konnektör taşması 1.0 | Varsayım (yaygın kart) | **Evet**: en, boy, PCB kalınlığı, taşma |
| 5 | IC125B-S sürgülü anahtar | gövde 11 x 5.6 x 5.0, kol yuvası 7.5 x 4 | **Varsayım** (sayfada ölçü yok) | **Evet, mutlaka** |
| 6 | ESP32-C3 SuperMini | 22.5 x 18, PCB 1.0, konnektör taşması 1.2 | Varsayım (bilinen ölçü; sayfada yok) | PCB kalınlığı, taşma |
| 7 | GY-87 | 22 x 17, PCB 1.6, delik Ø3, delik merkezi kenarlardan 2.5 | Sayfa (22x17) + varsayım | **Evet**: delik konumları |
| 8 | 6x6 tact buton x2 | gövde 6.2, toplam yükseklik 5.0 | Varsayım | **Toplam yükseklik** (`tact_h`) |

Hepsi `.scad` dosyasının başında parametre: `batt`, `xl`, `tp`, `tp_usb_overhang`,
`esp`, `esp_usb_overhang`, `gy`, `gy_hole_inset`, `tact_h`, `cap_under`,
`cap_protrude`, `sw_body`, `sw_slot`, `sw_z`, `usb_cut`, `wall`, `floor_th`, `clr` ...

Önemli notlar:

- **Pin header'lar:** tasarım, ESP32 ve GY-87'ye kabloların **doğrudan
  lehimlendiğini** (alta bakan header yok) varsayar. GY-87'de alta bakan header
  lehimliyse `gy_standoff = 9` yap; ESP32'de varsa `esp_standoff` değerini
  büyüt (USB deliği ve kapak baskı parmağı otomatik taşınır).
- **Tact buton yüksekliği** 5 mm değilse `tact_h` değiştir; başlık boyu ve
  oturma yüksekliği ona göre hesaplanır.
- **Type-C açıklığı** 10.1 x 4.4 mm (9.5 x 3.8 + 0.3 pay), dışta fiş gövdesi
  için 13 x 7.4 mm sığ cep var. Konnektör ucu bu cebin tabanıyla aynı hizaya
  gelir (`*_usb_overhang` ile ayarla).
- Daha hafif olsun istersen `wall = 1.6`, `lid_th = 1.6` deneyebilirsin
  (yaklaşık 8 g kazanç, biraz daha az rijit).

## Kartlar nasıl sabitleniyor

- **ESP32 ve TP4056:** kartın ön kenarı duvara dayanır, konnektör deliğe girer.
  Arkada tam genişlikte **dayama (backstop)** çıtası var: kablo takınca kart
  içeri kaçamaz. Kapaktaki iki **baskı parmağı** Type-C gövdelerinin üstüne
  0.4 mm boşlukla iner; fiş takılıyken kart yukarı kalkamaz. Kartı eğik tutup
  önce konnektörü deliğe sok, sonra arkayı indir. İstersen arka köşelere bir
  damla sıcak silikon.
- **GY-87:** 2 adet M2.5x6 vida (Ø3 deliklerden, baş çapı deliği örter; pul
  koyabilirsin) + header tarafında destek çıtası. Rijit ve tekrarlanabilir.
- **XL6009:** 4 köşe pabucu (2 mm) + çevre dayamaları. Alttan 1-2 mm çift
  taraflı köpük bant ya da köşelere sıcak silikon. Kapak açılınca trimpot
  üstten erişilebilir, modül sökülebilir.
- **Batarya:** kendi cebinde (35.6 x 53.8), arka vidalama direkleri ve bölme
  duvarlarıyla çevrili. Kablo/koruma devresi ucu **arkaya**. Üstüne 1.5-2 mm
  köpük yapıştır; kapaktaki iki artı (+) şeklindeki baskı ayağı köpüğe basar.
  Bataryayı asla sivri bir şeyle sıkıştırma.
- **Sürgülü anahtar:** sağ duvarda raf + iki yanak arasında, kol duvardaki
  yuvadan çıkar. Kapaktaki iki parmak gövdenin arkasına iner ve içeri
  kaçmasını önler. Kolu yuvaya eğik sokup rafa oturt.
- **Tact butonlar:** ön duvardaki iki kaidenin tepesine oturur; bacaklar
  kaidenin iki yanından aşağı sarkar (kabloları önce bacaklara lehimle).
  Bir damla yapıştırıcı yeterli. Başlıklar kapak deliğinden geçer, flanşı
  kapağın altında kalır.
- **Kondansatör:** ESP32'nin arkasındaki oluğa yatar (TP4056 ile ESP32 arası).

## Kapak kapatma: 4 x M2.5x8 vida

Kapak, duvarın üstündeki 1 mm'lik **basamağa (rebate) gömülür** ve 4 adet
M2.5x8 silindir/bombe başlı vida ile basılı direklere (Ø2.1 kılavuz delik)
vidalanır. Neden vida:

- Kafada taşınan, içinde LiPo olan bir kutu; düşünce/çarpınca açılmamalı.
- Trimpot ayarı ve parça değişimi için defalarca açılacak; PLA tırnaklar
  (snap-fit) birkaç açmada yorulur/kırılır, vida yorulmaz.
- Basamak kapağı yanal olarak konumlar, vidalar sadece aşağı çeker; kapak
  parmakları (USB, anahtar, batarya) hep aynı yere iner.
- Vida başları 1.6 mm havşaya gömülür, saça takılmaz.

Direkler batarya sütununun ön ve arka duvarlarında (köşeler kartlarla dolu).
Kapağı kaldırmak için sol duvarın üst kenarında tırnak çentiği var.
Dişler bozulursa `screw_pilot_d` ve `boss_w` büyütülüp M2.5 ısıyla gömme
somun kullanılabilir. Mümkünse **pirinç ya da A2 paslanmaz** (mıknatıs
çekmeyen) vida kullan; manyetometreyi daha az etkiler.

## Baskı ayarları (Ender 3 V2 Neo, PLA)

| Ayar | Değer |
|---|---|
| Nozul / çizgi genişliği | 0.4 mm / 0.4-0.45 mm |
| Katman | 0.2 mm (ilk katman 0.2-0.24) |
| Duvar sayısı | 3 (1.2 mm); 2 mm duvarlar zaten tam dolu çıkar |
| Üst / alt katman | 5 / 4 |
| Dolgu | %20 (gyroid ya da grid) |
| Sıcaklık | 200-210 °C nozul, 60 °C tabla |
| Hız | 40-50 mm/s, ilk katman 20 mm/s |
| Destek | **Yok** (üç parça da desteksiz) |
| Tabla tutunması | Skirt yeterli; köşe kalkarsa 3-5 mm brim |

Yönler (STL'ler zaten bu yönde):

- **Kutu:** taban tablada, ağzı yukarı. USB delikleri (10 mm), anahtar yuvası
  (7.5 mm) ve USB cepleri kısa köprü olarak basılır; ikonların üst kenarı
  0.6 mm'lik çıkıntı, sorun olmaz. Alt kenar 0.8 mm 45° pahlı.
- **Kapak:** **üst yüz tablada** (ikonlar ve vida havşaları tablaya bakar),
  parmaklar yukarı. İkonlar ilk katmanlarda oluşur; ilk katmanı fazla ezme
  ("elephant foot" telafisi 0.1-0.2 mm iyi olur).
- **Başlıklar:** flanş tablada, sap yukarı.

Önce kutuyu basıp kartları dene; tutmayan ölçü varsa parametreyi düzeltip
tekrar bas. Delikler dar gelirse Ø2 / Ø2.5 matkapla elle temizle.

## Montaj sırası

1. **XL6009'u kutuya koymadan önce** girişine batarya (ya da 3.7-4.2 V) ver,
   çıkışı multimetre ile **5.0 V**'a ayarla. ESP32'ye bağlamadan ÖNCE yap;
   fabrika ayarı genelde çok daha yüksektir ve ESP32'yi yakar.
2. Kabloları kutu dışında lehimle (aşağıdaki özet). Kısa ve ince (28-30 AWG
   silikon) kablo kullan; batarya ve güç hattında 26 AWG.
3. Tact butonların bacaklarına kablo lehimle, kaidelere oturt.
4. GY-87'yi direklere koy (header öne), 2 vidayla sabitle; okların yönünü not et.
5. XL6009'u köpük bantla sol-arka cebe yapıştır (trimpot üstte erişilebilir kalsın).
6. TP4056'yı arka-sağa, ESP32'yi ön-sağa: önce konnektör deliğe, sonra arka aşağı.
7. Sürgülü anahtarı sağ duvardaki yuvaya, kondansatörü oluğuna yerleştir.
8. Bataryayı cebine koy (kablo ucu arkada), üstüne köpük yapıştır. Kabloları
   bataryanın üstünden ve bölmelerin üzerinden geçir; bobinin üstünden geçirme.
9. Başlıkları kapak deliklerine alttan tak (uzun olan = recenter, sağ delik),
   kapağı basamağa oturt, 4 vidayı sıkmadan tak, sonra hafifçe sık (PLA dişi
   sıyırmamak için zorlamadan).
10. Kayışı kulaklardan geçir; ön işareti (`^`) ileri baksın.

## Kablolama özeti

```
LiPo (+) ---------------- TP4056 B+
LiPo (-) ---------------- TP4056 B-
TP4056 OUT+ -- sürgülü anahtar -- XL6009 IN+
TP4056 OUT- -------------------- XL6009 IN-
XL6009 OUT+ (5.0 V) ----- ESP32 5V
XL6009 OUT- ------------- ESP32 GND
220uF 16V: (+) ESP32 5V, (-) ESP32 GND   (kutuplara dikkat)

GY-87 VCC -> ESP32 3V3     GY-87 GND -> ESP32 GND
GY-87 SDA -> GPIO2         GY-87 SCL -> GPIO3

Recenter butonu: GPIO5 <-> GND      (sağ buton, nişangah ikonu)
Ayar butonu:     GPIO6 <-> GND      (sol buton, yukarı-aşağı ok ikonu)
```

## UYARILAR

- **Batarya anahtarı AÇIKKEN ESP32'nin USB'sini ASLA takma.** USB'nin 5 V'u
  XL6009 çıkışına geri besleme yapar (iki kaynak çakışır). Programlama/seri
  için: önce anahtarı KAPAT, sonra `</>` portuna kablo tak.
- **XL6009 çıkışını ESP32'ye bağlamadan ÖNCE multimetre ile 5.0 V'a ayarla.**
- Şarj sadece pil ikonlu porttan (TP4056). Şarj ederken anahtarı kapalı tut.
- LiPo'yu ezme, delme, kısa devre etme; vidaları batarya cebine taşacak
  uzunlukta seçme (M2.5x8 direğin içinde kalır).
- PLA 55-60 °C'de yumuşar; cihazı güneşte araç içinde bırakma.

## Doğrulanamayanlar

- IC125B-S anahtarın ölçüleri (ürün sayfasında yok) tamamen varsayım.
- GY-87 montaj deliği konumları ve serigrafi ok yönleri.
- ESP32-C3 SuperMini ve TP4056 PCB kalınlığı / konnektör taşması; LED'in kart
  üzerindeki tam yeri (kapak deliği kartın USB kenarından 7 mm içeride, ortada).
- Baskı toleransları: gerçek baskıda denenmedi; parçalar arası çakışma sadece
  modelde (kesişim testi) kontrol edildi.
