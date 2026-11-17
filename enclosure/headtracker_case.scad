// =====================================================================
//  HeadTracker kutusu  (ESP32-C3 SuperMini + GY-87 + LiPo + XL6009)
//  Parametrik OpenSCAD kaynağı.  Birim: mm.
//
//  part = "box" | "lid" | "caps" | "assembly"
//
//  Koordinat sistemi (README.md'de de kullanılır):
//    +X = takanın SAĞI, +Y = ÖN (bakış yönü), +Z = YUKARI.
//    Kutu tabanı kafaya / şapkaya oturur, kapak yukarı bakar.
//    "İç koordinatlar" iç arka-sol taban köşesinden başlar.
//
//  Yerleşimin üstten görünüşü (kapak yok, ön çizimin üstünde):
//
//        ÖN (+Y)               [</>] ESP USB-C
//     +-----------+--[A]--o--o--[R]--+--====--+
//     |  GY-87    | btn  vid vid btn | ESP32  |
//     |  (X->,Y^) +------------------+  C3    |
//     +-----------+                  +--------+
//     |           |                  | kap |SW=  -> sürgülü anahtar (sağ duvar)
//     |  XL6009   |     LiPo         +--------+
//     |           |    51x34         | TP4056 |
//     |           |                  |        |
//     +-----------+-o--------------o-+--====--+
//        ARKA (-Y)   vid          vid  [pil] TP4056 USB-C
// =====================================================================

/* [Çıktı] */
part = "assembly";        // [box, lid, caps, assembly]
asm_lid_lift = 22;        // montaj görünümü: kapağın kutunun ne kadar üstünde durduğu
asm_show_modules = true;  // montaj görünümü: temsili elektroniği göster

/* [Gövde] */
wall      = 2.0;   // yan duvar kalınlığı
floor_th  = 1.6;   // taban kalınlığı
lid_th    = 2.0;   // kapak plakası kalınlığı (kapak bir yuvaya gömme oturur)
rebate    = 1.0;   // kapak için duvar üstüne açılan yuva genişliği
lid_clr   = 0.25;  // kapak-yuva boşluğu (her yan)
clr       = 0.3;   // kart boşluğu (her yan)
r_out     = 3.0;   // dış dikey köşe yarıçapı (iç = r_out - wall)
ch_bot    = 0.8;   // alt kenar pahı
ch_top    = 0.4;   // üst kenar pahı
div_t     = 1.2;   // iç bölme kalınlığı
div_h     = 6.5;   // iç bölme yüksekliği

/* [Pil: 3.7V 1000mAh LiPo, robotistan 20909: 34 x 51 x 5.8] */
batt        = [34, 51, 5.8];   // x, y, kalınlık (uzun kenar Y boyunca)
batt_pocket = [35.6, 53.8];    // cep (fazla boy = ARKA uçta pil uçları/kablolar için yer)

/* [XL6009 yükseltici modül] */
xl          = [21, 43, 14];    // kart x, y, bobin/trimpot dahil toplam yükseklik
xl_standoff = 2.0;             // köşe ayağı yüksekliği (lehim noktaları / köpük bant için yer)

/* [TP4056 USB-C şarj modülü] */
tp              = [17, 28, 1.2];  // kart x, y, PCB kalınlığı
tp_standoff     = 2.0;
tp_usb_overhang = 1.0;            // Type-C gövdesinin PCB kenarından ne kadar taştığı

/* [ESP32-C3 SuperMini] */
esp              = [18, 22.5, 1.0]; // kart x, y, PCB kalınlığı
esp_standoff     = 2.0;
esp_usb_overhang = 1.2;
led_pos          = [0, 7.0];        // LED penceresi: kart orta çizgisinden x kayması, USB kenarına uzaklık
led_d            = 2.2;             // LED deliği çapı (0 = yok)
led_thin_window  = false;           // true: delik yerine 0.4 mm ince yüzey bırak (sadece açık renk/yarı saydam PLA)

