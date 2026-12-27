
from PIL import Image, ImageDraw, ImageFont

F = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(n, b=False):
    return ImageFont.truetype(FB if b else F, n)

S = 12.0
BW, BH = 90.0, 150.0
OX, OY = 280, 380

def X(mm): return OX + mm * S
def Y(mm): return OY + (BH - mm) * S

W, H = 2520, 2420
img = Image.new("RGB", (W, H), "#fbfaf7")
d = ImageDraw.Draw(img)

d.text((50, 28), "Board layout — component side, 9 × 15 cm perfboard standing on the Flipper Zero", font=font(34, True), fill="#111")
d.text((50, 78), "Viewed from the component side, Flipper edge at the bottom: Flipper pin 1 (5V) is on the left, pin 18 (GND) is on the right.", font=font(21), fill="#333")
d.text((50, 110), "Both ESP32-S3 boards sit in female headers, USB-C ends up, antenna (U.FL) ends down. Holes are 2.54 mm apart.", font=font(21), fill="#333")
d.text((50, 142), "USB-C up turns each module 180° from its usual pinout drawing, so the module LEFT header is on the viewer's RIGHT.", font=font(21), fill="#333")

d.rounded_rectangle((X(0), Y(BH), X(BW), Y(0)), radius=10, fill="#1f6b43", outline="#0f3d25", width=3)

cols, rows = 34, 54
mx = (BW - (cols - 1) * 2.54) / 2
my = (BH - (rows - 1) * 2.54) / 2
for c in range(cols):
    for r in range(rows):
        px, py = X(mx + c * 2.54), Y(my + r * 2.54)
        d.ellipse((px - 3.2, py - 3.2, px + 3.2, py + 3.2), fill="#d9c79a", outline="#7a6840")

for cx, cy in [(4, 4), (BW - 4, 4), (4, BH - 4), (BW - 4, BH - 4)]:
    px, py = X(cx), Y(cy)
    d.ellipse((px - 9, py - 9, px + 9, py + 9), fill="#fbfaf7", outline="#e5e7eb", width=2)

for yy in range(14, 138, 7):
    for xx in (1.5, BW - 1.5):
        px, py = X(xx), Y(yy)
        d.rounded_rectangle((px - 3, py - 10, px + 3, py + 10), radius=3, fill="#cfe8d8", outline="#0f3d25")

def pin_x(n):
    base = (BW - 58.42) / 2
    if n <= 8:
        return base + (n - 1) * 2.54
    return base + 35.56 + (n - 9) * 2.54

hy = 5.0
names = {1: "5V", 2: "PA7", 3: "PA6", 4: "PA4", 5: "PB3", 6: "PB2", 7: "PC3", 8: "GND",
         9: "3V3", 10: "SWC", 11: "GND", 12: "SWDIO", 13: "TX", 14: "RX", 15: "PC1", 16: "PC0", 17: "PB14", 18: "GND"}
used = {8, 11, 13, 14, 18}
for group in (range(1, 9), range(9, 19)):
    xs = [pin_x(n) for n in group]
    d.rounded_rectangle((X(xs[0] - 1.27), Y(hy + 1.6), X(xs[-1] + 1.27), Y(hy - 1.6)), radius=3, fill="#111827", outline="#000")
    for n in group:
        px = X(pin_x(n))
        col = "#fbbf24" if n in used else "#9ca3af"
        if names[n] == "GND" and n in used:
            col = "#f3f4f6"
        d.rectangle((px - 4, Y(hy) - 4, px + 4, Y(hy) + 4), fill=col, outline="#000")
        d.text((px, Y(hy) + 22), str(n), font=font(15, True), fill="white", anchor="ma")
        t = Image.new("RGBA", (78, 24), (0, 0, 0, 0))
        td = ImageDraw.Draw(t)
        td.text((76, 12), names[n], font=font(14, n in used), fill="#fef3c7" if n in used else "#e5e7eb", anchor="rm")
        t = t.rotate(90, expand=True)
        img.paste(t, (int(px - t.size[0] / 2), int(Y(hy) - 18 - t.size[1])), t)

