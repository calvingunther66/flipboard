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

W, H = 2850, 2460
img = Image.new("RGB", (W, H), "#fbfaf7")
d = ImageDraw.Draw(img)

d.text((42, 22), "Solder-side wiring — one horizontal LoRa32 V3, linked to ESP32-S3 A and B", font=font(32, True), fill="#111")
d.text((42, 68), "Drawn as if looking through the board from the component side, so left and right match the component-side layout.", font=font(19), fill="#333")
d.text((42, 96), "If you flip the board over to solder, left and right swap: match wires by pin name, not by which side looks left.", font=font(19), fill="#333")
d.text((42, 124), "ESP32 USB-C ends are down. The one LoRa board is horizontal, USB-C left. Its UARTs go to ESP32-S3 A GPIO6/GPIO7 and ESP32-S3 B GPIO6/GPIO7.", font=font(19), fill="#333")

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
lora_left = 19.9
lora_len = 50.2
lora_w = 25.5
lora_right = lora_left + lora_len
lora_bottom = 104.0
lora_top = lora_bottom + lora_w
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

dashed_rect(lora_left, lora_bottom, lora_right, lora_top, "#fdba74")
d.text((X(lora_left + 25), Y((lora_top + lora_bottom) / 2 + 1.5)), "LoRa, horizontal", font=font(18, True), fill="#ffedd5", anchor="mm")
d.text((X(lora_left + 6.5), Y(lora_bottom + 3.2)), "USB-C", font=font(13, True), fill="#ffedd5", anchor="mm")
d.text((X(lora_right - 6.5), Y(lora_bottom + 3.2)), "antenna", font=font(13, True), fill="#ffedd5", anchor="mm")
d.text((X(lora_left + 25), Y(lora_top - 2.2)), "J3 top", font=font(12, True), fill="#ffedd5", anchor="mm")
d.text((X(lora_left + 25), Y(lora_bottom + 2.2)), "J2 bottom", font=font(12, True), fill="#ffedd5", anchor="mm")

def esp_pin(xleft, header, i):
    lh_view = xleft + 1.27
    rh_view = xleft + 1.27 + 22.86
    yy = esp_top - 4.7 - (i - 1) * 2.54
    if header == "L":
        return lh_view, yy
    return rh_view, yy

def lora_pin(header, i):
    xx = lora_left + 2.6 + (i - 1) * 2.54
    yy = (lora_top - inset) if header == "J3" else (lora_bottom + inset)
    return xx, yy

for xl in (A_left, B_left):
    for i in range(1, 23):
        for header in ("R", "L"):
            x, y = esp_pin(xl, header, i)
            px, py = X(x), Y(y)
            d.ellipse((px - 4, py - 4, px + 4, py + 4), fill="#e5e7eb", outline="#111")

for i in range(1, 19):
    for header in ("J2", "J3"):
        x, y = lora_pin(header, i)
        px, py = X(x), Y(y)
        d.ellipse((px - 4, py - 4, px + 4, py + 4), fill="#e5e7eb", outline="#111")

