#pragma once

// ===========================================================================
// Lookie ayarları
// Kart:  ESP32-C3 Mini / SuperMini  +  GY-87 10DOF
//        (MPU6050 + QMC5883L/QMC5883P/HMC5883L + BMP180)
// Çıkış: BLE gamepad (PC'ye Bluetooth joystick olarak görünür)
//
// Dosya üç bölümden oluşur:
//   1. KULLANICI AYARLARI  - hassasiyet, ölü bölge, koltuk telafisi, yönler.
//                            Çoğu kişinin değiştireceği her şey burada.
//   2. DONANIM             - pinler, sensör montaj yönü, BLE adı.
//   3. GELİŞMİŞ            - füzyon, gyro bias takibi, manyetometre, debug.
// Her ayarın ayrıntılı açıklaması README.md / README.tr.md'de.
// ===========================================================================


// ===========================================================================
// 1. KULLANICI AYARLARI
// ===========================================================================
// Bu bölümdeki ayarların çoğu (YAW_RANGE_DEG, *_INVERT, SEND_ROLL,
// ROLL_RANGE_DEG ve ADJUST_* dışında) yalnızca VARSAYILAN değerdir: Windows
// uygulamasından ya da seri porttan değiştirilip cihazın flash'ına
// kaydedilebilir (bkz. Settings.cpp). Buradaki değişiklik, uygulamada
// "Varsayılanlar" ile sıfırlanana kadar kayıtlı değerin yerini almaz.

// ---- Sağ-sol hassasiyeti (yaw) --------------------------------------------
// Baş açısı önce aşağıdaki eğriden geçip oyundaki bakış açısına çevrilir:
//   - merkezin ±YAW_LINEAR_DEG içinde bire bir (yol ve aynalar),
//   - sonraki YAW_BLEND_DEG boyunca hassasiyet yumuşakça artar,
//   - daha ötesinde her derece baş dönüşü YAW_FAR_GAIN derece bakış verir.
// Böylece göz ekrandayken yan cama ve kamyonun arkasına bakılabilir.
// Varsayılanlarla: 15° baş = 15° bakış, 30° ≈ 68°, 40° ≈ 128°, 45° ≈ 158°;
// ~49°'de 180°'ye (YAW_RANGE_DEG) ulaşır.
// Eğriyi kapatmak için YAW_FAR_GAIN 1.0 yap.
#define YAW_LINEAR_DEG    15.0f
#define YAW_BLEND_DEG     15.0f
#define YAW_FAR_GAIN      6.0f
// Eksenin tam sapmaya ulaştığı OYUNDAKİ bakış açısı (derece). ETS2/ATS
// betiği (tools/ets2-headtracking.ps1) kullanılıyorsa betiğe aynı değer
// -YawRangeDeg ile verilmeli (betiğin varsayılanı da 180); yoksa bakış
// açısı kayar. 180 ile opentrack de açıyı bire bir alır.
#define YAW_RANGE_DEG     180.0f

// ---- Yukarı-aşağı hassasiyeti (pitch) -------------------------------------
// PITCH_RANGE_DEG ve PITCH_OFFSET_AXIS yalnızca VARSAYILAN değerlerdir: ikisi
// de cihaz üzerinde ayar butonuyla ayarlanıp flash'ta saklanır. Buradaki
// değişiklik, varsayılana dönülene kadar (recenter butonunu 3 sn basılı tut
// ya da seri 'r') etkisizdir.
// PITCH_RANGE_DEG: tam eksen için gereken kafa açısı (derece). Büyük değer =
// daha az hassas. ETS2 yukarı-aşağıyı çok büyütüyor: 60'ta ~10°'de uca
// dayanıyordu, 300/600/900 hâlâ fazla oynaktı.
#define PITCH_RANGE_DEG   3000.0f
// Düz bakarken gönderilen yukarı-aşağı eksen değeri (-1..1). Oyunun kendi
// sıfırı yerine istediğin görüşü verir (ETS2'de sıfır direksiyonun
// altında). NEGATİF değer görüşü yukarı kaldırır; -0.167 tavandı.
#define PITCH_OFFSET_AXIS (-0.05f)

