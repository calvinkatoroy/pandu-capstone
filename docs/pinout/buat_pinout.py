"""Gambar pinout PCB1-3 dari Gerber yang dipesan (posisi pad + net dari FlyingProbeTesting.json).
Jalankan dari mana saja: python buat_pinout.py  ->  PCB1.png, PCB2.png, PCB3.png di folder ini."""
import json, re, zipfile
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

SINI = Path(__file__).resolve().parent
GERBER = SINI.parent.parent / "hardware" / "jlcpcba" / "2026-11-23"
S, M = 22, 16          # px per mm, margin samping mm
MV = 4                 # margin atas-bawah mm
KEPALA = 190           # px untuk judul dan legenda


def font(n, tebal=False):
    return ImageFont.truetype("C:/Windows/Fonts/" + ("arialbd.ttf" if tebal else "arial.ttf"), n)


def urut(awal, teks):
    return {str(awal + i): t for i, t in enumerate(teks)}


TP = {"1": "OUT+", "2": "B+", "3": "B-", "4": "OUT-", "5": "IN+ (kosong)", "6": "IN-"}
LORA = urut(1, ["GND", "GND", "3V3", "RST", "DIO0", "DIO1 x", "DIO2 x", "DIO3 x",
                "GND", "DIO4 x", "DIO5 x", "SCK", "MISO", "MOSI", "NSS (CS)", "GND"])
# DevKit V1 30 pin (PCB1): nama pad J2-n / J3-n -> label di papan DevKit + fungsi
V1 = {"J2-19": "VIN (5V)", "J2-14": "GND", "J2-15": "IO13 tombol daya", "J2-13": "IO12 x", "J2-12": "IO14 x",
      "J2-11": "IO27 SOS", "J2-10": "IO26 LoRa DIO0", "J2-9": "IO25 LoRa RST", "J2-8": "IO33 x",
      "J2-7": "IO32 XKC EN", "J2-6": "IO35 baterai", "J2-5": "IO34 air", "J2-4": "VN x", "J2-3": "VP x", "J2-2": "EN x",
      "J2-1": "3V3", "J3-1": "GND", "J3-16": "IO15 x", "J3-15": "IO2 x", "J3-13": "IO4 GPS EN",
      "J3-12": "IO16 <- GPS TX", "J3-11": "IO17 -> GPS RX", "J3-10": "IO5 LoRa CS", "J3-9": "IO18 SCK",
      "J3-8": "IO19 MISO", "J3-6": "IO21 SDA", "J3-5": "RX0 x", "J3-4": "TX0 x", "J3-3": "IO22 SCL", "J3-2": "IO23 MOSI"}
# DevKitC 38 pin (PCB3)
J2 = "3V3 EN VP VN IO34 IO35 IO32 IO33 IO25 IO26 IO27 IO14 IO12 GND IO13 SD2 SD3 CMD 5V".split()
J3 = "GND IO23 IO22 TX0 RX0 IO21 GND IO19 IO18 IO5 IO17 IO16 IO4 IO0 IO2 IO15 SD1 SD0 CLK".split()
FUNGSI3 = {"IO35": "SD MISO", "IO32": "SD MOSI", "IO33": "SD CS", "IO25": "SD SCK", "IO26": "LoRa DIO0",
           "IO14": "LoRa RST", "IO23": "LoRa MOSI", "IO19": "LoRa MISO", "IO18": "LoRa SCK", "IO5": "LoRa CS"}
C38 = {f"J{r}-{i}": (n + " " + FUNGSI3.get(n, "")).strip() if n in FUNGSI3 or n in ("GND", "3V3", "5V") else n + " x"
       for r, daftar in ((2, J2), (3, J3)) for i, n in enumerate(daftar, 1)}