C = {
    "gnd": "#111111", "ftx": "#d97706", "frx": "#2563eb", "ab": "#7c3aed", "ba": "#0f766e",
    "atx": "#be185d", "arx": "#0284c7", "btx": "#a16207", "brx": "#15803d",
    "p5": "#dc2626", "pab": "#ea580c",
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

# ground bus
gy = 13.5
poly([(pin_x(8), hy), (pin_x(8), gy), (pin_x(18), gy), (pin_x(18), hy)], C["gnd"], 5)
poly([(pin_x(11), hy), (pin_x(11), gy)], C["gnd"], 5)
for n in (8, 11, 18):
    dot(pin_x(n), hy, "#f8fafc", 6)
    dot(pin_x(n), gy, C["gnd"], 5)

ax, ay = esp_pin(A_left, "L", 22)
bx, by = esp_pin(B_left, "R", 21)
poly([(ax, ay), (5.4, ay), (5.4, gy)], C["gnd"], 5)
dot(ax, ay, "#f8fafc", 6)
poly([(bx, by), (85.2, by), (85.2, gy)], C["gnd"], 5)
dot(bx, by, "#f8fafc", 6)
poly([(5.4, gy), (85.2, gy)], C["gnd"], 5)


# LoRa UART: A GPIO6 (left pin 6) TX -> LoRa GPIO5 (J3 pin 16), top row.
# A GPIO7 (left pin 7) RX <- LoRa GPIO4 (J3 pin 15), top row.
# Cross A to the center gap, go up the center gap, across above the LoRa board, and down onto the top row.
a6x, a6y = esp_pin(A_left, "L", 6)
a7x, a7y = esp_pin(A_left, "L", 7)
l5x, l5y = lora_pin("J3", 16)
l4x, l4y = lora_pin("J3", 15)
poly([(a6x, a6y), (14.8, a6y), (14.8, 137.2), (l5x, 137.2), (l5x, l5y)], C["atx"], 5)
poly([(a7x, a7y), (16.8, a7y), (16.8, 135.0), (l4x, 135.0), (l4x, l4y)], C["arx"], 5)
dot(a6x, a6y, C["atx"])
dot(l5x, l5y, C["atx"])
dot(a7x, a7y, C["arx"])
dot(l4x, l4y, C["arx"])


# B UART: B GPIO6 (left pin 6) TX -> LoRa GPIO7 (J3 pin 18), top row.
# LoRa GPIO6 (J3 pin 17) TX -> B GPIO7 (left pin 7) RX.
b6x, b6y = esp_pin(B_left, "L", 6)
b7x, b7y = esp_pin(B_left, "L", 7)
l7x, l7y = lora_pin("J3", 18)
l6x, l6y = lora_pin("J3", 17)
poly([(b6x, b6y), (54.6, b6y), (54.6, 133.0), (l7x, 133.0), (l7x, l7y)], C["btx"], 5)
poly([(b7x, b7y), (52.6, b7y), (52.6, 131.2), (l6x, 131.2), (l6x, l6y)], C["brx"], 5)
dot(b6x, b6y, C["btx"])
dot(l7x, l7y, C["btx"])
dot(b7x, b7y, C["brx"])
dot(l6x, l6y, C["brx"])

# Power: Flipper pin 1 (5V) to the one LoRa 5V, J2 pin 2, on the bottom row.
# Up the center gap, then left below the LoRa board, then up to J2 pin 2.
p1x = pin_x(1)
lvx, lvy = lora_pin("J2", 2)
poly([(p1x, hy), (p1x, 9.0), (45.0, 9.0), (45.0, 99.5), (lvx, 99.5), (lvx, lvy)], C["p5"], 5)
dot(p1x, hy, C["p5"])
dot(lvx, lvy, C["p5"])

# Ground: LoRa GND, J2 pin 1, down to a run below the board, left to the left ground riser.
lgx, lgy = lora_pin("J2", 1)
poly([(5.4, gy), (5.4, 97.0), (lgx, 97.0), (lgx, lgy)], C["gnd"], 4)
dot(lgx, lgy, "#f8fafc", 6)
# Power: ESP32-S3 A 5V L21 to ESP32-S3 B 5V L21, along the bottom, above the ground bus.
a5x, a5y = esp_pin(A_left, "L", 21)
b5x, b5y = esp_pin(B_left, "L", 21)
poly([(a5x, a5y), (6.3, a5y), (6.3, 21.4), (55.6, 21.4), (55.6, b5y), (b5x, b5y)], C["pab"], 5)
dot(a5x, a5y, C["pab"])
dot(b5x, b5y, C["pab"])


def tag(x, y, text, color):
    px, py = X(x), Y(y)
    tw = d.textlength(text, font=font(14, True))
    d.rounded_rectangle((px - 4, py - 12, px + tw + 8, py + 12), radius=4, fill="#fffdf8", outline=color, width=2)
    d.text((px, py), text, font=font(14, True), fill=color, anchor="lm")

tag(36.5, 60.0, "A GPIO1 → B GPIO18", C["ab"])
tag(36.5, 56.4, "B GPIO17 → A GPIO2", C["ba"])
tag(28, 11.2, "GROUND BUS", "#111")
tag(8.2, 48, "Flipper TX 13 → A 16", C["ftx"])
tag(8.2, 44, "A 15 → Flipper RX 14", C["frx"])
tag(20.0, 76.5, "A GPIO6 → LoRa GPIO5", C["atx"])
tag(20.0, 73.0, "LoRa GPIO4 → A GPIO7", C["arx"])
tag(47.0, 99.5, "Flipper 5V pin 1 → LoRa 5V", C["p5"])
tag(22, 19.2, "A 5V → B 5V", C["pab"])
tag(12.0, 26.4, "USB-C power on A only", "#111")
tag(6.0, 100.5, "GND → LoRa J2-1", "#111")

rx0 = X(BW) + 48
items = [
    ("Keep these joints", True, "#111"),
    ("Black: ground bus. Flipper pins 8, 11, 18", False, "#111"),
    ("to A GND (module left pin 22) and", False, "#111"),
    ("B GND (module right pin 21), and up", False, "#111"),
    ("the left edge to LoRa GND, J2 pin 1.", False, "#111"),
    ("Orange: Flipper TX pin 13 to A GPIO16.", False, C["ftx"]),
    ("Blue: A GPIO15 to Flipper RX pin 14.", False, C["frx"]),
    ("Purple: A GPIO1 (right pin 4) to", False, C["ab"]),
    ("B GPIO18 (left pin 11).", False, C["ab"]),
    ("Teal: B GPIO17 (left pin 10) to", False, C["ba"]),
    ("A GPIO2 (right pin 5).", False, C["ba"]),
    ("", False, "#111"),
    ("LoRa joints, to ESP32-S3 A and ESP32-S3 B", True, "#111"),
    ("Pink: A GPIO6 (left pin 6) to", False, C["atx"]),
    ("LoRa GPIO5 (J3 pin 16, top row).", False, C["atx"]),
    ("Cyan: LoRa GPIO4 (J3 pin 15, top row) to", False, C["arx"]),
    ("A GPIO7 (left pin 7).", False, C["arx"]),
    ("Olive: B GPIO6 (left pin 6) to", False, C["btx"]),
    ("LoRa GPIO7 (J3 pin 18, top row).", False, C["btx"]),
    ("Green: LoRa GPIO6 (J3 pin 17, top row) to", False, C["brx"]),
    ("B GPIO7 (left pin 7).", False, C["brx"]),
    ("", False, "#111"),
    ("Power joints", True, "#111"),
    ("Red: Flipper pin 1 (5V) to the one", False, C["p5"]),
    ("LoRa 5V (J2 pin 2, bottom row).", False, C["p5"]),
    ("Dark orange: ESP32-S3 A 5V (left pin 21)", False, C["pab"]),
    ("to ESP32-S3 B 5V (left pin 21).", False, C["pab"]),
    ("The one USB-C power cable plugs into", False, "#111"),
    ("ESP32-S3 A only.", False, "#111"),
    ("", False, "#111"),
    ("How to solder", True, "#111"),
    ("Use 22 AWG solid-core insulated wire.", False, "#111"),
    ("Strip about 3 mm. Solder to the same", False, "#111"),
    ("pad as the socket or header pin.", False, "#111"),
    ("Keep wires flat. Do not bridge pads.", False, "#111"),
    ("Where two insulated wires cross, they", False, "#111"),
    ("do not join. A colored dot is a joint.", False, "#111"),
    ("", False, "#111"),
    ("Leave unconnected", True, "#111"),
    ("Flipper pin 9 (3V3).", False, "#b91c1c"),
    ("ESP32 3V3, TX, RX, GPIO13, GPIO14.", False, "#b91c1c"),
    ("A GPIO17 and A GPIO18.", False, "#b91c1c"),
    ("ESP32 GPIO35, GPIO36, GPIO37.", False, "#b91c1c"),
    ("LoRa 3V3, Ve, GPIO43, GPIO44.", False, "#b91c1c"),
    ("Do not plug USB into B or the LoRa", False, "#b91c1c"),
    ("board while its 5V feed is connected.", False, "#b91c1c"),
    ("", False, "#111"),
    ("Dashed outlines are the boards on", False, "#111"),
    ("the other side, in female headers.", False, "#111"),
    ("The LoRa board is horizontal:", False, "#111"),
    ("USB-C left, antenna end right.", False, "#111"),
]
yy = 230
for t, b, col in items:
    d.text((rx0, yy), t, font=font(18, b), fill=col)
    yy += 28

img.save("/workspace/flipboard/hardware/plan-lora-single/layout-solder.png")
print("solder", img.size)