d.text((X(pin_x(1) - 1), Y(hy) + 78), "8-pin right-angle header", font=font(15, True), fill="#fde68a", anchor="la")
d.text((X(pin_x(18) + 1), Y(hy) + 78), "10-pin right-angle header", font=font(15, True), fill="#fde68a", anchor="ra")

esp_bottom = 24.0
esp_top = esp_bottom + 62.74
A_left = 7.0
B_left = 57.6
left_pins = ["3V3", "3V3", "RST", "4", "5", "6", "7", "15", "16", "17", "18", "8", "3", "46", "9", "10", "11", "12", "13", "14", "5V", "GND"]
right_pins = ["GND", "TX", "RX", "1", "2", "42", "41", "40", "39", "38", "37", "36", "35", "0", "45", "48", "47", "21", "20", "19", "GND", "GND"]

def esp(xleft, name, marks):
    xr = xleft + 25.4
    d.rounded_rectangle((X(xleft), Y(esp_top), X(xr), Y(esp_bottom)), radius=6, fill="#111111", outline="#e5e7eb", width=2)
    d.rectangle((X(xleft + 3.2), Y(esp_bottom + 20), X(xleft + 22.2), Y(esp_bottom + 1.5)), fill="#b8bdc4", outline="#6b7280")
    d.text((X(xleft + 12.7), Y(esp_bottom + 12)), "S3-1U", font=font(16, True), fill="#111", anchor="mm")
    ux, uy = X(xleft + 20.5), Y(esp_bottom + 3.2)
    d.ellipse((ux - 7, uy - 7, ux + 7, uy + 7), fill="#d4a017", outline="#111")
    d.text((X(xleft + 11.2), Y(esp_bottom + 6.2)), "U.FL", font=font(12, True), fill="#111", anchor="mm")
    for ux0 in (xleft + 3.0, xleft + 15.0):
        d.rounded_rectangle((X(ux0), Y(esp_top - 1.0), X(ux0 + 7.4), Y(esp_top - 6.2)), radius=4, fill="#d1d5db", outline="#6b7280")
    d.text((X(xleft + 12.7), Y(esp_top - 9.2)), "USB-C", font=font(13, True), fill="#e5e7eb", anchor="mm")
    d.text((X(xleft + 12.7), Y((esp_top + esp_bottom) / 2 + 6)), name, font=font(22, True), fill="white", anchor="mm")
    lh = xleft + 1.27
    rh = xleft + 1.27 + 22.86
    for i in range(22):
        yy = esp_bottom + 4.7 + i * 2.54
        for hx, lab, side in ((lh, right_pins[i], "R"), (rh, left_pins[i], "L")):
            px, py = X(hx), Y(yy)
            key = (side, i + 1)
            d.ellipse((px - 5, py - 5, px + 5, py + 5), fill=marks.get(key, "#e5e7eb"), outline="#111")
            if hx == lh:
                tx, anc = X(xleft - 1.4), "rm"
            else:
                tx, anc = X(xr + 1.4), "lm"
            d.text((tx, py), lab, font=font(15, key in marks), fill="#fff7cc" if key in marks else "#ecfdf5", anchor=anc)

marksA = {("L", 8): "#2563eb", ("L", 9): "#d97706", ("L", 10): "#7c3aed", ("L", 11): "#0f766e", ("R", 22): "#f3f4f6"}
marksB = {("L", 10): "#0f766e", ("L", 11): "#7c3aed", ("R", 21): "#f3f4f6"}
esp(A_left, "ESP32-S3 A", marksA)
esp(B_left, "ESP32-S3 B", marksB)


