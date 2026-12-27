from PIL import Image, ImageDraw, ImageFont

F = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(n, b=False):
    return ImageFont.truetype(FB if b else F, n)

S = 12.0
BW, BH = 90.0, 150.0
OX, OY = 230, 300
def X(mm): return OX + mm * S
def Y(mm): return OY + (BH - mm) * S

W, H = 2750, 2360
img = Image.new("RGB", (W, H), "#fbfaf7")
d = ImageDraw.Draw(img)
d.text((42, 22), "Solder-side wiring — original wires plus the LoRa UART links", font=font(32, True), fill="#111")
d.text((42, 68), "Drawn as if looking through the board from the component side, so left and right match the component-side layout.", font=font(19), fill="#333")
d.text((42, 96), "If you flip the board over to solder, left and right swap: match wires by pin name, not by which side looks left.", font=font(19), fill="#333")
d.text((42, 124), "USB-C ends are up. ESP32 module left header is on the viewer's right. LoRa J3 is on the viewer's right.", font=font(19), fill="#333")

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
lora_bottom = 95.0
lora_top = 145.2
LA_left, LB_left = 7.0, 57.5
lora_w = 25.5
inset = (lora_w - 22.86) / 2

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
    d.text((X(xl + 12.7), Y((esp_top + esp_bottom) / 2 + 4)), nm, font=font(18, True), fill="#fef3c7", anchor="mm")
    d.text((X(xl + 12.7), Y(esp_top - 4)), "USB-C end", font=font(13, True), fill="#fef3c7", anchor="mm")
    d.text((X(xl + 12.7), Y(esp_bottom + 3.2)), "antenna end", font=font(13, True), fill="#fef3c7", anchor="mm")

for xl, nm in ((LA_left, "LoRa A"), (LB_left, "LoRa B")):
    dashed_rect(xl, lora_bottom, xl + lora_w, lora_top, "#fdba74")
    d.text((X(xl + lora_w / 2), Y((lora_top + lora_bottom) / 2)), nm, font=font(18, True), fill="#ffedd5", anchor="mm")
    d.text((X(xl + lora_w / 2), Y(lora_top - 4.2)), "USB-C end", font=font(13, True), fill="#ffedd5", anchor="mm")
    d.text((X(xl + lora_w / 2), Y(lora_bottom + 3.4)), "antenna end", font=font(13, True), fill="#ffedd5", anchor="mm")

def esp_pin(xleft, header, i):
    lh_view = xleft + 1.27
    rh_view = xleft + 1.27 + 22.86
    yy = esp_bottom + 4.7 + (i - 1) * 2.54
    if header == "R":
        return lh_view, yy
    return rh_view, yy

def lora_pin(xleft, header, i):
    j2x = xleft + inset
    j3x = xleft + inset + 22.86
    yy = lora_top - 2.6 - (i - 1) * 2.54
    return (j2x if header == "J2" else j3x), yy

for xl in (A_left, B_left):
    for i in range(1, 23):
        for header in ("R", "L"):
            x, y = esp_pin(xl, header, i)
            px, py = X(x), Y(y)
            d.ellipse((px - 4, py - 4, px + 4, py + 4), fill="#e5e7eb", outline="#111")

for xl in (LA_left, LB_left):
    for i in range(1, 19):
        for header in ("J2", "J3"):
            x, y = lora_pin(xl, header, i)
            px, py = X(x), Y(y)
            d.ellipse((px - 4, py - 4, px + 4, py + 4), fill="#e5e7eb", outline="#111")

C = {
    "gnd": "#111111", "ftx": "#d97706", "frx": "#2563eb", "ab": "#7c3aed", "ba": "#0f766e",
    "atx": "#be185d", "arx": "#0284c7", "btx": "#a16207", "brx": "#15803d",
}

def dot(x, y, color, r=6):
    px, py = X(x), Y(y)
    d.ellipse((px - r, py - r, px + r, py + r), fill=color, outline="white", width=2)

def poly(points, color, width=5):
    d.line([(X(x), Y(y)) for x, y in points], fill=color, width=width, joint="curve")

for n in range(1, 19):
    px, py = X(pin_x(n)), Y(hy)
    d.rectangle((px - 5, py - 5, px + 5, py + 5), fill="#f3f4f6", outline="#111")
    d.text((px, Y(hy) + 20), str(n), font=font(14, True), fill="white", anchor="ma")