# ref: (judul, label per pin, arah label: satu huruf, atau fungsi(x_mil, y_mil) -> huruf)
PAPAN = {
    1: ("Gerber_PCB1_modul_2026-11-23.zip", "PCB1 VEST", {
        "U3": ("U3 ESP32 DevKit V1 30 pin", V1, lambda x, y: "R" if x < 1800 else "L"),
        "U6": ("U6 LoRa Ra-02", LORA, lambda x, y: "R" if x < 3600 else "L"),
        "U7": ("U7 TP4056 (sisi BAWAH)", TP, lambda x, y: "R" if x < 700 else "L"),
        "U2": ("U2 MT3608", {"1": "VIN+", "2": "VIN-", "3": "VOUT-", "4": "VOUT+"}, lambda x, y: "R" if x < 2000 else "L"),
        "U8": ("U8 GY-521", urut(1, ["INT x", "AD0 x", "XCL x", "XDA x", "SDA", "SCL", "GND", "VCC (3V3)"]), "R"),
        "U9": ("U9 GPS", urut(1, ["VCC", "RX modul", "TX modul", "GND"]), "R"),
        "U10": ("U10 sensor air", urut(1, ["SINYAL", "VCC 5V", "GND", "kosong x"]), "L"),
        "BT1": ("BT1 holder 18650", {"1": "PLUS (+)", "2": "MINUS (-)"}, "R")}),
    2: ("Gerber_PCB2_j1sambung_2026-11-23.zip", "PCB2 HELM", {
        "U1": ("U1 ESP32-C3 SuperMini", {**{str(i): "x" for i in range(1, 13)},
               "13": "GPIO4 tombol", "14": "3V3", "15": "GND", "16": "5V"}, None),
        "U7": ("U7 TP4056", TP, lambda x, y: "L" if x < 1200 else "R"),
        "H2": ("H2 holder 18650 (sisi BAWAH)", {"1": "PLUS (+)", "2": "MINUS (-)"}, "R")}),
    3: ("Gerber_PCB3_2026-11-23.zip", "PCB3 GATEWAY", {
        "U5": ("U5 ESP32 DevKitC 38 pin", C38, lambda x, y: "R" if x < 650 else "L"),
        "U1": ("U1 LoRa Ra-02", LORA, lambda x, y: "U" if y < -3500 else "D"),
        "H1": ("H1 microSD", urut(1, ["1 GND", "2 5V", "3 MISO", "4 MOSI", "5 SCK", "6 CS"]), "R")}),
}


def warna(label, net):
    if label.endswith(" x") or label == "x" or "kosong" in label:
        return (150, 150, 150)
    if net == "BAT_NEG":
        return (215, 110, 0)
    if net == "GND":
        return (20, 20, 20)
    if re.search(r"3V|5V|VBAT|VBOOST", net) or net == "3V3":
        return (200, 30, 30)
    return (20, 80, 190)