// ---- Ölü bölgeler -----------------------------------------------------------
// Merkezden bu kadar derece içindeki baş eğmeleri yok sayılır (düz bakış
// sabit kalır); dışında görüş sıfırdan yumuşakça devam eder, sıçramaz.
#define PITCH_DEADZONE_DEG 8.0f
// Sağ-sol ve yatırma (roll) için aynısı: merkezde küçük titremeyi sıfırda
// tutar, eşik aşılınca eksen sıfırdan devam eder.
#define AXIS_DEADZONE_DEG  0.8f

// ---- Koltuk telafisi (otomatik ortalama) ---------------------------------
// Dönen koltuk pedala basarken / vites değiştirirken gövdeyle birlikte
// döner; sensör bunu doğru olarak "kafa döndü" diye okur ve görüş zamanla
// bir yana kayar (ölçülen: dönen koltukta dakikada ~1,2°, sabit sandalyede
// ~0,4°; elle ortalama 3-7°'de yapılıyordu).
// Kafa merkezin ±AUTOCENTER_WINDOW_DEG içinde ve sakinken (gyro
// AUTOCENTER_MAX_DPS altında, en az AUTOCENTER_CALM_MS boyunca), merkez
// AUTOCENTER_TAU saniyelik zaman sabitiyle kafanın baktığı yöne çekilir.
// Yan bakışlar ve aynalar (10-90°) pencerenin dışında kalır, etkilenmez.
// Bedeli: pencerenin İÇİNDE uzun süre tutulan bir bakış yavaşça merkeze
// kayar (5°'de 10 sn tutunca ~2,4°) ve sonra kendiliğinden geri döner.
// Kayıtlı 21 dakikalık sürüşte simülasyon: bekleyen sapma medyan 3,3° /
// en kötü %10'da 5,4° iken, tau 15 ile 0,6° / 1,8°. Tau 10 biraz daha iyi
// ama tutulan bakışları daha hızlı yer; tau 30'da en kötü %10 2,3°. Pencere
// 6 ile 12° arasında sonucu neredeyse değiştirmedi.
#define AUTOCENTER_ENABLE      1       // 0 = kapalı (seri 'a' ile canlı aç/kapat)
#define AUTOCENTER_WINDOW_DEG  8.0f    // bu açının içindeyken çalışır
#define AUTOCENTER_TAU         15.0f   // s; küçük = daha hızlı telafi
#define AUTOCENTER_MAX_DPS     5.0f    // derece/s; bunun altı "sakin" sayılır
#define AUTOCENTER_CALM_MS     1000    // sakinliğin süreceği en kısa süre

// ---- Elle ortalama ----------------------------------------------------------
// Recenter butonu kafanın üstünde: merkez, buton BIRAKILDIKTAN bu kadar
// sonra, el çekilip kafa durulunca alınır (basma anında alınınca her
// seferinde ~2° kayıktı).
#define RECENTER_SETTLE_MS 300
// Açılıştan bu kadar sonra otomatik ilk ortalama yapılır (filtre otursun).
#define BOOT_CENTER_MS     3000

// ---- Yumuşatma (One Euro filtresi) -----------------------------------------
// Kesim frekansı (Hz) = SMOOTH_MIN_CUTOFF + SMOOTH_BETA * hız (derece/s).
// Küçük MIN_CUTOFF = kafa sabitken daha sakin (takılıyken ham pitch ±1,3°
// titriyordu); büyük BETA = hızlı dönüşlerde daha az gecikme.
#define SMOOTH_MIN_CUTOFF 0.6f
#define SMOOTH_BETA       0.04f
#define SMOOTH_D_CUTOFF   1.0f