/* [USB Type-C açıklıkları] */
usb_shell   = [8.94, 3.26, 7.35];   // soket gövdesi genişlik, yükseklik, boy
usb_cut     = [9.5, 3.8];           // nominal açıklık
usb_clr     = 0.3;                  // her yana ek
usb_recess  = [13.0, 7.4];          // fişin plastik kılıfı otursun diye sığ dış girinti
usb_presser = true;                 // Type-C gövdelerini aşağıda tutan kapak kanatçıkları
presser_gap = 0.4;

/* [GY-87 IMU] */
gy            = [22, 17, 1.6];      // kart x (uzun kenar, kutu X'i boyunca), y, PCB kalınlığı
gy_clr        = 0.4;
gy_standoff   = 3.0;                // 3 = çıplak kart / pinler yukarı.  Aşağı bakan pin header lehimliyse ~9
gy_hole_inset = [2.5, 2.5];         // montaj deliği merkezi: kısa kenardan, header'ın karşısındaki uzun kenardan
gy_rot180     = false;              // false: header sırası ÖN duvara, delikler arkaya
gy_pilot_d    = 2.1;                // M2.5 kendinden diş açan vida için kılavuz delik

/* [6x6 tact butonlar] */
tact       = 6.2;      // gövde boyutu
tact_h     = 5.0;      // basma ucu dahil toplam yükseklik (ölç!)
tact_body_h= 3.5;
cap_under  = 2.0;      // kapak altından basma ucunun tepesine
cap_stem_d = 6.0;
cap_hole_d = 6.5;
cap_flange_d = 7.8;
cap_protrude = [2.0, 1.2];  // [recenter, ayar] kapaktan taşma yüksekliği (dokunarak ayırt edilsin diye farklı)

/* [Sürgülü anahtar IC125B-S (ÖLÇ - ölçüler tahmini)] */
sw_body = [11.0, 5.6, 5.0];   // duvar boyunca (sürgü yönü), dikey, kutu içine derinlik
sw_slot = [7.5, 4.0];         // kol için duvar açıklığı: duvar boyunca, dikey
sw_z    = 7.0;                // anahtar gövdesinin altındaki raf yüksekliği
sw_pin_gap = 7.4;             // gövdenin arkasında pinler için boş genişlik

/* [220uF kondansatör] */
cap_el = [6.3, 11];

/* [Kapak vidaları: 4x M2.5x8 yuvarlak baş, baskı yuvalara kendinden diş açan] */
boss_w       = 5.2;
screw_pilot_d= 2.1;   // 2.1 = M2.5 doğrudan PLA'ya
screw_clear_d= 2.9;
screw_head_d = 5.0;
screw_head_h = 1.6;   // vida başı havşa derinliği
lid_pad_h    = 1.5;   // her vida başının altında kapak kalınlaştırması

/* [Kayış kulakları] */
strap_w   = 25;
strap_slot= [3.5, 27];  // yarık: açıklık, boy
ear_bar   = 3.0;
ear_th    = 2.4;

/* [İkonlar] */
icon_depth = 0.6;
icon_line  = 0.9;

/* [Hidden] */
eps = 0.01;
$fn = 40;

// ------------------------------------------------------------------
// Türetilmiş yerleşim (iç koordinatlar)
// ------------------------------------------------------------------
r_in   = r_out - wall;
colA_w = max(gy[0] + 2*gy_clr, xl[0] + 2*clr);          // XL6009 + GY-87 sütunu
bx0    = colA_w + div_t;                                // pil cebi
bx1    = bx0 + batt_pocket[0];
cx0    = bx1 + div_t;                                   // TP4056 / anahtar / ESP32 sütunu
colC_w = max(esp[0], tp[0]) + 2*clr;
ccx    = cx0 + colC_w/2;                                // C sütununun orta çizgisi
IW     = cx0 + colC_w;