# original ground bus
gy = 13.5
poly([(pin_x(8), hy), (pin_x(8), gy), (pin_x(18), gy), (pin_x(18), hy)], C["gnd"], 5)
poly([(pin_x(11), hy), (pin_x(11), gy)], C["gnd"], 5)
for n in (8, 11, 18):
    dot(pin_x(n), hy, "#f8fafc", 6)
    dot(pin_x(n), gy, C["gnd"], 5)

ax, ay = esp_pin(A_left, "L", 22)
bx, by = esp_pin(B_left, "R", 21)
poly([(ax, ay), (ax + 3.4, ay), (ax + 3.4, gy)], C["gnd"], 5)
dot(ax, ay, "#f8fafc", 6)
poly([(bx, by), (bx - 3.2, by), (bx - 3.2, gy)], C["gnd"], 5)
dot(bx, by, "#f8fafc", 6)
poly([(ax + 3.4, gy), (bx - 3.2, gy)], C["gnd"], 5)

# extend ground up the left outer margin to LoRa A J2-1, and up the right outer margin to LoRa B J3-1
la_gx, la_gy = lora_pin(LA_left, "J2", 1)
lb_gx, lb_gy = lora_pin(LB_left, "J3", 1)
poly([(pin_x(8), gy), (3.2, gy), (3.2, la_gy), (la_gx, la_gy)], C["gnd"], 4)
dot(la_gx, la_gy, "#f8fafc", 6)
poly([(pin_x(18), gy), (88.6, gy), (88.6, lb_gy), (lb_gx, lb_gy)], C["gnd"], 4)
dot(lb_gx, lb_gy, "#f8fafc", 6)

# Flipper TX 13 -> A GPIO16 L9
tx, ty = esp_pin(A_left, "L", 9)
poly([(pin_x(13), hy), (pin_x(13), 17.2), (tx + 2.4, 17.2), (tx + 2.4, ty), (tx, ty)], C["ftx"], 5)
dot(pin_x(13), hy, C["ftx"])
dot(tx, ty, C["ftx"])

rx, ry = esp_pin(A_left, "L", 8)
poly([(pin_x(14), hy), (pin_x(14), 19.4), (rx + 4.8, 19.4), (rx + 4.8, ry), (rx, ry)], C["frx"], 5)
dot(pin_x(14), hy, C["frx"])
dot(rx, ry, C["frx"])

a17x, a17y = esp_pin(A_left, "L", 10)
b18x, b18y = esp_pin(B_left, "L", 11)
poly([(a17x, a17y), (a17x + 2.0, a17y), (a17x + 2.0, 90.6), (b18x + 3.6, 90.6), (b18x + 3.6, b18y), (b18x, b18y)], C["ab"], 5)
dot(a17x, a17y, C["ab"])
dot(b18x, b18y, C["ab"])

b17x, b17y = esp_pin(B_left, "L", 10)
a18x, a18y = esp_pin(A_left, "L", 11)
poly([(b17x, b17y), (b17x + 6.2, b17y), (b17x + 6.2, 92.6), (a18x + 5.4, 92.6), (a18x + 5.4, a18y), (a18x, a18y)], C["ba"], 5)
dot(b17x, b17y, C["ba"])
dot(a18x, a18y, C["ba"])

# LoRa A: A GPIO13 L19 -> LoRa A GPIO5 J3-16, and reverse
a13x, a13y = esp_pin(A_left, "L", 19)
a14x, a14y = esp_pin(A_left, "L", 20)
la5x, la5y = lora_pin(LA_left, "J3", 16)
la4x, la4y = lora_pin(LA_left, "J3", 15)
poly([(a13x, a13y), (a13x + 2.2, a13y), (a13x + 2.2, la5y), (la5x, la5y)], C["atx"], 5)
poly([(a14x, a14y), (a14x + 4.6, a14y), (a14x + 4.6, la4y), (la4x, la4y)], C["arx"], 5)
dot(a13x, a13y, C["atx"])
dot(la5x, la5y, C["atx"])
dot(a14x, a14y, C["arx"])
dot(la4x, la4y, C["arx"])