// ---- Yönler ve yatırma -------------------------------------------------------
// Oyunda bir bakış yönü ters gidiyorsa ilgili eksenin işaretini çevir.
#define YAW_INVERT        1     // dünya yaw'ı: + = sağa dönüş; ETS2 tersini istiyor
#define PITCH_INVERT      0
#define ROLL_INVERT       0
// Yatırmayı (roll) da gamepad'e gönder (bazı simülatörler kafa yatırmada
// kullanır) ve tam sapma açısı.
#define SEND_ROLL         0
#define ROLL_RANGE_DEG    45.0f

// ---- Ayar butonu ------------------------------------------------------------
// Ayar butonunu kafa düzken BASILI TUT, sonra:
//   - başı yukarı/aşağı eğ  -> düz bakıştaki görüşü yukarı/aşağı kaydırır
//                              (oyunda canlı görünür),
//   - başı sağ/sol omza yatır -> yukarı-aşağı hassasiyetini artırır/azaltır
//                              (her ADJUST_SENS_ROLL_DEG yatırmada 2 kat;
//                              etkisi bıraktıktan sonra görülür).
// Bırakınca ikisi flash'a kaydedilir. Basılıyken yukarı-aşağı ekseni sadece
// ayarlanan görüşü gösterir. Recenter'ı 3 sn basılı tutmak ikisini de
// varsayılana döndürür.
#define ADJUST_VIEW_PER_DEG  0.005f  // basılıyken her derece eğmede eksen değişimi
#define ADJUST_SENS_ROLL_DEG 20.0f   // hassasiyeti 2 katına çıkaran yatırma açısı
#define RESET_HOLD_MS        3000    // recenter'ı bu kadar basılı tut = varsayılanlar


// ===========================================================================
// 2. DONANIM
// ===========================================================================

// ---- I2C ------------------------------------------------------------------
// GPIO8/9'dan taşındı: GPIO8 çoğu ESP32-C3 SuperMini kartında dahili LED.
// GPIO2 bir boot strapping pini, ama GY-87'nin I2C pull-up'ları açılışta onu
// HIGH tuttuğu için burada güvenli.
#define I2C_SDA        2
#define I2C_SCL        3
#define I2C_FREQ       400000UL     // 400 kHz fast mode

// ---- Butonlar ----------------------------------------------------------------
// GND'ye bağlanan basit momentary butonlar; dahili pull-up kodda açılır,
// harici direnç gerekmez. "4 pinli" buton "2 pinli" ile elektriksel olarak
// aynıdır (fazladan iki bacak zaten köprülü). Pini -1 yapmak o butonu
// devre dışı bırakır.
#define RECENTER_BTN_PIN  5     // ortalama (seri 'c' yerine)
#define ADJUST_BTN_PIN    6     // görüş/hassasiyet ayarı (basılı tut)
// Mag kalibrasyonu için pin kalmadı: bir kez seri 'm' ile yapılır, sonuç
// flash'ta kalır.
#define MAG_CAL_BTN_PIN   -1    // 20 sn mag kalibrasyonu başlatır (seri 'm' yerine)

// ---- Durum LED'i -------------------------------------------------------------
// Kart üstü LED (SuperMini: GPIO8, LOW'da yanar). Ayar modunda yanar,
// kayıt/sıfırlamadan sonra yanıp söner. -1 = kapalı.
#define STATUS_LED_PIN        8
#define STATUS_LED_ACTIVE_LOW 1