by0    = boss_w;                                        // pil, arka vida yuvalarının önünden başlar
by1    = by0 + batt_pocket[1];
ped_y0 = by1 + 1.0;                                     // tact cebi (1 mm'lik çitin arkasında)
ped_yc = ped_y0 + (tact + 0.2)/2;
ID     = ped_y0 + tact + 0.2 + 1.0;

IH     = xl_standoff + xl[2] + 1.0;                     // iç yükseklik (tabandan kapak altına)

OW = IW + 2*wall;  OD = ID + 2*wall;  OH = floor_th + IH + lid_th;

// kartlar
xl_x0 = clr;  xl_y0 = clr;
gy_x0 = gy_clr;  gy_y1 = ID - gy_clr;  gy_y0 = gy_y1 - gy[1];
tp_x0 = ccx - tp[0]/2;   tp_y1 = tp[1] + 0.2;                    // USB kenarı y = 0'da (arka duvar)
esp_x0 = ccx - esp[0]/2; esp_y0 = ID - esp[1];                   // USB kenarı y = ID'de (ön duvar)
esp_bs_y0 = esp_y0 - 0.2 - 1.2;                                  // ESP arka dayanağının başı
tp_bs_y1  = tp_y1 + 1.2;                                         // TP arka dayanağının sonu
sw_yc  = (tp_bs_y1 + esp_bs_y0)/2;                               // sürgülü anahtar merkezi (sağ duvar)
sw_zc  = sw_z + sw_body[1]/2;

usb_z_esp = esp_standoff + esp[2] + usb_shell[1]/2;              // port merkez yükseklikleri (iç z)
usb_z_tp  = tp_standoff  + tp[2]  + usb_shell[1]/2;

ped_x  = [bx1 - 1.2 - 2.3, bx0 + 1.2 + 2.3];                     // [recenter (sağ), ayar (sol)]
ped_h  = IH - cap_under - tact_h;                                // tact oturma yüksekliği
boss_pos = [ [bx0, 0], [bx1 - boss_w, 0],                        // arka-sol, arka-sağ
             [bx0 + 7.8, ID - boss_w], [bx1 - 7.8 - boss_w, ID - boss_w] ];
boss_h = IH - lid_pad_h;

gy_holes = gy_rot180
  ? [ [gy_x0 + gy_hole_inset[0], gy_y1 - gy_hole_inset[1]], [gy_x0 + gy[0] - gy_hole_inset[0], gy_y1 - gy_hole_inset[1]] ]
  : [ [gy_x0 + gy_hole_inset[0], gy_y0 + gy_hole_inset[1]], [gy_x0 + gy[0] - gy_hole_inset[0], gy_y0 + gy_hole_inset[1]] ];
gy_rib_y = gy_rot180 ? gy_y0 + 4.6 : gy_y1 - 4.6;                // header sırasının hemen içindeki destek kaburgası

ear_yc = wall + ID/2;
ear_len = strap_slot[1] + 2*ear_bar;
ear_out = strap_slot[0] + ear_bar;

echo(str("Outer box (without ears): ", OW, " x ", OD, " x ", OH, " mm;  with ears X = ", OW + 2*ear_out));
echo(str("Interior: ", IW, " x ", ID, " x ", IH));

// ------------------------------------------------------------------
// 2B yardımcılar
// ------------------------------------------------------------------
module rrect(w, d, r) { translate([r, r]) offset(r = r) square([w - 2*r, d - 2*r]); }
module crrect(w, d, r) { translate([-w/2, -d/2]) rrect(w, d, r); }
module outer2d()  rrect(OW, OD, r_out);
module inner2d()  translate([wall, wall]) rrect(IW, ID, r_in);
module rebate2d() translate([wall - rebate, wall - rebate]) rrect(IW + 2*rebate, ID + 2*rebate, r_in + rebate);
module lid2d()    offset(r = -lid_clr) rebate2d();

