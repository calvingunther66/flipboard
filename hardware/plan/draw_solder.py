
from PIL import Image, ImageDraw, ImageFont

F = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(n, b=False):
    return ImageFont.truetype(FB if b else F, n)

S = 12.0
BW, BH = 90.0, 150.0
OX, OY = 250, 280
def X(mm): return OX + mm * S
def Y(mm): return OY + (BH - mm) * S

W, H = 2300, 2300
img = Image.new("RGB", (W, H), "#fbfaf7")
d = ImageDraw.Draw(img)
d.text((46, 24), "Solder-side wiring — point-to-point solid wire, no DuPont jumpers", font=font(34, True), fill="#111")
d.text((46, 74), "Drawn as if looking through the board from the component side, so left and right match the component-side layout.", font=font(20), fill="#333")
d.text((46, 104), "Flipper pin 1 stays on the left. If you flip the board over to solder, left and right swap: match wires by pin name.", font=font(20), fill="#333")
d.text((46, 134), "USB-C ends are up. The module LEFT header (GPIO15–18) is on the viewer's right of each ESP32 footprint.", font=font(20), fill="#333")

d.rounded_rectangle((X(0), Y(BH), X(BW), Y(0)), radius=10, fill="#245c3c", outline="#0f3d25", width=3)
cols, rows = 34, 54
mx = (BW - (cols - 1) * 2.54) / 2
my = (BH - (rows - 1) * 2.54) / 2
for c in range(cols):
    for r in range(rows):
        px, py = X(mx + c * 2.54), Y(my + r * 2.54)
        d.ellipse((px - 3, py - 3, px + 3, py + 3), fill="#cbb98a", outline="#6f5e38")

def pin_x(n):
    base = (BW - 58.42) / 2
    if n <= 8:
        return base + (n - 1) * 2.54
    return base + 35.56 + (n - 9) * 2.54

hy = 5.0
esp_bottom = 24.0
esp_top = esp_bottom + 62.74
A_left, B_left = 7.0, 57.6

def dashed_rect(x0, y0, x1, y1, color):
    pts = [(X(x0), Y(y1)), (X(x1), Y(y1)), (X(x1), Y(y0)), (X(x0), Y(y0)), (X(x0), Y(y1))]
    for i in range(4):
        xA, yA = pts[i]
        xB, yB = pts[i + 1]
        length = ((xB - xA) ** 2 + (yB - yA) ** 2) ** 0.5
        n = max(1, int(length / 16))
        for k in range(n):
            if k % 2:
                continue
            t0, t1 = k / n, min(1, (k + 1) / n)
            d.line((xA + (xB - xA) * t0, yA + (yB - yA) * t0, xA + (xB - xA) * t1, yA + (yB - yA) * t1), fill=color, width=3)

for xl, nm in ((A_left, "ESP32-S3 A"), (B_left, "ESP32-S3 B")):
    dashed_rect(xl, esp_bottom, xl + 25.4, esp_top, "#fde68a")
    d.text((X(xl + 12.7), Y((esp_top + esp_bottom) / 2 + 8)), nm, font=font(20, True), fill="#fef3c7", anchor="mm")
    d.text((X(xl + 12.7), Y(esp_top - 4)), "USB-C end", font=font(14, True), fill="#fef3c7", anchor="mm")
    d.text((X(xl + 12.7), Y(esp_bottom + 3.2)), "antenna end", font=font(14, True), fill="#fef3c7", anchor="mm")

right_pins = ["GND", "TX", "RX", "1", "2", "42", "41", "40", "39", "38", "37", "36", "35", "0", "45", "48", "47", "21", "20", "19", "GND", "GND"]
left_pins = ["3V3", "3V3", "RST", "4", "5", "6", "7", "15", "16", "17", "18", "8", "3", "46", "9", "10", "11", "12", "13", "14", "5V", "GND"]

def esp_pin(xleft, header, i):
    lh_view = xleft + 1.27
    rh_view = xleft + 1.27 + 22.86
    yy = esp_bottom + 4.7 + (i - 1) * 2.54
    if header == "R":
        return lh_view, yy
    return rh_view, yy