// ---- Pil ---------------------------------------------------------------------
// Pil gerilimi bir direnç bölücüyle ölçülür: BAT+ -- R1 -- ADC pini -- R2 -- GND
// (ör. R1 = R2 = 100k; bölücü ~21 µA çeker). ESP32-C3'te yalnızca ADC1
// pinleri (GPIO0-4) BLE açıkken güvenilir okunur; GPIO2/3 I2C'de, bu yüzden
// GPIO4 (ya da 0/1) önerilir. Pinler -1 iken uygulamada pil yüzdesi
// "bilinmiyor" görünür, gerisi çalışır.
#define BATTERY_ADC_PIN        -1      // ör. 4
#define BATTERY_DIVIDER_RATIO  2.0f    // (R1 + R2) / R2
// Multimetreyle ölçülen gerçek gerilim / uygulamadaki gerilim (ADC sapması).
#define BATTERY_CAL_FACTOR     1.0f
// Şarj çipinin pil "dolu" gerilimi (TP4056: 4,2 V). CHRG pini yokken şarj
// durumu USB bağlıyken gerilimin buna göre konumundan tahmin edilir.
#define BATTERY_FULL_MV        4150
// TP4056 CHRG çıkışı (açık kollektör, şarjda LOW; dahili pull-up açılır).
// Bağlanırsa şarj durumu doğrudan buradan okunur. -1 = yok.
#define CHARGE_STAT_PIN        -1
// USB 5 V'unu (VBUS) bölücüyle okuyan dijital pin; şarj adaptörünü de
// algılar. -1 = dahili USB'den yazılımla algıla (yalnızca bilgisayar).
#define USB_SENSE_PIN          -1
#define BATTERY_SAMPLE_MS      1000    // ölçüm aralığı

// ---- BLE ---------------------------------------------------------------------
// Windows Bluetooth listesinde görünen ad.
#define DEVICE_NAME        "Lookie"
#define MANUFACTURER_NAME  "HBM"

// ---- Sensör montaj yönü -------------------------------------------------------
// Kalibre edilmiş ivme, gyro VE mag okumalarını, çipin kutuya fiziksel
// olarak nasıl yerleştirildiğinden yaw/pitch/roll hesabının beklediği
// "kafa" eksenine döndürür. Gyro bias ve mag kalibrasyonundan ('g'/'m')
// bağımsızdır; bunu değiştirmek onları yeniden yapmayı gerektirmez.
// Kodlama: +1..+3 = +X/+Y/+Z, -1..-3 = -X/-Y/-Z (çıkış ekseni <- kaynak).
// (1,2,3) = döndürme yok, çip "varsayılan" yönde.
//
// Belirti: en ufak baş çevirmede pitch uca sıçrıyorsa, çipin Z'si değil
// X/Y ekseni "yukarı" bakıyordur: yaw formülü (atan2) tam turu kaldırır ama
// pitch formülü (asin) ±90°'ye yaklaşınca patlar, o yüzden pitch'e düşen
// gerçek hareket ilk bozulan olur.
//
// Bu yapıda DEBUG_SERIAL ile (dbgGx/dbgGy/dbgGz) ölçüldü: başı eğmek çipin
// ham Z-gyro'sunu, başı çevirmek ham Y-gyro'sunu oynattı, yani çipin Y/Z
// eksenleri "düz, konnektör önde" duruşa göre yer değiştirmiş. Yalnızca
// iki ekseni değiştirmek ayna görüntüsüdür (sol el koordinat sistemi),
// döndürme değil: gyro ile ivme Madgwick içinde çelişir, en çok pitch
// bozulur. Harita her zaman gerçek bir döndürme olmalı, yani iki eksen yer
// değiştirince BİRİNİN işareti de çevrilmeli. Z = +ham Y bırakıldı
// (yerçekimi/yaw işareti korunur), eksi Y'ye verildi. Bundan sonra bir
// bakış yönü hâlâ tersse bu haritaya değil yukarıdaki *_INVERT'e dokun.
#define IMU_MAP_X   (1)
#define IMU_MAP_Y   (-3)
#define IMU_MAP_Z   (2)