module stroke(pts, w = icon_line) {
  for (i = [0 : len(pts) - 2])
    hull() { translate(pts[i]) circle(d = w, $fn = 12); translate(pts[i+1]) circle(d = w, $fn = 12); }
}
// "</>"  : veri / programlama portu (ESP32)
module icon_code() {
  stroke([[-2.8, 2.6], [-5.2, 0], [-2.8, -2.6]]);
  stroke([[-0.9, -3.2], [0.9, 3.2]]);
  stroke([[2.8, 2.6], [5.2, 0], [2.8, -2.6]]);
}
// şimşekli pil : şarj portu (TP4056)
module icon_charge() {
  difference() { crrect(12, 6.8, 1.2); crrect(12 - 2*icon_line, 6.8 - 2*icon_line, 0.5); }
  translate([6, -1.5]) square([1.2, 3.0]);
  polygon([[1.0, 1.7], [-1.8, -0.3], [-0.15, -0.3], [-1.0, -1.7], [1.8, 0.3], [0.15, 0.3]]);
}
// nişangah : recenter butonu
module icon_target() {
  difference() { circle(r = 3.0); circle(r = 3.0 - icon_line); }
  for (a = [0, 90, 180, 270]) rotate(a) stroke([[2.0, 0], [4.3, 0]]);
  circle(d = 1.3, $fn = 16);
}
// yukarı-aşağı ok : ayar butonu
module icon_updown() {
  stroke([[0, -2.4], [0, 2.4]]);
  polygon([[-1.9, 2.0], [1.9, 2.0], [0, 4.4]]);
  polygon([[-1.9, -2.0], [1.9, -2.0], [0, -4.4]]);
}
// ok başı : kapaktaki ÖN işareti
module icon_front() { stroke([[-2.8, -1.4], [0, 1.4], [2.8, -1.4]], 1.0); }

// tabanda duran, iç koordinatlı blok
module ib(p0, p1, h) { translate([p0[0], p0[1], -eps]) cube([p1[0] - p0[0], p1[1] - p0[1], h + eps]); }

// ------------------------------------------------------------------
// KUTU
// ------------------------------------------------------------------
module ear2d() {  // kayış kulağı, bağlı kenar x = 0'da, +x'e uzanır
  difference() {
    translate([-1, -ear_len/2]) rrect(ear_out + 1, ear_len, 0.01 + 2);
    translate([0, -strap_slot[1]/2]) rrect(strap_slot[0], strap_slot[1], 1.2);
  }
}
module ears() {
  translate([OW, ear_yc, 0]) linear_extrude(ear_th) ear2d();
  translate([0, ear_yc, 0]) mirror([1, 0, 0]) linear_extrude(ear_th) ear2d();
}

module shell() {
  difference() {
    union() {
      hull() {
        linear_extrude(eps) offset(r = -ch_bot) outer2d();
        translate([0, 0, ch_bot]) linear_extrude(OH - ch_bot - ch_top) outer2d();
        translate([0, 0, OH - eps]) linear_extrude(eps) offset(r = -ch_top) outer2d();
      }
      ears();
    }
    translate([0, 0, floor_th]) linear_extrude(OH) inner2d();
    translate([0, 0, OH - lid_th]) linear_extrude(lid_th + 1) rebate2d();
  }
}

module pedestal(x) {
  ib([x - 2.3, by1], [x + 2.3, ID], ped_h);                         // gövde: tact bacakları X'te iki yanından geçer
  ib([x - 4, by1], [x + 4, ped_y0], ped_h + 2.5);                    // arka çit
  ib([x - 4, ID - 1.0], [x + 4, ID], ped_h + 2.5);                   // ön çit (ön duvarda)
}

module internals() {
  // --- bölmeler -----------------------------------------------------
  ib([colA_w, 0], [bx0, ID], div_h);                                 // A sütunu | pil
  ib([bx1, 0], [cx0, ID], div_h);                                    // pil | C sütunu
  ib([bx0, by1], [bx1, ped_y0], div_h);                              // pilin ön duvarı