for xl in (A_left, B_left):
    for i in range(1, 23):
        for header in ("R", "L"):
            x, y = esp_pin(xl, header, i)
            px, py = X(x), Y(y)
            d.ellipse((px - 4.5, py - 4.5, px + 4.5, py + 4.5), fill="#e5e7eb", outline="#111")

C = {"gnd": "#111111", "ftx": "#d97706", "frx": "#2563eb", "ab": "#7c3aed", "ba": "#0f766e"}

def dot(x, y, color, r=7):
    px, py = X(x), Y(y)
    d.ellipse((px - r, py - r, px + r, py + r), fill=color, outline="white", width=2)

def poly(points, color, width=5):
    d.line([(X(x), Y(y)) for x, y in points], fill=color, width=width, joint="curve")

for n in range(1, 19):
    px, py = X(pin_x(n)), Y(hy)
    d.rectangle((px - 5, py - 5, px + 5, py + 5), fill="#f3f4f6", outline="#111")
    d.text((px, Y(hy) + 20), str(n), font=font(14, True), fill="white", anchor="ma")

# ground bus
gy = 13.5
poly([(pin_x(8), hy), (pin_x(8), gy), (pin_x(18), gy), (pin_x(18), hy)], C["gnd"], 5)
poly([(pin_x(11), hy), (pin_x(11), gy)], C["gnd"], 5)
for n in (8, 11, 18):
    dot(pin_x(n), hy, "#f8fafc", 6)
    dot(pin_x(n), gy, C["gnd"], 5)

ax, ay = esp_pin(A_left, "L", 22)   # viewer right of A, USB end
bx, by = esp_pin(B_left, "R", 21)   # viewer left of B, USB end
poly([(ax, ay), (ax + 3.4, ay), (ax + 3.4, gy)], C["gnd"], 5)
dot(ax, ay, "#f8fafc", 6)
poly([(bx, by), (bx - 3.2, by), (bx - 3.2, gy)], C["gnd"], 5)
dot(bx, by, "#f8fafc", 6)
poly([(ax + 3.4, gy), (bx - 3.2, gy)], C["gnd"], 5)

# Flipper TX 13 -> A GPIO16 L9
tx, ty = esp_pin(A_left, "L", 9)
poly([(pin_x(13), hy), (pin_x(13), 17.2), (tx + 2.4, 17.2), (tx + 2.4, ty), (tx, ty)], C["ftx"], 5)
dot(pin_x(13), hy, C["ftx"])
dot(tx, ty, C["ftx"])

# A GPIO15 L8 -> Flipper RX 14
rx, ry = esp_pin(A_left, "L", 8)
poly([(pin_x(14), hy), (pin_x(14), 19.4), (rx + 4.8, 19.4), (rx + 4.8, ry), (rx, ry)], C["frx"], 5)
dot(pin_x(14), hy, C["frx"])
dot(rx, ry, C["frx"])

# A GPIO17 L10 -> B GPIO18 L11, across above the modules
a17x, a17y = esp_pin(A_left, "L", 10)
b18x, b18y = esp_pin(B_left, "L", 11)
poly([(a17x, a17y), (a17x + 2.0, a17y), (a17x + 2.0, 98), (b18x + 3.6, 98), (b18x + 3.6, b18y), (b18x, b18y)], C["ab"], 5)
dot(a17x, a17y, C["ab"])
dot(b18x, b18y, C["ab"])

# B GPIO17 L10 -> A GPIO18 L11
b17x, b17y = esp_pin(B_left, "L", 10)
a18x, a18y = esp_pin(A_left, "L", 11)
poly([(b17x, b17y), (b17x + 6.2, b17y), (b17x + 6.2, 106), (a18x + 5.4, 106), (a18x + 5.4, a18y), (a18x, a18y)], C["ba"], 5)
dot(b17x, b17y, C["ba"])
dot(a18x, a18y, C["ba"])