def bulkhead(cx, label, side):
    px = X(cx)
    top = Y(BH)
    d.rounded_rectangle((px - 9, top - 230, px + 9, top - 86), radius=8, fill="#374151", outline="#111")
    d.rounded_rectangle((px - 12, top - 86, px + 12, top - 28), radius=3, fill="#d4a017", outline="#78350f", width=2)
    d.polygon([(px - 20, top - 28), (px + 20, top - 28), (px + 16, top - 12), (px - 16, top - 12)], fill="#b45309", outline="#78350f")
    d.rectangle((px - 24, top - 12, px + 24, top + 8), fill="#f59e0b", outline="#78350f", width=2)
    d.text((px + (-86 if side == "L" else 86), top - 160), label, font=font(18, True), fill="#111", anchor="mm")
    d.line((px - 28, top + 18, px + 28, top + 18), fill="#f8fafc", width=4)

bulkhead(11.0, "Antenna A", "L")
bulkhead(79.0, "Antenna B", "R")

d.text((X(45), Y(138)), "USB-C ports face up.", font=font(16, True), fill="#ecfdf5", anchor="mm")
d.text((X(45), Y(133.2)), "Plug USB cables in from above.", font=font(16, True), fill="#ecfdf5", anchor="mm")

d.line((X(3.6), Y(124), X(3.6), Y(32)), fill="#111827", width=3)
d.line((X(86.4), Y(124), X(86.4), Y(32)), fill="#111827", width=3)

rx = X(BW) + 90
lines = [
    ("Placement, mm up from the Flipper edge", True),
    ("Board: 90 mm wide × 150 mm tall.", False),
    ("Header row: about 5 mm up from the bottom.", False),
    ("Pin 1 center: 15.8 mm from the left edge.", False),
    ("Pins 1–8: 8-pin right-angle header.", False),
    ("Pin 8 to pin 9: 17.78 mm center to center.", False),
    ("Pins 9–18: 10-pin right-angle header.", False),
    ("ESP32 antenna ends: 24 mm up.", False),
    ("ESP32 USB-C ends: 86.7 mm up.", False),
    ("ESP32-S3 A left edge: 7 mm from the left.", False),
    ("ESP32-S3 B left edge: 57.6 mm from the left.", False),
    ("Gap between the two ESP32 boards: about 25 mm.", False),
    ("SMA bulkheads: top corners, threaded barrel up.", False),
    ("", False),
    ("Wired socket pins", True),
    ("Orange: A GPIO16, module left header pin 9.", False),
    ("Blue: A GPIO15, module left header pin 8.", False),
    ("Purple: A GPIO17 (left pin 10) to B GPIO18 (left pin 11).", False),
    ("Teal: B GPIO17 (left pin 10) to A GPIO18 (left pin 11).", False),
    ("White: ground. A uses module left pin 22.", False),
    ("B uses module right pin 21.", False),
    ("", False),
    ("Orientation", True),
    ("Module left header = the 3V3 / GPIO15–18 row.", False),
    ("With USB-C up, that row is on the viewer's right.", False),
    ("Module right header = the GND / TX / RX row,", False),
    ("on the viewer's left.", False),
    ("", False),
    ("Do not wire Flipper 5V or 3V3.", True),
    ("Power each ESP32 from its own USB-C cable.", False),
    ("", False),
    ("Antenna mounts", True),
    ("Each included pigtail ends in an SMA bulkhead", False),
    ("with a nut. Zip-tie that bulkhead at a top corner,", False),
    ("using the edge slots. Antenna screws on pointing up.", False),
    ("Black lines on the outer edges are the coax runs.", False),
    ("Corner holes are 3 mm, too small for the bulkhead.", False),
]
yy = 210
for t, b in lines:
    d.text((rx, yy), t, font=font(20, b), fill="#111")
    yy += 32

d.text((50, Y(0) + 82), "Flipper edge. The right-angle headers are soldered here and plug down into the Flipper GPIO, so the perfboard stands on top of the Flipper.", font=font(20), fill="#111")
d.text((50, Y(0) + 116), "Yellow header pins are used (GND 8/11/18, TX 13, RX 14). Grey header pins are soldered for strength but not wired. White used pins are ground.", font=font(20), fill="#111")

img.save("/workspace/flipper-boards/plan/layout-top.png")
print("top", img.size)