  // --- XL6009: 4 köşe ayağı + çitler (köpük bant / sıcak silikonla sabitle) ---
  for (px = [xl_x0, xl_x0 + xl[0] - 3.5], py = [xl_y0, xl_y0 + xl[1] - 3.5])
    ib([px, py], [px + 3.5, py + 3.5], xl_standoff);
  ib([0, xl_y0 + xl[1] + clr], [colA_w, xl_y0 + xl[1] + clr + 1.2], 5);        // ön dayanak
  for (py = [4, xl[1] - 10])
    ib([xl_x0 + xl[0] + clr, py], [colA_w + eps, py + 6], 5);                  // yan dayanaklar

  // --- GY-87: iki vida direği + destek kaburgası ------------------------
  for (h = gy_holes) translate([h[0], h[1], -eps]) cylinder(d = 5.5, h = gy_standoff + eps);
  ib([0, gy_holes[0][1] - 1.5], [gy_holes[0][0], gy_holes[0][1] + 1.5], gy_standoff);        // duvara / bölmeye bağlantılar
  ib([gy_holes[1][0], gy_holes[1][1] - 1.5], [colA_w + eps, gy_holes[1][1] + 1.5], gy_standoff);
  ib([gy_x0 + 1.5, gy_rib_y - 0.6], [gy_x0 + gy[0] - 1.5, gy_rib_y + 0.6], gy_standoff);

  // --- TP4056 (USB arka duvarda, y = 0) -------------------------------
  ib([ccx - 5, 0], [ccx + 5, 1.5], tp_standoff);                                // konnektörün altındaki çıkıntı
  ib([ccx - 1.5, tp_y1 - 2.2], [ccx + 1.5, tp_y1 + eps], tp_standoff);          // arka çıkıntı (B+ / B- pedleri arasında)
  ib([cx0, tp_y1], [IW, tp_bs_y1], tp_standoff + tp[2] + 0.6);                  // ARKA DAYANAK
  for (py = [4, 17]) {                                                          // yan kılavuzlar
    ib([cx0 - eps, py], [tp_x0 - 0.2, py + 6], tp_standoff + tp[2] + 1.5);
    ib([tp_x0 + tp[0] + 0.2, py], [IW, py + 6], tp_standoff + tp[2] + 1.5);
  }

  // --- ESP32-C3 SuperMini (USB ön duvarda, y = ID) -----------------
  ib([ccx - 5, ID - 1.5], [ccx + 5, ID], esp_standoff);                         // konnektörün altındaki çıkıntı
  ib([ccx - 4, esp_y0 - 0.2 - eps], [ccx + 4, esp_y0 + 2.0], esp_standoff);     // arka çıkıntı (anten ucu)
  ib([cx0, esp_bs_y0], [IW, esp_y0 - 0.2], esp_standoff + esp[2] + 0.8);        // ARKA DAYANAK

  // --- sağ duvarda sürgülü anahtar yuvası --------------------------
  sy0 = sw_yc - sw_body[0]/2 - 0.2;  sy1 = sw_yc + sw_body[0]/2 + 0.2;
  ib([IW - sw_body[2] - 0.2, sy0 - 1.2], [IW, sy1 + 1.2], sw_z);                // raf
  ib([IW - sw_body[2] - 1.6, sy0 - 1.2], [IW, sy0], sw_z + sw_body[1]);         // yanaklar
  ib([IW - sw_body[2] - 1.6, sy1], [IW, sy1 + 1.2], sw_z + sw_body[1]);

  // --- kondansatör yuvası (anahtarın yanında Y boyunca yatar) -------------
  ib([cx0 + cap_el[0] + 0.8, tp_bs_y1 + 0.8], [cx0 + cap_el[0] + 2.0, esp_bs_y0 - 0.8], 3.5);