// Takanın SAĞINI gösteren sensör ekseni (IMU_MAP sonrası, aynı ±1..3
// kodlaması). Ortalama bununla "ileri" yönü bulur; yaw gerçek düşey eksen
// etrafında ölçüldüğü için sensör kulaklıkta ne kadar eğik olursa olsun
// temiz kalır. Sadece pitch/roll ayrımı buna bağlıdır: başı eğmek roll
// olarak görünüyorsa bu eksen yanlıştır; pitch sadece tersse PITCH_INVERT.
// Ölçülen montaj: kart kafa bandının üstünde, çipin X oku sağa bakıyor.
#define HEAD_RIGHT_AXIS   (1)


// ===========================================================================
// 3. GELİŞMİŞ
// ===========================================================================

// Windows uygulamasına bildirilen firmware sürümü.
#define FIRMWARE_VERSION "1.2.0"
// Windows uygulamasının Bluetooth servisi (AppLink). 0 = kapalı.
#ifndef APPLINK_ENABLE
#define APPLINK_ENABLE 1
#endif

// ---- Döngü / füzyon -------------------------------------------------------------
#define UPDATE_RATE    100          // Hz; Madgwick sabit örnekleme süresi ister
#define SAMPLE_TIME    (1.0f / UPDATE_RATE)
// Filtre kazancı: ivmeölçerin pitch/roll'u ne kadar sert geri çektiği
// (büyük = hızlı düzeltme, daha çok ivme gürültüsü). 0.1, Arduino
// MadgwickAHRS kütüphanesinin sabit değeri.
#define MADGWICK_BETA  0.1f
// Açılışta (ve mag kalibrasyonundan sonra) filtre, sabit ve ortalaması
// alınmış bir örnek üzerinde bu kadar kez çalıştırılır; böylece ilk
// ortalamadan sonra ~10 sn boyunca "düz"den gerçek yöne sürünmek yerine
// doğrudan gerçek yönden başlar.
#define SETTLE_ITERATIONS 6000

// BLE HID rapor hızı. Bilerek UPDATE_RATE'ten DÜŞÜK: her füzyon adımında
// (100 Hz) bildirim göndermek Windows'un seçtiği BLE bağlantı aralığını
// aşabiliyor; raporlar yığının kuyruğunda birikiyor ve PC eski, geçmiş
// yönelimleri boşaltıyor -> oyunda görüş canlı hareket yerine eski baş
// hareketlerini tekrar oynatıyormuş gibi görünüyor. 50 Hz kafa takibi için
// akıcı ve bir BLE HID bağlantısının zamanında boşaltabileceği aralıkta.
// Hâlâ takılma/tekrar görürsen düşür (ör. 30).
#define REPORT_RATE    50           // Hz

// ---- MPU6050 ---------------------------------------------------------------
#define ACCEL_RANGE       MPU6050_RANGE_4_G
#define GYRO_RANGE        MPU6050_RANGE_500_DEG
#define FILTER_BANDWIDTH  MPU6050_BAND_21_HZ