def tag(x, y, text, color, anchor="lm"):
    px, py = X(x), Y(y)
    tw = d.textlength(text, font=font(16, True))
    if anchor == "rm":
        box = (px - tw - 8, py - 13, px + 4, py + 13)
        tx = px - 4
    else:
        box = (px - 4, py - 13, px + tw + 8, py + 13)
        tx = px
    d.rounded_rectangle(box, radius=4, fill="#fffdf8", outline=color, width=2)
    d.text((tx, py), text, font=font(16, True), fill=color, anchor=anchor)

# labels placed in open areas, off the wires
tag(8, 112, "B GPIO17 → A GPIO18", C["ba"])
tag(8, 94, "A GPIO17 → B GPIO18", C["ab"])
tag(36, 15.6, "GROUND BUS", "#111")
tag(8, 20.6, "Flipper TX 13 → A GPIO16", C["ftx"])
tag(66, 9.6, "A GPIO15 → Flipper RX 14", C["frx"])

# pin name callouts near used socket pins
def call(x, y, text, color, dx, dy):
    px, py = X(x) + dx, Y(y) + dy
    tw = d.textlength(text, font=font(13, True))
    d.rounded_rectangle((px - tw/2 - 3, py - 9, px + tw/2 + 3, py + 9), radius=3, fill="#fffdf8", outline=color, width=1)
    d.text((px, py), text, font=font(13, True), fill=color, anchor="mm")

call(ax, ay, "A GND L22", "#111111", -8, -18)
call(bx, by, "B GND R21", "#111111", 0, -18)
call(tx, ty, "A 16", C["ftx"], -28, 0)
call(rx, ry, "A 15", C["frx"], -28, 0)
call(a17x, a17y, "A 17", C["ab"], -28, 0)
call(a18x, a18y, "A 18", C["ba"], -28, 0)
call(b17x, b17y, "B 17", C["ba"], -26, 0)
call(b18x, b18y, "B 18", C["ab"], -26, 0)

rx0 = X(BW) + 56
items = [
    ("Solder these joints", True, "#111"),
    ("Black: ground bus. Flipper pins 8, 11, 18", False, "#111"),
    ("to A GND (module left pin 22) and", False, "#111"),
    ("B GND (module right pin 21).", False, "#111"),
    ("Orange: Flipper TX pin 13 to A GPIO16", False, C["ftx"]),
    ("(module left pin 9).", False, C["ftx"]),
    ("Blue: A GPIO15 (module left pin 8)", False, C["frx"]),
    ("to Flipper RX pin 14.", False, C["frx"]),
    ("Purple: A GPIO17 (left pin 10) to", False, C["ab"]),
    ("B GPIO18 (left pin 11).", False, C["ab"]),
    ("Teal: B GPIO17 (left pin 10) to", False, C["ba"]),
    ("A GPIO18 (left pin 11).", False, C["ba"]),
    ("", False, "#111"),
    ("How to solder the wires", True, "#111"),
    ("Use 22 AWG solid-core insulated wire.", False, "#111"),
    ("Strip about 3 mm. Solder the wire to", False, "#111"),
    ("the same pad as the socket or header pin.", False, "#111"),
    ("Run each wire flat on the solder side.", False, "#111"),
    ("Do not bridge neighboring pads.", False, "#111"),
    ("", False, "#111"),
    ("Leave unconnected", True, "#111"),
    ("Flipper pin 1 (5V) and pin 9 (3V3).", False, "#b91c1c"),
    ("ESP32 3V3, 5V, TX, RX.", False, "#b91c1c"),
    ("GPIO35, GPIO36 and GPIO37 (PSRAM).", False, "#b91c1c"),
    ("", False, "#111"),
    ("DuPont wires are not needed.", True, "#111"),
    ("Soldered solid wire replaces them.", False, "#111"),
    ("A 10 cm DuPont kit is only useful", False, "#111"),
    ("for a temporary test before soldering.", False, "#111"),
    ("", False, "#111"),
    ("Dashed outlines are the ESP32 boards", False, "#111"),
    ("on the other side, in female headers.", False, "#111"),
]
yy = 280
for t, b, col in items:
    d.text((rx0, yy), t, font=font(20, b), fill=col)
    yy += 30

img.save("/workspace/flipper-boards/plan/layout-solder.png")
print("solder", img.size)