  // --- tact buton kaideleri -------------------------------------------
  for (x = ped_x) pedestal(x);

  // --- kapak vida yuvaları --------------------------------------------------
  for (b = boss_pos) ib(b, [b[0] + boss_w, b[1] + boss_w], boss_h);
}

module usb_hole2d() crrect(usb_cut[0] + 2*usb_clr, usb_cut[1] + 2*usb_clr, 1.9);
module usb_recess2d() crrect(usb_recess[0], usb_recess[1], 2.0);

module box_cuts() {
  // ESP32 Type-C : ÖN duvar, sağ köşe
  translate([wall + ccx, wall + ID - 1, floor_th + usb_z_esp]) rotate([-90, 0, 0]) linear_extrude(wall + 2) usb_hole2d();
  translate([wall + ccx, OD - (wall - esp_usb_overhang), floor_th + usb_z_esp]) rotate([-90, 0, 0]) linear_extrude(wall) usb_recess2d();
  // TP4056 Type-C : ARKA duvar, sağ köşe
  translate([wall + ccx, -1, floor_th + usb_z_tp]) rotate([-90, 0, 0]) linear_extrude(wall + 2) usb_hole2d();
  translate([wall + ccx, -1, floor_th + usb_z_tp]) rotate([-90, 0, 0]) linear_extrude(1 + wall - tp_usb_overhang) usb_recess2d();
  // sürgülü anahtar kolu yarığı : SAĞ duvar
  translate([wall + IW - 1, wall + sw_yc - sw_slot[0]/2, floor_th + sw_zc - sw_slot[1]/2]) cube([wall + 2, sw_slot[0], sw_slot[1]]);
  // ikonlar (kazıma): ESP portunun yanında "</>", şarj portunun yanında şimşekli pil
  icon_dx = usb_recess[0]/2 + 2.5 + 6;
  translate([wall + ccx - icon_dx, OD - icon_depth, floor_th + usb_z_esp + 1.8]) rotate([90, 0, 180]) linear_extrude(icon_depth + 1) icon_code();
  translate([wall + ccx - icon_dx - 0.6, icon_depth, floor_th + usb_z_tp + 1.8]) rotate([90, 0, 0]) linear_extrude(icon_depth + 1) icon_charge();
  // vida kılavuz delikleri
  for (b = boss_pos) translate([wall + b[0] + boss_w/2, wall + b[1] + boss_w/2, floor_th + boss_h - 10]) cylinder(d = screw_pilot_d, h = 11);
  for (h = gy_holes) translate([wall + h[0], wall + h[1], floor_th - 1.0]) cylinder(d = gy_pilot_d, h = gy_standoff + 2);
  // kapağı kaldırmak için kenarda tırnak çentiği (sol duvar)
  translate([-1, OD/2 - 5, OH - 1.2]) cube([wall - rebate + 1 + eps, 10, 2]);
}

module box() {
  difference() {
    union() { shell(); translate([wall, wall, floor_th]) internals(); }
    box_cuts();
  }
}

// ------------------------------------------------------------------
// KAPAK (yerinde modellendi; baskı için ters çevrilir)
// ------------------------------------------------------------------
module lid_fin(p0, p1, zlow) { translate([p0[0], p0[1], zlow]) cube([p1[0] - p0[0], p1[1] - p0[1], IH - zlow + eps]); }