b13x, b13y = esp_pin(B_left, "L", 19)
b14x, b14y = esp_pin(B_left, "L", 20)
lb5x, lb5y = lora_pin(LB_left, "J3", 16)
lb4x, lb4y = lora_pin(LB_left, "J3", 15)
poly([(b13x, b13y), (b13x + 2.2, b13y), (b13x + 2.2, lb5y), (lb5x, lb5y)], C["btx"], 5)
poly([(b14x, b14y), (b14x + 4.4, b14y), (b14x + 4.4, lb4y), (lb4x, lb4y)], C["brx"], 5)
dot(b13x, b13y, C["btx"])
dot(lb5x, lb5y, C["btx"])
dot(b14x, b14y, C["brx"])
dot(lb4x, lb4y, C["brx"])

def tag(x, y, text, color):
    px, py = X(x), Y(y)
    tw = d.textlength(text, font=font(14, True))
    d.rounded_rectangle((px - 4, py - 12, px + tw + 8, py + 12), radius=4, fill="#fffdf8", outline=color, width=2)
    d.text((px, py), text, font=font(14, True), fill=color, anchor="lm")

tag(40, 88.4, "A 17 → B 18", C["ab"])
tag(40, 94.2, "B 17 → A 18", C["ba"])
tag(36, 15.6, "GROUND BUS", "#111")
tag(8, 20.6, "Flipper TX 13 → A 16", C["ftx"])
tag(62, 9.4, "A 15 → Flipper RX 14", C["frx"])
tag(36.5, 112, "A 13 → LoRa A 5", C["atx"])
tag(36.5, 108, "LoRa A 4 → A 14", C["arx"])
tag(68, 120, "B 13 → LoRa B 5", C["btx"])
tag(68, 116, "LoRa B 4 → B 14", C["brx"])

rx0 = X(BW) + 48
items = [
    ("Keep these original joints", True, "#111"),
    ("Black: ground bus. Flipper pins 8, 11, 18", False, "#111"),
    ("to A GND (module left pin 22) and", False, "#111"),
    ("B GND (module right pin 21).", False, "#111"),
    ("Orange: Flipper TX pin 13 to A GPIO16.", False, C["ftx"]),
    ("Blue: A GPIO15 to Flipper RX pin 14.", False, C["frx"]),
    ("Purple: A GPIO17 to B GPIO18.", False, C["ab"]),
    ("Teal: B GPIO17 to A GPIO18.", False, C["ba"]),
    ("", False, "#111"),
    ("Add these LoRa joints", True, "#111"),
    ("Pink: A GPIO13 (left pin 19) to", False, C["atx"]),
    ("LoRa A GPIO5 (J3 pin 16).", False, C["atx"]),
    ("Cyan: LoRa A GPIO4 (J3 pin 15) to", False, C["arx"]),
    ("A GPIO14 (left pin 20).", False, C["arx"]),
    ("Brown: B GPIO13 (left pin 19) to", False, C["btx"]),
    ("LoRa B GPIO5 (J3 pin 16).", False, C["btx"]),
    ("Green: LoRa B GPIO4 (J3 pin 15) to", False, C["brx"]),
    ("B GPIO14 (left pin 20).", False, C["brx"]),
    ("Black, left edge: ground bus up to", False, "#111"),
    ("LoRa A GND, J2 pin 1.", False, "#111"),
    ("Black, right edge: ground bus up to", False, "#111"),
    ("LoRa B GND, J3 pin 1.", False, "#111"),
    ("", False, "#111"),
    ("How to solder", True, "#111"),
    ("Use 22 AWG solid-core insulated wire.", False, "#111"),
    ("Strip about 3 mm. Solder to the same", False, "#111"),
    ("pad as the socket or header pin.", False, "#111"),
    ("Keep wires flat. Do not bridge pads.", False, "#111"),
    ("", False, "#111"),
    ("Leave unconnected", True, "#111"),
    ("Flipper pin 1 (5V) and pin 9 (3V3).", False, "#b91c1c"),
    ("ESP32 3V3, 5V, TX, RX.", False, "#b91c1c"),
    ("ESP32 GPIO35, GPIO36, GPIO37.", False, "#b91c1c"),
    ("LoRa 5V, 3V3, Ve, GPIO43, GPIO44.", False, "#b91c1c"),
    ("", False, "#111"),
    ("Dashed outlines are the boards on", False, "#111"),
    ("the other side, in female headers.", False, "#111"),
]
yy = 250
for t, b, col in items:
    d.text((rx0, yy), t, font=font(18, b), fill=col)
    yy += 28

img.save("/workspace/flipper-boards/plan-lora/layout-solder.png")
print("solder", img.size)