// ---- Gyro bias ----------------------------------------------------------------
// Açılış kalibrasyonu, eksen başına varyans toplamı GYRO_STILL_VAR
// (derece/s)^2'nin altına inene kadar tekrar eder (en fazla GYRO_CAL_TRIES
// x 2 sn). Çalışırken, tüm eksenler 0,5 sn boyunca GYRO_STILL_DPS altında
// kalınca bias her adımda kalan okumaya doğru biraz kaydırılır.
//
// Yavaş bir baş dönüşü (GYRO_STILL_DPS altında) tam olarak bias gibi
// görünür; takip bu sırada ne öğrenirse görüşten silinmiş dönüştür. Bias
// gerçekte dakikalar içinde değişir (masada 35 dk: toplam 0,04 °/s), baş
// hareketi saniyeler içinde; bu yüzden takılıyken ~60 sn zaman sabitiyle
// öğrenir (GYRO_BIAS_RATE_WORN). Eski tek ~5 sn'lik hız yavaş bir dönüşün
// çoğunu saniyeler içinde yiyordu; hızlı geri dönünce görüş öbür tarafta
// kalıyordu. Hızlı oran (GYRO_BIAS_RATE, ~5 sn) baş hareketi olamayacak
// durumlar için duruyor: cihaz yerde sabitken (tüm eksenler 1 sn
// GYRO_DESK_DPS altında; takılıyken nabız/nefes buna izin vermez) ve
// açılıştan sonraki ilk GYRO_BIAS_BOOT_S saniye (takılıyken yapılmış bir
// açılış kalibrasyonunu toparlamak için).
#define GYRO_CAL_TRIES      5        // sonra seri 'g' ile kaydedilmiş bias'a düşer
#define GYRO_STILL_VAR      6.0f     // 1.5 takılıyken hiç geçmedi (nabız/nefes)
#define GYRO_STILL_DPS      3.0f
#define GYRO_DESK_DPS       0.5f
#define GYRO_BIAS_RATE      0.002f   // adım başına: 1 / (tau_s * UPDATE_RATE)
#define GYRO_BIAS_RATE_WORN 0.00017f
#define GYRO_BIAS_BOOT_S    30

// ---- Manyetometre -------------------------------------------------------------
// Mag çipi otomatik algılanır (QMC5883L @0x0D, HMC5883L @0x1E, QMC5883P
// @0x2C). USE_MAG 0 = 6DOF (sadece gyro + ivme) -> yaw zamanla yavaşça
// kayar; bunu koltuk telafisi ve recenter düzeltir.
// Bilerek kapalı: kulaklığa takılıyken hoparlör mıknatısları alanı bastırdı
// (mag kalibrasyonundan sonra bile alan şiddeti 350..1150 arası oynadı),
// masa başında da 2000..2750 arası oynayıp (kalibre ~1340) yaw'ı ~2,7 °/s
// çekti.
#define USE_MAG           0

// Mag eksenlerini MPU ivme/gyro eksenine eşleyen harita (kodlama yukarıdaki
// gibi). GY-87'de mag, MPU'ya göre döndürülmüş durumda. Bu kartta (QMC5883P)
// cihaz döndürülürken gyro + mag kaydedildi ve tüm haritalar
// dm/dt = -w x m'ye göre puanlandı: eski (2, 1, -3) 1,68 aldı (rastgeleden
// kötü: mag gyro ile kavga edip baş dönüşünden sonra görüşü geri
// çekiyordu); bu harita 0,52 aldı ve alanı kuzey yarımkürede olması
// gerektiği gibi AŞAĞI gösteriyor. Değiştirmek mag kalibrasyonunu geçersiz
// kılar: seri 'm' ile yeniden yap.
#define MAG_MAP_X   (-2)    //  mag X  <-  -ham Y
#define MAG_MAP_Y   (-1)    //  mag Y  <-  -ham X
#define MAG_MAP_Z   (-3)    //  mag Z  <-  -ham Z

// Mag sadece yavaş yaw kaymasını düzeltir: yönelim gyro + ivmeden gelir,
// yön mag'e bu zaman sabitiyle (s) çekilir; yalnızca kafa MAG_GATE_DPS'den
// yavaş dönerken ve alan şiddeti ortalamasının MAG_GATE_NORM içindeyken
// (yakındaki mıknatıs/metali atlar). Birkaç saniye tutulan bir baş dönüşü
// (ayna kontrolü) bu yüzden yerinde kalır.
#define MAG_YAW_TAU       20.0f
#define MAG_GATE_DPS      10.0f
#define MAG_GATE_NORM     0.3f

// ---- Debug -------------------------------------------------------------------
// 1 = ayar/kalibrasyon için seri porta 10 Hz yaw/pitch/roll (+ ham mag)
// yazar. Normal kullanımda 0 bırakılabilir; eksenler ve kalibrasyon
// oturduktan sonra gerekmez.
#define DEBUG_SERIAL      1