module lid_features() {   // iç koordinatlar, z = IH'den aşağı sarkar
  // vida başlarının altındaki kalınlaştırılmış pedler
  for (b = boss_pos) translate([b[0] + 0.2, b[1] + 0.2, boss_h + 0.1]) cube([boss_w - 0.4, boss_w - 0.4, lid_pad_h]);
  if (usb_presser) {
    // Type-C gövdelerine dayanan kanatçıklar: kablo takılınca kartlar kalkamaz
    lid_fin([ccx - 3, ID - 5.6], [ccx + 3, ID - 3.0], esp_standoff + esp[2] + usb_shell[1] + presser_gap);
    lid_fin([ccx - 3, 3.0], [ccx + 3, 5.6], tp_standoff + tp[2] + usb_shell[1] + presser_gap);
  }
  // sürgülü anahtarın arkasında iki kanatçık (duvara bastırılı tutar)
  fx1 = IW - sw_body[2] - 0.4;
  for (s = [-1, 1])
    lid_fin([fx1 - 2.8, sw_yc + s*(sw_pin_gap/2 + 0.9) - 0.8], [fx1, sw_yc + s*(sw_pin_gap/2 + 0.9) + 0.8], sw_z + 1.5);
  // pili bastıran artılar (pilin üstüne 1.5-2 mm köpük koy)
  for (y = [by0 + batt_pocket[1]*0.27, by0 + batt_pocket[1]*0.73]) {
    lid_fin([(bx0 + bx1)/2 - 5, y - 0.8], [(bx0 + bx1)/2 + 5, y + 0.8], batt[2] + 2.0);
    lid_fin([(bx0 + bx1)/2 - 0.8, y - 5], [(bx0 + bx1)/2 + 0.8, y + 5], batt[2] + 2.0);
  }
}

led_xy = [ccx + led_pos[0], ID - led_pos[1]];
icon_btn_y = ped_yc - cap_hole_d/2 - 6.0;

module lid() {
  difference() {
    union() {
      translate([0, 0, OH - lid_th]) linear_extrude(lid_th) lid2d();
      translate([wall, wall, floor_th]) lid_features();
    }
    // vidalar
    for (b = boss_pos) translate([wall + b[0] + boss_w/2, wall + b[1] + boss_w/2, 0]) {
      translate([0, 0, OH - lid_th - lid_pad_h - 1]) cylinder(d = screw_clear_d, h = lid_th + lid_pad_h + 2);
      translate([0, 0, OH - screw_head_h]) cylinder(d = screw_head_d, h = screw_head_h + 1);
    }
    // buton başlığı delikleri
    for (x = ped_x) translate([wall + x, wall + ped_yc, OH - lid_th - 1]) cylinder(d = cap_hole_d, h = lid_th + 2);
    // LED penceresi
    if (led_d > 0) translate([wall + led_xy[0], wall + led_xy[1], OH - lid_th - 1])
      cylinder(d = led_thin_window ? led_d + 2 : led_d, h = led_thin_window ? lid_th + 1 - 0.4 : lid_th + 2);
    // üst yüze kazınmış ikonlar
    translate([0, 0, OH - icon_depth]) linear_extrude(icon_depth + 1) {
      translate([wall + ped_x[0], wall + icon_btn_y]) icon_target();   // recenter (sağ buton)
      translate([wall + ped_x[1], wall + icon_btn_y]) icon_updown();   // ayar     (sol buton)
      translate([wall + (bx0 + bx1)/2, wall + ID - 3.4]) icon_front(); // ÖN işareti (ön vidaların arasında)
    }
  }
}

// ------------------------------------------------------------------
// BUTON BAŞLIKLARI (flanş tablaya gelecek şekilde bas)
// ------------------------------------------------------------------
module cap(i) {
  fh = cap_under - 0.2;
  sh = fh + 0.2 + lid_th + cap_protrude[i];
  cylinder(d = cap_flange_d, h = fh);
  cylinder(d = cap_stem_d, h = sh - 0.5);
  translate([0, 0, sh - 0.5]) cylinder(d1 = cap_stem_d, d2 = cap_stem_d - 1.0, h = 0.5);
}
module caps() { cap(0); translate([cap_flange_d + 4, 0, 0]) cap(1); }