def gambar(no, berkas, nama, modul):
    z = zipfile.ZipFile(GERBER / berkas)
    data = json.loads(z.read("FlyingProbeTesting.json"))
    tepi = [(int(a) / 1e5, int(b) / 1e5) for a, b in
            re.findall(r"G0\dX(-?\d+)Y(-?\d+)", z.read("Gerber_BoardOutlineLayer.GKO").decode())]
    x0, x1 = min(p[0] for p in tepi), max(p[0] for p in tepi)
    y0, y1 = min(p[1] for p in tepi), max(p[1] for p in tepi)
    W = max(int((x1 - x0 + 2 * M) * S), 1500)
    H = int((y1 - y0 + 2 * MV) * S) + KEPALA
    geser = (W - (x1 - x0) * S) / 2

    def px(x, y):                       # mm Gerber -> piksel (tampak atas, Y ke atas)
        return geser + (x - x0) * S, KEPALA + MV * S + (y1 - y) * S

    im = Image.new("RGB", (W, H), "white")
    d = ImageDraw.Draw(im)
    d.text((40, 30), f"{nama}: dilihat dari ATAS " + ("(sisi modul)" if no == 3 else "(sisi tombol)"), font=font(46, True), fill="black")
    for i, (t, c) in enumerate([("GND", (20, 20, 20)), ("daya", (200, 30, 30)), ("sinyal", (20, 80, 190)),
                                ("minus baterai, BUKAN GND", (215, 110, 0)),
                                ("x = tidak dipakai", (150, 150, 150))]):
        gx = (40, 220, 400, 600, 1100)[i]
        d.ellipse([gx, 105, gx + 28, 133], fill=c)
        d.text((gx + 40, 104), t, font=font(28), fill="black")
    d.text((40, 145), "Bentuk pad (kotak/bulat) mengikuti Gerber. Kalau papan dibalik, kiri-kanan jadi terbalik.", font=font(26), fill=(90, 90, 90))
    d.rounded_rectangle([*px(x0, y1), *px(x1, y0)], radius=int(2.5 * S), fill=(226, 242, 230), outline=(30, 110, 60), width=5)
    for a, b in re.findall(r"^X(-?[\d.]+)Y(-?[\d.]+)", z.read("Drill_NPTH_Through.DRL").decode(), re.M):
        cx, cy = px(float(a), float(b))
        d.ellipse([cx - 35, cy - 35, cx + 35, cy + 35], fill="white", outline=(30, 110, 60), width=4)
    for r in data["components"]["rows"]:
        if r[1].startswith("SW"):
            cx, cy = px(r[3] * .0254, r[4] * .0254)
            d.rectangle([cx - 66, cy - 66, cx + 66, cy + 66], outline=(110, 110, 110), width=4)
            teks = {"SW1": "SW1 daya", "SW2(SOSButton)": "SW2 SOS"}.get(r[1], r[1])
            d.text((cx, cy), teks, font=font(22, True), fill=(90, 90, 90), anchor="mm")

    pads = {}
    for r in data["pins"]["rows"]:
        ref, _, pin = r[1].rpartition("_")
        if ref in modul and pin in modul[ref][1]:
            pads.setdefault((ref, pin), r)
    f = font(23, True)
    for ref, (judul, label, arah) in modul.items():
        punya = {p for (rf, p) in pads if rf == ref}
        assert punya, f"{nama}: {ref} tidak ada di Gerber"
        kotak = []
        for p in punya:
            r = pads[(ref, p)]
            x, y, net, t = r[2], r[3], r[6], label[p]
            assert (t.split()[-1] == "GND") <= (net == "GND"), f"{ref}.{p} berlabel GND tapi net {net}"
            assert not (net == "GND" and not re.search(r"GND|VIN-|VOUT-|OUT-|IN-", t)), f"{ref}.{p} net GND berlabel {t}"
            cx, cy = px(x * .0254, y * .0254)
            kotak.append((cx, cy))
            if arah is None:                       # SuperMini: arah ke luar dari tengah modul
                tengah = sum(q[2] for (rf, _), q in pads.items() if rf == ref) / len(punya)
                a = "L" if x < tengah else "R"
            else:
                a = arah if isinstance(arah, str) else arah(x, y)
            c = warna(t, net)
            bentuk = d.rectangle if r[8] == "R" else d.ellipse      # bentuk pad asli menurut Gerber
            bentuk([cx - 19, cy - 19, cx + 19, cy + 19], fill=c)
            d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill="white")
            teks = t if ref in ("U3", "U5", "H1") else f"{p} {t}"
            lebar = int(f.getlength(teks)) + 12
            tag = Image.new("RGBA", (lebar, 32), (255, 255, 255, 235))
            ImageDraw.Draw(tag).text((6, 16), teks, font=f, fill=c, anchor="lm")
            if a in "UD":
                tag = tag.rotate(90, expand=True)
            posisi = {"R": (cx + 24, cy - 16), "L": (cx - 24 - tag.width, cy - 16),
                      "U": (cx - 16, cy - 24 - tag.height), "D": (cx - 16, cy + 24)}[a]
            im.paste(tag, (int(posisi[0]), int(posisi[1])), tag)
        cx = (min(k[0] for k in kotak) + max(k[0] for k in kotak)) / 2
        atas = min(k[1] for k in kotak)
        d.text((cx, atas - 40), judul, font=font(26, True), fill=(20, 90, 45), anchor="mm",
               stroke_width=4, stroke_fill="white")
    im.save(SINI / f"PCB{no}.png")
    print(f"PCB{no}.png {W}x{H}, {len(pads)} pad berlabel")


for no, isi in PAPAN.items():
    gambar(no, *isi)
