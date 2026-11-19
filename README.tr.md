<p align="center">
  <img src="firmware/assets/lookie-logo.svg" alt="Lookie" width="420">
</p>

# Lookie

[English](README.md) | **Türkçe**

Lookie, sürüş ve uçuş simülatörleri için geliştirilmiş, kendin yapabileceğin
bir kafa takip cihazıdır. Cihaz bir **ESP32-C3** mikrodenetleyici ve bir
**GY-87 (MPU6050)** hareket sensörü kartından oluşur. Bilgisayar cihazı standart
bir **Bluetooth gamepad** olarak tanır; bu nedenle bilgisayara ek bir yazılım
kurmanız gerekmez. Oyunda cihazın eksenlerini "sağa/sola bak" ve "yukarı/aşağı
bak" komutlarına atamanız yeterlidir.

Proje Euro Truck Simulator 2 ve American Truck Simulator ile geliştirilip bu
oyunlara göre ayarlanmıştır. Bakış yönünü joystick ekseniyle kontrol etmeye izin
veren her oyunda da kullanılabilir.

## İçindekiler

- [Nasıl çalışır](#nasıl-çalışır)
- [Özellikler](#özellikler)
- [Donanım](#donanım)
- [Kurulum](#kurulum)
- [Kullanım](#kullanım)
- [Ayarlar](#ayarlar)
- [Windows uygulaması](#windows-uygulaması)
- [Oyunda kurulum](#oyunda-kurulum)
- [Seri port komutları](#seri-port-komutları)
- [Sorun giderme](#sorun-giderme)
- [Proje yapısı](#proje-yapısı)
- [Lisans](#lisans)

## Nasıl çalışır

1. Firmware, MPU6050'nin jiroskop ve ivmeölçer verilerini saniyede 100 kez okur.
2. Madgwick filtresi bu iki veriyi birleştirerek kafanın üç boyutlu yönelimini
   hesaplar.
3. Firmware, kafanın son ortalamadan bu yana yaptığı hareketi sağ-sol (yaw),
   yukarı-aşağı (pitch) ve yatırma (roll) açılarına ayırır.
4. Bu açılar yumuşatılır, ölü bölgeden geçirilir ve ayarlanan hassasiyete göre
   gamepad eksen değerlerine dönüştürülür.
5. Eksen değerleri Bluetooth Low Energy (BLE HID) üzerinden saniyede 50 kez
   bilgisayara gönderilir.

Sağ-sol açısı, sensörün kendi ekseni yerine gerçek düşey eksen etrafında ölçülür.
Bu sayede sensör kafa bandı ya da şapka üzerinde eğik dursa bile baş çevirme
hareketi doğru şekilde algılanır.

## Özellikler

- Cihaz, gyro ve ivmeölçer füzyonuyla kafanın mutlak yönelimini hesaplar.
- Koltuk telafisi özelliği, dönen koltuğun gövdeyle birlikte dönmesinden
  kaynaklanan kaymayı kendiliğinden düzeltir. Yan bakışlar ve ayna kontrolleri bu
  düzeltmeden etkilenmez.
- Günlük kullanımda gereken bütün işlemler iki buton ve bir LED ile yapılır.
  Ortalama, düz bakış görüşü, yukarı-aşağı hassasiyeti ve sıfırlama için
  bilgisayara ihtiyaç duyulmaz.
- Ayarlar ve kalibrasyon değerleri flash bellekte saklanır ve cihaz kapatıldığında
  kaybolmaz.
- Cihaz şarj edilebilir bir Li-Po pille çalışır ve USB-C üzerinden şarj edilir.
  [`firmware/enclosure/`](firmware/enclosure/) klasörü 3D yazıcıda basılabilen bir kutu tasarımı
  içerir.
- Yardımcı bir betik, ETS2 ve ATS'de kameranın kafayı bire bir (mutlak açıyla)
  takip etmesini sağlar.

## Donanım

### Malzeme listesi

| Adet | Parça | Görevi |
|---|---|---|
| 1 | 3,7 V 1000 mAh Li-Po pil | Cihazı besler. |
| 1 | TP4056 Type-C şarj modülü | Pili USB-C üzerinden şarj eder ve aşırı boşalmaya karşı korur. |
| 1 | XL6009 DC-DC voltaj yükseltici regülatör | Pil gerilimini ESP32-C3 kartının beklediği 5,0 V'a yükseltir. |
| 1 | 220 µF 16 V elektrolitik kondansatör | ESP32-C3 kartının girişindeki 5 V beslemeyi dengeler. |
| 1 | On/Off anahtar | Pili devrenin geri kalanından ayırır. |
| 2 | Buton | Biri görüşü ortalar, diğeri ayar butonudur. Dahili pull-up dirençleri kullanıldığı için harici direnç gerekmez. |
| 1 | ESP32-C3 Mini | Ana denetleyicidir. Çoğu kartta dahili LED GPIO8'e bağlıdır ve pin LOW seviyesindeyken yanar; firmware bu LED'i geri bildirim için kullanır. |
| 1 | MPU6050 + HMC5883L/QMC5883 + BMP180 (10DOF) sensör kartı | Bu kart GY-87 adıyla satılır. Firmware MPU6050'yi kullanır. Manyetometre isteğe bağlıdır ve varsayılan olarak kapalıdır; BMP180 barometre kullanılmaz. |

### Bağlantı şeması

<p align="center">
  <img src="firmware/assets/wiring.svg" alt="Lookie bağlantı şeması" width="900">
</p>

**Güç devresi**

| Nereden | Nereye | Not |
|---|---|---|
| Li-Po (+) | TP4056 B+ | |
| Li-Po (−) | TP4056 B− | |
| TP4056 OUT+ | On/Off anahtar → XL6009 IN+ | Anahtar artı hattını keser. |
| TP4056 OUT− | XL6009 IN− | |
| XL6009 OUT+ | ESP32-C3 5V | Bağlamadan önce çıkışı 5,0 V'a ayarlayın. |
| XL6009 OUT− | ESP32-C3 GND | |
| 220 µF kondansatör (+) / (−) | ESP32-C3 5V / GND | Kondansatörün kutuplarına dikkat edin. |

**Sensör ve butonlar**

| Nereden | Nereye | Not |
|---|---|---|
| Sensör VCC | ESP32-C3 3V3 | Sensör kartı ESP32-C3'ün 3,3 V çıkışından beslenir. |
| Sensör GND | ESP32-C3 GND | |
| Sensör SDA | ESP32-C3 GPIO2 | I2C veri hattıdır. |
| Sensör SCL | ESP32-C3 GPIO3 | I2C saat hattıdır. |
| Ortalama butonu | ESP32-C3 GPIO5 ve GND | |
| Ayar butonu | ESP32-C3 GPIO6 ve GND | |

Bütün GND noktaları birbirine bağlanır.

> [!WARNING]
> - XL6009'un çıkışını ESP32-C3'e bağlamadan önce multimetreyle **5,0 V'a**
>   ayarlayın. Daha yüksek bir gerilim kartı bozabilir.
> - **Anahtar açıkken ESP32-C3'e asla USB kablosu takmayın.** Bu durumda USB'den
>   gelen 5 V ile XL6009'un çıkışı karşı karşıya gelir. Kartı programlamak için
>   bilgisayara bağlamadan önce anahtarı kapatın.
> - Pili yalnızca TP4056'nın USB-C girişinden şarj edin ve şarj sırasında anahtarı
>   kapalı tutun.

Pin atamalarını [`config.h`](firmware/config.h) dosyasındaki `I2C_SDA`, `I2C_SCL`,
`RECENTER_BTN_PIN`, `ADJUST_BTN_PIN` ve `STATUS_LED_PIN` ayarlarıyla
değiştirebilirsiniz. Bir buton pinini `-1` yaptığınızda o buton devre dışı kalır.

Sensör kartında manyetometre ve barometre, MPU6050'nin yardımcı I2C hattına
bağlıdır. Firmware açılışta MPU6050'nin **I2C bypass** modunu etkinleştirerek bu
sensörlere ana hat üzerinden erişir. Manyetometre etkinleştirilmiş ancak
bulunamamışsa firmware I2C hattını tarar ve yanıt veren adresleri seri porta
yazar.

[`firmware/enclosure/`](firmware/enclosure/) klasörü bu parçaların hepsini taşıyan, 3D yazıcıda
basılabilen bir kutu içerir. Montaj rehberi bu klasördeki README dosyasındadır.

## Kurulum

### Gereksinimler

Proje aşağıdaki yazılım sürümleriyle test edilmiştir:

| Bileşen | Test edilen sürüm | Not |
|---|---|---|
| esp32 kart paketi | 3.3.11 | Arduino IDE'nin Boards Manager bölümünden kurulur. |
| Adafruit MPU6050 | 2.2.9 | Adafruit Unified Sensor (1.1.15) ve Adafruit BusIO (1.17.4) kütüphanelerine ihtiyaç duyar. |
| Adafruit QMC5883P Library | 1.0.2 | Manyetometre kapalı olsa bile derleme için gereklidir. |
| ESP32-BLE-Gamepad (lemmingDev) | 0.7.3 | NimBLE-Arduino (2.5.1) kütüphanesini bağımlılık olarak kurar. |

`Wire` ve `Preferences` kütüphaneleri ESP32 çekirdeğiyle birlikte gelir.

### Arduino IDE ile yükleme

1. Boards Manager bölümünden **esp32** kart paketini kurun.
2. Library Manager bölümünden yukarıdaki kütüphaneleri kurun.
3. Kart olarak **ESP32C3 Dev Module** seçin.
4. Seri port çıktısını görebilmek için **USB CDC On Boot** seçeneğini
   **Enabled** yapın.
5. `firmware/firmware.ino` dosyasını açın ve karta yükleyin. Arduino IDE,
   sketch klasörünün `.ino` dosyasıyla aynı adı taşımasını ister; bu nedenle
   `firmware` klasörünün ve dosyanın adını değiştirmeyin.

### arduino-cli ile yükleme

Aşağıdaki komut projeyi derler:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc firmware
```

Aşağıdaki komut derlenen projeyi karta yükler. `COM3` yerine kartın bağlı olduğu
portu yazın:

```bash
arduino-cli upload -p COM3 --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc firmware
```

## Kullanım

### İlk açılış

1. Cihazı masa gibi sabit bir yüzeyde açın ve birkaç saniye hareket ettirmeyin.
   Firmware her açılışta jiroskopu 2 saniye boyunca kalibre eder. Hareket
   algılarsa kalibrasyonu tekrarlar. Hiç sabit bir an bulamazsa daha önce seri
   port `g` komutuyla kaydedilmiş değeri kullanır.
2. Cihaz yaklaşık 3 saniye sonra kendiliğinden ortalanır.
3. Windows Bluetooth ayarlarından **"Lookie"** cihazını eşleştirin. Bu
   ad `config.h` dosyasındaki `DEVICE_NAME` ayarıyla değiştirilebilir.
4. Cihazı başınıza takın, düz karşıya bakın ve ortalama butonuna bir kez basın.

### Butonlar ve LED

| İşlem | Sonuç |
|---|---|
| Ortalama butonuna basıp bırakın. | O anda baktığınız yön yeni merkez olur. Merkez, buton bırakıldıktan 0,3 saniye sonra, eliniz çekilip kafanız durulduğunda alınır. |
| Ortalama butonunu 3 saniye basılı tutun. | Yukarı-aşağı görüş ve hassasiyet `config.h` dosyasındaki varsayılan değerlere döner. LED bunu onaylamak için 3 kez yanıp söner. |
| Ayar butonunu basılı tutarken başınızı yukarı ya da aşağı eğin. | Düz bakarken görünen yukarı-aşağı görüş kayar. Değişikliği oyunda anında görebilirsiniz. |
| Ayar butonunu basılı tutarken başınızı bir omzunuza yatırın. | Sağ omza yatırmak yukarı-aşağı hassasiyetini artırır, sol omza yatırmak azaltır. Her 20 derecelik yatırma hassasiyeti iki katına çıkarır ya da yarıya indirir. Yeni hassasiyeti butonu bıraktıktan sonra hissedersiniz. |
| Ayar butonunu bırakın. | Görüş ve hassasiyet flash belleğe kaydedilir. LED bunu onaylamak için bir kez yanıp söner. |

Ayar butonu basılı olduğu sürece LED yanık kalır.

## Ayarlar

Bütün ayarlar [`config.h`](firmware/config.h) dosyasında bulunur. Dosyanın ilk bölümü olan
**Kullanıcı ayarları**, kullanıcıların büyük çoğunluğunun değiştirmek
isteyeceği ayarları içerir. Donanım ve gelişmiş bölümlerindeki ayarları
değiştirmeniz genellikle gerekmez.

Kullanıcı ayarlarının çoğu cihaz çalışırken [Windows uygulamasından](#windows-uygulaması)
ya da seri porttan da değiştirilebilir ve cihazın flash belleğinde saklanır. Bu
ayarlar için `config.h` dosyasındaki değerler yalnızca varsayılandır:
`config.h` dosyasında yaptığınız bir değişiklik, uygulamada **Varsayılanlar**
düğmesine bastığınızda etkili olur. Firmware'de sabit kalan ayarlar şunlardır:
`YAW_RANGE_DEG`, `*_INVERT` ayarları, `SEND_ROLL`, `ROLL_RANGE_DEG`, `ADJUST_*`
ayarları, pinler ve gelişmiş ayarlar. Bunlardan birini değiştirdikten sonra
firmware'i karta yeniden yüklemeniz gerekir.

### Sağ-sol hassasiyeti (yaw)

Firmware, sağ-sol baş açısını oyuna göndermeden önce bir hassasiyet eğrisinden
geçirir. Merkeze yakın küçük baş dönüşleri bire bir aktarılır; böylece yola ve
aynalara yapılan kısa bakışlar doğal hissettirir. Daha büyük baş dönüşleri ise
büyütülür. Bu sayede gözünüz ekranı görmeye devam ederken yan camdan dışarıya ya
da römorkun arkasına bakabilirsiniz.

| Baş dönüşü | Oyundaki bakış |
|---|---|
| 15° | 15° |
| 30° | 68° |
| 40° | 128° |
| 45° | 158° |
| 49° | 180° |

| Ayar | Varsayılan | Açıklama |
|---|---|---|
| `YAW_LINEAR_DEG` | `15` | Görüşün kafayı bire bir takip ettiği aralığı, merkezin her iki yanında derece cinsinden belirler. |
| `YAW_BLEND_DEG` | `15` | Bire bir aralığın ötesinde hassasiyet bu kadar derecelik baş dönüşü boyunca yumuşakça artar; böylece görüş hiçbir zaman sıçramaz. |
| `YAW_FAR_GAIN` | `6` | Geçiş bölgesinin ötesinde her derecelik baş dönüşünün oyunda kaç derecelik bakış üreteceğini belirler. Değeri büyüttüğünüzde arkaya daha az baş çevirerek bakabilirsiniz. `1.0` değeri eğriyi kapatır. |
| `YAW_RANGE_DEG` | `180` | Eksenin tam sapmaya ulaştığı oyundaki bakış açısını derece cinsinden belirler. ETS2/ATS betiğini kullanıyorsanız betik de aynı değeri kullanmalıdır (`-YawRangeDeg`, varsayılan `180`). |

Firmware gönderilen eksen değerini şu formülle hesaplar:
(eğri(kafa açısı) − `AXIS_DEADZONE_DEG`) / `YAW_RANGE_DEG`. Sonuç −1 ile +1
arasında sınırlanır.

### Yukarı-aşağı hassasiyeti (pitch)

| Ayar | Varsayılan | Açıklama |
|---|---|---|
| `PITCH_RANGE_DEG` | `3000` | Tam eksen sapması için gereken baş eğme açısını derece cinsinden belirler. Değeri büyüttüğünüzde hassasiyet azalır. ETS2 yukarı-aşağı hareketi çok büyüttüğü için varsayılan değer yüksek tutulmuştur. |
| `PITCH_OFFSET_AXIS` | `-0.05` | Düz bakarken gönderilen eksen değerini −1 ile +1 arasında belirler. Bu ayar sayesinde düz bakış, oyunun kendi sıfır noktası yerine istediğiniz görüşü verir. Negatif değerler görüşü yukarı kaldırır. |
| `ADJUST_VIEW_PER_DEG` | `0.005` | Ayar butonu basılıyken her derecelik baş eğmenin eksen değerini ne kadar değiştireceğini belirler. |
| `ADJUST_SENS_ROLL_DEG` | `20` | Ayar butonu basılıyken yukarı-aşağı hassasiyetini iki katına çıkaran ya da yarıya indiren baş yatırma açısını belirler. |

`PITCH_RANGE_DEG` ve `PITCH_OFFSET_AXIS` yalnızca varsayılan değerlerdir. Her iki
değer de cihaz üzerinde ayar butonuyla değiştirilir ve flash bellekte saklanır.
Bu nedenle `config.h` dosyasında yaptığınız değişiklik, cihazı varsayılan
değerlere döndürene kadar etkili olmaz. Varsayılan değerlere dönmek için ortalama
butonunu 3 saniye basılı tutabilir ya da seri port `r` komutunu
kullanabilirsiniz.

Firmware yukarı-aşağı eksen değerini şu formülle hesaplar:
`PITCH_OFFSET_AXIS` + (kafa açısı − `PITCH_DEADZONE_DEG`) / `PITCH_RANGE_DEG`.

### Ölü bölgeler

| Ayar | Varsayılan | Açıklama |
|---|---|---|
| `PITCH_DEADZONE_DEG` | `8` | Merkezin her iki yanında bu açının içinde kalan baş eğmeleri yok sayılır. Böylece düz bakış görüşü küçük hareketlerde sabit kalır. Kafa bu sınırı geçtiğinde görüş sıfırdan başlayarak yumuşakça hareket eder ve sıçrama yapmaz. |
| `AXIS_DEADZONE_DEG` | `0.8` | Sağ-sol ve yatırma eksenleri için aynı işlevi görür. Merkezdeki küçük titremelerin eksen değerini değiştirmesini engeller. |

### Koltuk telafisi (otomatik ortalama)

Dönen bir koltukta oturduğunuzda, pedala basarken ya da vites değiştirirken
koltuk gövdenizle birlikte döner. Sensör bu hareketi doğru olarak bir baş dönüşü
şeklinde algılar. Bunun sonucunda görüş zamanla bir yana kayar ve cihazı yeniden
ortalamanız gerekir. 21 dakikalık bir sürüş testinde dönen koltukta dakikada
yaklaşık 1,2 derecelik bir kayma ölçülmüştür. Bu kaymanın büyük bölümü 1 ile 3,6
derece arasındaki ani adımlar halinde oluşmuştur. Sabit bir sandalyede kayma
dakikada yaklaşık 0,4 dereceye düşmüştür. Test sırasında kullanıcı görüşü 3 ile 7
derece kaydığında elle ortalamıştır.

Koltuk telafisi, kafanız merkeze yakın ve sakin durduğunda merkezi yavaşça
baktığınız yöne doğru çeker. Yan bakışlar ve ayna kontrolleri genellikle 10 ile 90
derece arasında olduğu için çalışma penceresinin dışında kalır ve düzeltmeden
etkilenmez. Kayıtlı sürüş verisi üzerinde yapılan simülasyonda bekleyen sapmanın
medyanı 3,3 dereceden 0,6 dereceye inmiştir. En kötü yüzde onluk dilimde ise sapma
5,4 dereceden 1,8 dereceye düşmüştür.

| Ayar | Varsayılan | Açıklama |
|---|---|---|
| `AUTOCENTER_ENABLE` | `1` | Koltuk telafisini açar. `0` değeri özelliği kapatır. Seri port `a` komutu özelliği cihaz çalışırken açıp kapatır. |
| `AUTOCENTER_WINDOW_DEG` | `8` | Telafinin yalnızca kafa merkezin her iki yanında bu açının içindeyken çalışmasını sağlar. Bu değerin en kısa yan bakışlarınızdan küçük olması gerekir. |
| `AUTOCENTER_TAU` | `15` | Telafinin hızını saniye cinsinden bir zaman sabitiyle belirler. Değeri küçülttüğünüzde telafi güçlenir; ancak pencere içinde uzun süre tutulan bir bakış da merkeze daha hızlı kayar. 10 değeri daha güçlü, 30 değeri daha yumuşak bir telafi sağlar. |
| `AUTOCENTER_MAX_DPS` | `5` | Kafanın sakin sayılması için dönüş hızının kalması gereken üst sınırı derece/saniye cinsinden belirler. |
| `AUTOCENTER_CALM_MS` | `1000` | Telafinin başlaması için kafanın en az ne kadar süre sakin kalması gerektiğini milisaniye cinsinden belirler. |

Bu özelliğin bir bedeli vardır. Pencerenin içinde kalan bir noktaya uzun süre
bakarsanız görüş yavaşça o noktaya doğru kayar. Örneğin 5 derecelik bir bakışı
10 saniye tutarsanız görüş yaklaşık 2,4 derece kayar. Görüş, başınızı merkeze
döndürdüğünüzde kendiliğinden eski yerine gelir. Bu davranış sizi rahatsız
ederse `AUTOCENTER_TAU` değerini 20 ile 30 arasına çıkarabilir ya da pencereyi
daraltabilirsiniz.

### Ortalama

| Ayar | Varsayılan | Açıklama |
|---|---|---|
| `RECENTER_SETTLE_MS` | `300` | Merkezin, ortalama butonu bırakıldıktan kaç milisaniye sonra alınacağını belirler. Kafadaki bir butona basmak kafayı yaklaşık 2 derece döndürdüğü için basma anındaki yönelim kullanılmaz. |
| `BOOT_CENTER_MS` | `3000` | Cihaz açıldıktan sonra ilk otomatik ortalamanın kaç milisaniye sonra yapılacağını belirler. |
| `RESET_HOLD_MS` | `3000` | Yukarı-aşağı görüşü ve hassasiyeti varsayılana döndürmek için ortalama butonunun ne kadar süre basılı tutulması gerektiğini belirler. |

### Yumuşatma (One Euro filtresi)

| Ayar | Varsayılan | Açıklama |
|---|---|---|
| `SMOOTH_MIN_CUTOFF` | `0.6` | Kafa hareketsizken kullanılan kesim frekansını hertz cinsinden belirler. Değeri küçülttüğünüzde görüş dururken daha sakin olur, ancak gecikme biraz artar. |
| `SMOOTH_BETA` | `0.04` | Kesim frekansının hareket hızıyla ne kadar arttığını belirler. Değeri büyüttüğünüzde hızlı dönüşlerdeki gecikme azalır. |
| `SMOOTH_D_CUTOFF` | `1.0` | Hız tahmininin kendi yumuşatma miktarını belirler. Bu değeri değiştirmeniz nadiren gerekir. |

### Yönler ve yatırma

| Ayar | Varsayılan | Açıklama |
|---|---|---|
| `YAW_INVERT`, `PITCH_INVERT`, `ROLL_INVERT` | `1`, `0`, `0` | Oyunda bir bakış yönü ters çalışıyorsa ilgili ekseni tersine çevirir. |
| `SEND_ROLL` | `0` | `1` değeri, kafa yatırma hareketini RZ ekseni üzerinden gönderir. Bu ayar cihazın HID tanımını değiştirir. Windows cihazı yeni bir kumanda olarak görür ve oyundaki eksen atamalarını yeniden yapmanız gerekir. |
| `ROLL_RANGE_DEG` | `45` | Tam yatırma sapması için gereken kafa yatırma açısını belirler. |

### Donanım ayarları

| Ayar | Açıklama |
|---|---|
| `I2C_SDA`, `I2C_SCL`, `*_BTN_PIN`, `STATUS_LED_PIN` | Sensör, buton ve LED pinlerini belirler. Varsayılan atamalar [Bağlantı şeması](#bağlantı-şeması) bölümünde listelenmiştir. |
| `DEVICE_NAME`, `MANUFACTURER_NAME` | Cihazın Bluetooth ayarlarında görünen adını belirler. |
| `IMU_MAP_X`, `IMU_MAP_Y`, `IMU_MAP_Z` | Sensör eksenlerini kartın kutuya yerleştirilme yönünden kafa eksenine döndürür. `+1`, `+2` ve `+3` değerleri sırasıyla +X, +Y ve +Z eksenlerini, negatif değerler ise ters yönleri ifade eder. Harita gerçek bir döndürme olmalıdır; iki ekseni yer değiştirdiğinizde birinin işaretini de çevirmeniz gerekir. |
| `HEAD_RIGHT_AXIS` | Takan kişinin sağını gösteren sensör eksenini belirler. Firmware ortalama sırasında "ileri" yönünü bu eksenden hesaplar. |

### Gelişmiş ayarlar

| Ayar | Varsayılan | Açıklama |
|---|---|---|
| `UPDATE_RATE` | `100` | Sensör füzyonunun saniyedeki çalışma sayısını belirler. |
| `REPORT_RATE` | `50` | Bluetooth üzerinden saniyede kaç rapor gönderileceğini belirler. Bu değer füzyon hızının altında tutulur, çünkü daha sık gönderilen raporlar Bluetooth kuyruğunu doldurabilir ve görüşün gecikmesine yol açabilir. Takılma görürseniz değeri 30'a düşürebilirsiniz. |
| `MADGWICK_BETA` | `0.1` | İvmeölçerin pitch ve roll açılarını ne kadar güçlü düzelttiğini belirler. |
| `GYRO_*` | | Açılıştaki jiroskop kalibrasyonunu ve çalışma sırasındaki sapma (bias) takibini yönetir. Ayrıntılar `config.h` dosyasındaki açıklamalarda yer alır. |
| `USE_MAG` | `0` | Manyetometre ile yön düzeltmesini açar. Bu özellik bilerek kapalı tutulmaktadır, çünkü kulaklık hoparlörlerindeki mıknatıslar ve masa başındaki elektronik cihazlar manyetik alanı görüşü sürükleyecek kadar bozmuştur. Yavaş sağ-sol kaymasını bunun yerine koltuk telafisi ve ortalama butonu düzeltir. |
| `DEBUG_SERIAL` | `1` | Sağ-sol, yukarı-aşağı ve yatırma açılarını seri porta saniyede 10 kez yazar. |

## Windows uygulaması

Lookie uygulaması canlı kafa açılarını gösterir ve ayarları, firmware'i yeniden
yüklemeden, cihaz çalışırken değiştirmenizi sağlar. Uygulama cihazla oyunun
kullandığı Bluetooth bağlantısı üzerinden konuşur; bu nedenle ayrıca bir
eşleştirme yapmanız gerekmez.

![Lookie uygulaması](https://raw.githubusercontent.com/hasanberkm/LookieApp/main/assets/app.png)

### Uygulamayı çalıştırma

1. Cihazı Windows Bluetooth ayarlarından eşleştirin (bkz. [İlk açılış](#ilk-açılış)).
2. `Lookie.exe` dosyasını çalıştırın. Uygulama eşleştirilmiş cihazı kendisi
   bulur ve başlık alanında **Bağlı** yazar.
3. Bir kaydırıcıyı hareket ettirin. Cihaz yeni değeri anında uygular; böylece
   değişikliği oyunda hemen deneyebilirsiniz.
4. Ayarları cihazın flash belleğine yazmak için **Kaydet** düğmesine basın.
   Kaydedilmemiş değişiklikler cihaz yeniden başlatıldığında kaybolur. **Geri
   al** kayıtlı ayarları yeniden yükler, **Varsayılanlar** ise `config.h`
   dosyasındaki değerleri yükler.

Pencerenin sol tarafı canlı görünümü gösterir: gri ibre kafanın yönünü, turkuaz
ibre oyuna gönderilen bakışı gösterir; alttaki değerler ise bütün açıları ve
koltuk telafisinin o anki düzeltmesini listeler. **Ortala** ve **Gyro
kalibrasyonu** düğmeleri, ortalama butonuyla ve seri port `g` komutuyla aynı
işi yapar.

Uygulama Türkçe ve İngilizce destekler; Windows'un dilini ve açık ya da koyu
temasını izler.

### Exe dosyasını oluşturma

Uygulamanın kendi reposu var:
[LookieApp](https://github.com/hasanberkm/LookieApp). Kaynak koddan
çalıştırma, `Lookie.exe` oluşturma ve güncelleme yayınlama orada anlatılır.

## Oyunda kurulum

### Windows

1. Cihazı Windows Bluetooth ayarlarından eşleştirin.
2. `joy.cpl` (Oyun Kumandaları) penceresini açın ve eksenlerin hareket ettiğini
   kontrol edin.
3. Bu pencerede **"Kalibre et"** işlemini çalıştırmayın. Windows dar bir aralık
   kaydederse eksen en küçük harekette bile uç değere ulaşır.

### Euro Truck Simulator 2 ve American Truck Simulator

ETS2 ve ATS'deki joystick "Look" eksenleri kameranın açısını değil, dönüş hızını
kontrol eder. Bu nedenle kafanız birkaç derece dönük kaldığında kamera durmadan
dönmeye devam eder. [`tools/ets2-headtracking.ps1`](https://github.com/hasanberkm/LookieApp/blob/main/tools/ets2-headtracking.ps1)
betiği cihazı oyunun TrackIR girişine bağlar. Bu giriş mutlak açı beklediği için
kamera kafanızı bire bir takip eder.

1. Oyunda Options → Controls bölümünü açın. "Look left/right" komutunu cihazın
   **RX** eksenine, "Look up/down" komutunu **RY** eksenine atayın. Betik cihazı
   bu atamalardan bulur.
2. Oyunu kapatın. Oyun açıkken yapılan değişiklikleri çıkışta kendi
   ayarlarıyla ezer.
3. LookieApp klasöründe (`Desktop/`) aşağıdaki komutu çalıştırın:

   ```bash
   powershell -ExecutionPolicy Bypass -File tools\ets2-headtracking.ps1
   ```

4. Oyunu açın. Kamera artık kafanızı sağ-sol eğrisine göre takip eder: küçük baş
   dönüşleri bire bir aktarılır, büyük dönüşler ise kamyonun arkasını
   görebilmeniz için büyütülür. "Look" atamaları Controls bölümünde görünmeye
   devam eder, ancak kamerayı artık döndürmez.

Betiğin kullanımıyla ilgili notlar:

- Bir yön ters çalışıyorsa betiği `-InvertYaw` ya da `-InvertPitch`
  parametresiyle yeniden çalıştırın.
- Betiği önceki bir firmware sürümüyle (90 derece kullanan) çalıştırdıysanız
  firmware'i güncelledikten sonra betiği yeniden çalıştırın. Aksi halde bütün
  bakışlar yarı büyüklükte kalır.
- `YAW_RANGE_DEG` değerini değiştirdiyseniz aynı değeri betiğe `-YawRangeDeg`
  parametresiyle verin.
- `-PitchRangeDeg` parametresini değiştirmeyin; yukarı-aşağı hassasiyeti cihaz
  üzerinden ayarlanır.
- American Truck Simulator için betiğe `-Ats` parametresini ekleyin.
- Controls ayarlarını varsayılana döndürürseniz betiği yeniden çalıştırmanız
  gerekir.
- Değişikliği geri almak için profil klasöründeki `controls.sii.bak_headtracker`
  dosyasını `controls.sii` dosyasının üzerine kopyalayın.
- Cihazın bağlantısı koptuğunda (yükleme, pil bitmesi ya da yeniden başlatma
  nedeniyle) ETS2 oyunu duraklatır. Bu durumda `Esc` tuşuyla oyuna devam edin ve
  ortalama butonuna basın.

### Diğer oyunlar

Oyunun kontrol ayarlarında bakış eksenlerini cihazın RX (sağ-sol) ve RY
(yukarı-aşağı) eksenlerine atayın. Altı serbestlik dereceli (6DOF) tam bir kurulum
istiyorsanız opentrack yazılımını alternatif olarak değerlendirebilirsiniz.

## Seri port komutları

Seri port 115200 baud hızında çalışır ve geliştirme ile hata ayıklama amacıyla
sunulmaktadır. Normal kullanımda seri porta ihtiyaç duyulmaz.

| Tuş | İşlev |
|---|---|
| `c` | Cihazı ortalar. |
| `r` | Yukarı-aşağı görüşü ve hassasiyeti varsayılan değerlere döndürür. |
| `g` | Jiroskop kalibrasyonunu yapar ve sonucu kaydeder. Cihazın bu sırada 2 saniye hareketsiz kalması gerekir. |
| `m` | Manyetometre etkinse manyetometre kalibrasyonunu başlatır. Cihazın 20 saniye boyunca her yöne döndürülmesi gerekir. |
| `x` | Bütün kalibrasyon kayıtlarını siler. |
| `s` | Bluetooth bağlantısının durumunu gösterir. |
| `a` | Koltuk telafisini açar ya da kapatır. Değişiklik, ayarları uygulamada kaydedene kadar flash belleğe yazılmaz. |
| `d` | Ham sensör akışını (jiroskop, ivmeölçer ve manyetometre) saniyede 50 kez yazar. |

## Sorun giderme

| Belirti | Olası neden ve çözüm |
|---|---|
| Görüş zamanla bir yana kayıyor. | En olası neden, altınızda dönen koltuktur. Koltuk telafisinin açık olduğunu (`AUTOCENTER_ENABLE 1`) kontrol edin. Daha güçlü bir telafi için `AUTOCENTER_TAU` değerini düşürün. Koltuğunuzun dönme kilidi varsa onu kullanmak da kaymayı azaltır. |
| Yukarı-aşağı ekseni en küçük baş çevirmede uç değere sıçrıyor. | Kart, `IMU_MAP_*` ayarlarının beklediğinden farklı bir yönde monte edilmiştir ve sağ-sol hareketi yukarı-aşağı formülüne düşmektedir. `DEBUG_SERIAL 1` ayarıyla seri porttaki `G:` değerlerini izleyin ve her gerçek harekette hangi ham gyro ekseninin değiştiğini belirleyin. Ardından `IMU_MAP_X/Y/Z` ayarlarını düzeltin. İki ekseni yer değiştirirken birinin işaretini de çevirmeniz gerekir (örneğin `1, -3, 2`). Yalnızca yer değiştirmek (`1, 3, 2`) bir ayna görüntüsü oluşturur ve yukarı-aşağı eksenini bozar. Bu ayar yeniden kalibrasyon gerektirmez. |
| Başı eğmek yatırma hareketi olarak algılanıyor. | `HEAD_RIGHT_AXIS` ayarı yanlış eksene işaret etmektedir. |
| Oyunda bir bakış yönü ters çalışıyor. | `YAW_INVERT`, `PITCH_INVERT` ya da `ROLL_INVERT` ayarını değiştirin. ETS2 betiğini kullanıyorsanız betiği `-InvertYaw` ya da `-InvertPitch` parametresiyle yeniden çalıştırın. |
| Seri porttaki açılar doğru olduğu halde bir eksen uç değere vuruyor. | Windows'ta eski ve dar aralıklı bir eksen kalibrasyonu kayıtlıdır. `joy.cpl` penceresinde cihazın Özellikler → Ayarlar sekmesini açın ve "Varsayılana sıfırla" düğmesine basın. Kalibrasyon `HKCU\System\CurrentControlSet\Control\MediaProperties\PrivateProperties\DirectInput\VID_E502&PID_BBAB\Calibration` anahtarında saklanır. [`tools/joy-calibration-backup.reg`](https://github.com/hasanberkm/LookieApp/blob/main/tools/joy-calibration-backup.reg) dosyası, geliştiricinin önceki kaydının başvuru amaçlı bir yedeğidir. |
| Görüş açılıştan hemen sonra sürekli kayıyor. | Cihaz hareket halindeyken açılmış ve jiroskop kalibrasyonu yanlış yapılmıştır. Cihazı sabit dururken yeniden açın ya da cihaz masadayken bir kez seri port `g` komutuyla kalibrasyon kaydedin. |

## Proje yapısı

| Dosya | İçerik |
|---|---|
| [`firmware.ino`](firmware/firmware.ino) | Arduino giriş noktasıdır ve yalnızca `tracker` nesnesini çağırır. |
| [`HeadTracker.cpp`](firmware/HeadTracker.cpp) | Sabit hızlı ana döngüyü, ortalamayı, koltuk telafisini, butonları ve seri port menüsünü içerir. |
| [`IMU.cpp`](firmware/IMU.cpp) | MPU6050 ve manyetometre okumasını, I2C bypass ayarını, Madgwick 6DOF filtresini ve gyro sapma takibini içerir. |
| [`Calibration.cpp`](firmware/Calibration.cpp) | Gyro sapmasını, manyetometre kalibrasyonunu ve yukarı-aşağı görüş ayarlarını flash bellekte saklar. |
| [`BleGamepadManager.cpp`](firmware/BleGamepadManager.cpp) | Açıları eksen değerlerine dönüştürür ve Bluetooth raporlarını gönderir. |
| [`Settings.cpp`](firmware/Settings.cpp) | Cihaz çalışırken değiştirilebilen ayarları tutar ve flash bellekte saklar. |
| [`AppLink.cpp`](firmware/AppLink.cpp) | Windows uygulamasının kullandığı Bluetooth servisini sağlar. |
| [`config.h`](firmware/config.h) | Projenin bütün ayarlarını ve çalışırken değiştirilebilen ayarların varsayılan değerlerini içerir. |
| [LookieApp](https://github.com/hasanberkm/LookieApp) | Windows uygulaması (Python) kendi reposundadır; ETS2/ATS betiği ve bir Windows eksen kalibrasyonu kaydının yedeği de oradadır (`tools/`). |
| [`firmware/enclosure/`](firmware/enclosure/) | 3D yazıcıda basılabilen kutunun OpenSCAD kaynağını ve STL dosyalarını içerir. |
| [`firmware/assets/`](firmware/assets/) | Logoyu ve bağlantı şemasını içerir. |

Kaynak koddaki açıklamalar Türkçe yazılmıştır.

## Lisans

Bu proje **GNU General Public License v3.0** ile lisanslanmıştır. Lisansın tam
metni [`LICENSE`](LICENSE) dosyasında yer alır.

Projeyi kullanabilir, değiştirebilir ve yeniden dağıtabilirsiniz. Projeyi ya da
değiştirilmiş bir sürümünü dağıtırsanız kaynak kodunu da aynı lisansla
yayınlamanız gerekir.

`IMU.cpp` dosyasındaki Madgwick filtresi, yine GNU GPL lisansıyla dağıtılan
Arduino MadgwickAHRS kütüphanesinden (© S.O.H. Madgwick) uyarlanmıştır.