// ------------------------------------------------------------------
// Temsili elektronik (sadece montaj görünümü, iç koordinatlar)
// ------------------------------------------------------------------
module usb_c(len = usb_shell[2]) { color("silver") translate([-usb_shell[0]/2, 0, 0]) cube([usb_shell[0], len, usb_shell[1]]); }
module modules() {
  // pil (uçlar / koruma kartı ARKADA)
  color("silver") translate([(bx0 + bx1)/2 - batt[0]/2, by0 + 2.2, 0.5]) cube(batt);
  // XL6009
  translate([xl_x0, xl_y0, xl_standoff]) {
    color("royalblue") cube([xl[0], xl[1], 1.6]);
    color("dimgray") translate([4, 14, 1.6]) cube([12, 12, 7]);            // bobin
    color("blue") translate([xl[0] - 5.5, 28, 1.6]) cube([4.8, 9.5, xl[2] - 1.6]); // trimpot
  }
  // GY-87: kırmızı ok = kart X (+X / sağa), yeşil ok = kart Y (+Y / öne)
  translate([gy_x0, gy_y0, gy_standoff]) {
    color("mediumblue") difference() {
      cube(gy);
      for (h = gy_holes) translate([h[0] - gy_x0, h[1] - gy_y0, -1]) cylinder(d = 3, h = 4);
    }
    color("red") translate([8, 8, gy[2]]) { cube([7, 1, 0.6]); translate([7, 0.5, 0]) cylinder(d = 2.4, h = 0.6, $fn = 3); }
    color("lime") translate([8, 8, gy[2]]) { cube([1, 5, 0.6]); translate([0.5, 5, 0]) rotate(90) cylinder(d = 2.4, h = 0.6, $fn = 3); }
    color("black") translate([0.8, gy_rot180 ? 0.2 : gy[1] - 2.7, gy[2]]) cube([20.4, 2.5, 2.5]);  // header sırası
  }
  // TP4056
  translate([tp_x0, 0, tp_standoff]) {
    color("darkblue") cube([tp[0], tp[1], tp[2]]);
    translate([tp[0]/2, -tp_usb_overhang, tp[2]]) usb_c();
  }
  // ESP32-C3 SuperMini
  translate([esp_x0, esp_y0, esp_standoff]) {
    color("#222") cube([esp[0], esp[1], esp[2]]);
    translate([esp[0]/2, esp[1] + esp_usb_overhang - usb_shell[2], esp[2]]) usb_c();
    color("deepskyblue") translate([esp[0]/2 + led_pos[0] - 0.8, esp[1] - led_pos[1] - 0.5, esp[2]]) cube([1.6, 1, 0.6]);
  }
  // sürgülü anahtar
  translate([IW - sw_body[2], sw_yc - sw_body[0]/2, sw_z]) {
    color("gray") cube([sw_body[2], sw_body[0], sw_body[1]]);
    color("black") translate([sw_body[2], sw_body[0]/2 - 2.5, sw_body[1]/2 - 1.25]) cube([4.5, 3, 2.5]);
  }
  // kondansatör
  color("saddlebrown") translate([cx0 + 0.4 + cap_el[0]/2, tp_bs_y1 + 1.2, cap_el[0]/2]) rotate([-90, 0, 0]) cylinder(d = cap_el[0], h = cap_el[1]);
  // tact butonlar
  for (x = ped_x) translate([x, ped_yc, ped_h]) {
    color("#333") translate([-tact/2, -tact/2, 0]) cube([tact, tact, tact_body_h]);
    color("black") cylinder(d = 3.5, h = tact_h);
  }
}

// ------------------------------------------------------------------
if (part == "box") box();
else if (part == "lid") translate([0, OD, OH]) rotate([180, 0, 0]) lid();     // üst yüz tablada
else if (part == "caps") caps();
else if (part == "assembly") {
  color("gainsboro") box();
  if (asm_show_modules) translate([wall, wall, floor_th]) modules();
  translate([0, 0, asm_lid_lift]) {
    color("orange", 0.85) lid();
    for (i = [0, 1]) color("tomato") translate([wall + ped_x[i], wall + ped_yc, floor_th + ped_h + tact_h]) cap(i);
  }
}
