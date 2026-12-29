from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

F = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(n, b=False):
    return ImageFont.truetype(FB if b else F, n)

W, H = 2800, 2500
img = Image.new("RGB", (W, H), "white")
d = ImageDraw.Draw(img)

C_GND = "#111111"
C_FTX = "#d97706"
C_FRX = "#2563eb"
C_AB = "#7c3aed"
C_BA = "#0f766e"
C_ATX = "#be185d"
C_ARX = "#0284c7"
C_BTX = "#a16207"
C_BRX = "#15803d"
C_NC = "#9ca3af"

d.text((46, 22), "Electrical schematic — two ESP32-S3 boards and one LoRa32 V3 on the Flipper Zero perfboard", font=font(32, True), fill="#111")
d.text((46, 68), "Jumper JP1 on: Flipper pin 1 powers all three boards. Jumper JP1 off: USB-C on A powers A and B, Flipper pin 1 powers the LoRa board.", font=font(20), fill="#333")

def wire(points, color, width=5):
    d.line(points, fill=color, width=width, joint="curve")

# Flipper
fx0, fy0, fx1 = 40, 150, 380
flip = [
    (1, "5V", "p5"), (2, "PA7", "nc"), (3, "PA6", "nc"), (4, "PA4", "nc"),
    (5, "PB3", "nc"), (6, "PB2", "nc"), (7, "PC3", "nc"), (8, "GND", "gnd"),
    (9, "3V3", "nc"), (10, "SWC", "nc"), (11, "GND", "gnd"), (12, "SWDIO", "nc"),
    (13, "TX", "tx"), (14, "RX", "rx"), (15, "PC1", "nc"), (16, "PC0", "nc"),
    (17, "PB14", "nc"), (18, "GND", "gnd"),
]
pin_y = {}
y = fy0 + 92
for n, name, kind in flip:
    if n == 9:
        y += 32
    pin_y[n] = y
    y += 44
fy1 = y + 8
d.rounded_rectangle((fx0, fy0, fx1, fy1), radius=16, outline="#111", width=3, fill="#f8fafc")
d.text((fx0+16, fy0+14), "Flipper Zero GPIO", font=font(25, True), fill="#111")
d.text((fx0+16, fy0+50), "8-pin group: pins 1–8", font=font(16), fill="#555")
d.text((fx0+16, pin_y[9]-32), "10-pin group: pins 9–18", font=font(16), fill="#555")
for n, name, kind in flip:
    yy = pin_y[n]
    col = {"gnd": C_GND, "tx": C_FTX, "rx": C_FRX, "nc": "#6b7280", "p5": "#dc2626"}[kind]
    d.ellipse((fx1-11, yy-9, fx1+7, yy+9), fill=col if kind != "nc" else "#e5e7eb", outline="#111")
    d.text((fx1-32, yy), f"{n}   {name}", font=font(20, kind != "nc"), fill=col, anchor="rm")
    if kind == "nc":
        d.text((fx1+14, yy), "NC", font=font(14), fill=C_NC, anchor="lm")

left_pins = ["3V3","3V3","RST","4","5","6","7","15","16","17","18","8","3","46","9","10","11","12","13","14","5V","GND"]
right_pins = ["GND","TX","RX","1","2","42","41","40","39","38","37","36","35","0","45","48","47","21","20","19","GND","GND"]

def esp(x0, title, sub, used):
    bw = 520
    x1 = x0 + bw
    y0 = 150
    row_h = 36
    top = y0 + 108
    y1 = top + 22*row_h + 12
    d.rounded_rectangle((x0, y0, x1, y1), radius=16, outline="#111", width=3, fill="#f8fafc")
    d.text((x0+bw/2, y0+14), title, font=font(24, True), fill="#111", anchor="ma")
    d.text((x0+bw/2, y0+48), sub, font=font(16), fill="#555", anchor="ma")
    d.text((x0+bw/2, y0+72), "Pin 1 is the antenna end, now the top. USB-C is the bottom.", font=font(15), fill="#555", anchor="ma")
    d.text((x0+16, top-22), "Left header (L)", font=font(15, True), fill="#333")
    d.text((x1-16, top-22), "Right header (R)", font=font(15, True), fill="#333", anchor="ra")
    pos = {}
    for i in range(22):
        yy = top + i*row_h + row_h/2
        pos[("L", i+1)] = (x0, yy)
        pos[("R", i+1)] = (x1, yy)
        lu, ru = ("L", i+1) in used, ("R", i+1) in used
        d.rectangle((x0-8, yy-8, x0+8, yy+8), fill=used.get(("L", i+1), "#e5e7eb"), outline="#111")
        d.rectangle((x1-8, yy-8, x1+8, yy+8), fill=used.get(("R", i+1), "#e5e7eb"), outline="#111")
        d.text((x0+16, yy), f"L{i+1}   {left_pins[i]}", font=font(17, lu), fill="#111" if lu else "#4b5563", anchor="lm")
        d.text((x1-16, yy), f"{right_pins[i]}   R{i+1}", font=font(17, ru), fill="#111" if ru else "#4b5563", anchor="rm")
    return pos, x0, x1, y1

usedA = {("L", 8): C_FRX, ("L", 9): C_FTX, ("L", 6): C_ATX, ("L", 7): C_ARX, ("R", 4): C_AB, ("R", 5): C_BA, ("L", 21): "#ea580c", ("L", 22): "#f3f4f6"}
usedB = {("L", 10): C_BA, ("L", 11): C_AB, ("L", 6): C_BTX, ("L", 7): C_BRX, ("L", 21): "#ea580c", ("R", 21): "#f3f4f6"}
posA, ax0, ax1, ay1 = esp(520, "ESP32-S3 A", "Flipper link, link to B, and link to the one LoRa board", usedA)
posB, bx0, bx1, by1 = esp(1220, "ESP32-S3 B", "Link to A, passive survey, and direct link to the LoRa board.", usedB)

j2 = ["GND","5V","Ve","Ve","44","43","RST","0","36","35","34","33","47","48","26","21","20","19"]
j3 = ["GND","3V3","3V3","37","46","45","42","41","40","39","38","1","2","3","4","5","6","7"]

def lora(x0, y0, title, used):
    bw = 520
    x1 = x0 + bw
    row_h = 34
    top = y0 + 100
    y1 = top + 18*row_h + 28
    d.rounded_rectangle((x0, y0, x1, y1), radius=16, outline="#111", width=3, fill="#fffbeb")
    d.text((x0+bw/2, y0+12), title, font=font(24, True), fill="#111", anchor="ma")
    d.text((x0+bw/2, y0+44), "Heltec WiFi LoRa 32 V3 style · SX1262 · USB-C", font=font(15), fill="#555", anchor="ma")
    d.text((x0+bw/2, y0+66), "Pin map drawn USB-C end up. Mounted horizontal, USB-C left.", font=font(14), fill="#555", anchor="ma")
    d.text((x0+16, top-20), "J2 (bottom row when mounted)", font=font(14, True), fill="#333")
    d.text((x1-16, top-20), "J3 (top row when mounted)", font=font(14, True), fill="#333", anchor="ra")
    pos = {}
    for i in range(18):
        yy = top + i*row_h + row_h/2
        pos[("J2", i+1)] = (x0, yy)
        pos[("J3", i+1)] = (x1, yy)
        d.rectangle((x0-8, yy-8, x0+8, yy+8), fill=used.get(("J2", i+1), "#e5e7eb"), outline="#111")
        d.rectangle((x1-8, yy-8, x1+8, yy+8), fill=used.get(("J3", i+1), "#e5e7eb"), outline="#111")
        lu = ("J2", i+1) in used
        ru = ("J3", i+1) in used
        d.text((x0+16, yy), f"{i+1}   {j2[i]}", font=font(16, lu), fill="#111" if lu else "#4b5563", anchor="lm")
        d.text((x1-16, yy), f"{j3[i]}   {i+1}", font=font(16, ru), fill="#111" if ru else "#4b5563", anchor="rm")
    d.text((x0+bw/2, y1-8), "antenna end, IPEX, at the bottom here (right end when mounted)", font=font(13, True), fill="#555", anchor="md")
    return pos, x0, x1, y1

ly0 = ay1 + 150
posLA, lax0, lax1, lay1 = lora(520, ly0, "LoRa32 V3, linked to A and B", {("J3", 15): C_ARX, ("J3", 16): C_ATX, ("J3", 17): C_BRX, ("J3", 18): C_BTX, ("J2", 1): "#f3f4f6", ("J2", 2): "#dc2626"})
# Second LoRa board removed.

# Flipper TX
yy = pin_y[13]
px, py = posA[("L", 9)]
wire([(fx1+7, yy), (450, yy), (450, py), (px-8, py)], C_FTX, 5)

yy = pin_y[14]
px, py = posA[("L", 8)]
wire([(fx1+7, yy), (478, yy), (478, py), (px-8, py)], C_FRX, 5)

# A GPIO1, module right pin 4, faces B. B GPIO18 is module left pin 11.
px, py = posA[("R", 4)]
qx, qy = posB[("L", 11)]
wire([(px+8, py), (1090, py), (1090, qy), (qx-8, qy)], C_AB, 5)


qx, qy = posB[("L", 10)]
px, py = posA[("R", 5)]
wire([(qx-8, qy), (1155, qy), (1155, py), (px+8, py)], C_BA, 5)


# LoRa links in the gap between ESP32 and LoRa, dropping from ESP left pins to LoRa right pins.
# A GPIO6 L6 -> LoRa GPIO5 J3-16
px, py = posA[("L", 6)]
qx, qy = posLA[("J3", 16)]
wire([(px-8, py), (468, py), (468, ay1+78), (lax1+36, ay1+78), (lax1+36, qy), (qx+8, qy)], C_ATX, 5)

qx, qy = posLA[("J3", 15)]
px, py = posA[("L", 7)]
wire([(qx+8, qy), (lax1+64, qy), (lax1+64, ay1+108), (444, ay1+108), (444, py), (px-8, py)], C_ARX, 5)


# labels in the gap, centered under each ESP
d.text(((ax0+ax1)/2, ay1+62), "Pink: A GPIO6 (L6) TX → LoRa GPIO5 (J3-16) RX", font=font(15, True), fill=C_ATX, anchor="ma")
d.text(((ax0+ax1)/2, ay1+116), "Cyan: LoRa GPIO4 (J3-15) TX → A GPIO7 (L7) RX", font=font(15, True), fill=C_ARX, anchor="ma")


# B GPIO6 L6 TX -> LoRa GPIO7 J3-18
px, py = posB[("L", 6)]
qx, qy = posLA[("J3", 18)]
wire([(px-8, py), (bx0-28, py), (bx0-28, ay1+140), (lax1+92, ay1+140), (lax1+92, qy), (qx+8, qy)], C_BTX, 5)

# LoRa GPIO6 J3-17 TX -> B GPIO7 L7 RX
qx, qy = posLA[("J3", 17)]
px, py = posB[("L", 7)]
wire([(qx+8, qy), (lax1+118, qy), (lax1+118, ay1+168), (bx0-52, ay1+168), (bx0-52, py), (px-8, py)], C_BRX, 5)
d.text(((bx0+bx1)/2, ay1+150), "Olive: B GPIO6 (L6) TX → LoRa GPIO7 (J3-18) RX", font=font(15, True), fill=C_BTX, anchor="ma")
d.text(((bx0+bx1)/2, ay1+178), "Green: LoRa GPIO6 (J3-17) TX → B GPIO7 (L7) RX", font=font(15, True), fill=C_BRX, anchor="ma")

# Power: Flipper pin 1 5V to the one LoRa 5V pin (J2 pin 2).
C_P5 = "#dc2626"
C_PAB = "#ea580c"
yy = pin_y[1]
wire([(fx1+7, yy), (fx1+48, yy), (fx1+48, 128)], C_P5, 5)
la5x, la5y = posLA[("J2", 2)]
wire([(fx1+48, 128), (lax0-30, 128), (lax0-30, la5y), (la5x-8, la5y)], C_P5, 5)


# Power: A 5V L21 to B 5V L21
px, py = posA[("L", 21)]
qx, qy = posB[("L", 21)]
wire([(px-8, py), (414, py), (414, ay1+18), (1188, ay1+18), (1188, qy), (qx-8, qy)], C_PAB, 5)
# JP1: removable jumper between the two 5V nets
jy, j1, j2x = ay1+42, 560, 610
wire([(lax0-30, jy), (j1, jy)], C_P5, 5)
wire([(j2x, jy), (j2x+40, jy), (j2x+40, ay1+18)], C_PAB, 5)
for x, yy, c in ((lax0-30, jy, C_P5), (j2x+40, ay1+18, C_PAB)):
    d.ellipse((x-7, yy-7, x+7, yy+7), fill=c)
d.rounded_rectangle((j1-15, jy-14, j2x+15, jy+14), radius=5, outline="#111", width=2, fill="white")
d.line((j1, jy, j2x, jy), fill="#111", width=3)
for x, c in ((j1, C_P5), (j2x, C_PAB)):
    d.ellipse((x-8, jy-8, x+8, jy+8), fill=c, outline="#111")
d.text((j2x+54, jy), "JP1 jumper. ON: Flipper powers all. OFF: USB-C on A.", font=font(14, True), fill="#111", anchor="lm")

# Ground
gy = lay1 + 46
for n in (8, 11, 18):
    yy = pin_y[n]
    wire([(fx1+7, yy), (fx1+26, yy)], C_GND, 4)
wire([(fx1+26, pin_y[8]), (fx1+26, gy)], C_GND, 5)

# A ground L22 is bottom of left header, USB end. Drop left.
px, py = posA[("L", 22)]
wire([(px-8, py), (430, py), (430, gy)], C_GND, 4)
# B ground R21 right side
qx, qy = posB[("R", 21)]
wire([(qx+8, qy), (bx1+90, qy), (bx1+90, gy)], C_GND, 4)

# LoRa ground: J2 pin 1
gx, gyy = posLA[("J2", 1)]
wire([(gx-8, gyy), (lax0-14, gyy), (lax0-14, gy)], C_GND, 4)
wire([(fx1+26, gy), (bx1+90, gy)], C_GND, 6)
d.text((1400, gy+12), "COMMON GROUND — Flipper GND 8, 11, 18 · ESP32-S3 A GND L22 · ESP32-S3 B GND R21 · LoRa GND J2-1", font=font(18, True), fill=C_GND, anchor="ma")
d.text((1400, gy+40), "Any GND pin on a board is the same net. The LoRa board uses J2 pin 1 for ground.", font=font(16), fill="#444", anchor="ma")

# right notes
nx = 1860
d.rounded_rectangle((nx, 150, 2760, 980), radius=12, outline="#d1d5db", width=2, fill="#fafafa")
lines = [
    ("Wire colors", True, "#111"),
    ("Orange: Flipper TX 13 → A GPIO16 (L9)", False, C_FTX),
    ("Blue: A GPIO15 (L8) → Flipper RX 14", False, C_FRX),
    ("Purple: A GPIO1 (R4) → B GPIO18 (L11)", False, C_AB),
    ("Teal: B GPIO17 (L10) → A GPIO2 (R5)", False, C_BA),
    ("Pink: A GPIO6 (L6) → LoRa GPIO5 (J3-16)", False, C_ATX),
    ("Cyan: LoRa GPIO4 (J3-15) → A GPIO7 (L7)", False, C_ARX),
    ("Olive: B GPIO6 (L6) → LoRa GPIO7 (J3-18)", False, C_BTX),
    ("Green: LoRa GPIO6 (J3-17) → B GPIO7 (L7)", False, C_BRX),
    ("Black: common ground", False, C_GND),
    ("Red: Flipper pin 1 (5V) → JP1 pin 1 → LoRa 5V", False, "#dc2626"),
    ("Dark orange: A 5V → JP1 pin 2 → B 5V", False, "#ea580c"),
    ("", False, "#111"),
    ("Why these pins", True, "#111"),
    ("LoRa UART moved to ESP32 GPIO6 TX and GPIO7 RX.", False, "#111"),
    ("Those pins are near the antenna end, next to the", False, "#111"),
    ("LoRa board, so the old long GPIO13/14 runs go away.", False, "#111"),
    ("A-to-B moved on A to GPIO1 TX and GPIO2 RX,", False, "#111"),
    ("on the side of A that faces B. B stays GPIO17/18.", False, "#111"),
    ("LoRa GPIO4 and GPIO5 are free, not strapping", False, "#111"),
    ("pins, and sit near the antenna end. Mounted", False, "#111"),
    ("horizontal, they are on the top row (J3).", False, "#111"),
    ("Do not use LoRa GPIO43/44. Those are the", False, "#111"),
    ("CP2102 USB serial pins.", False, "#111"),
    ("The SX1262 is already wired inside the LoRa", False, "#111"),
    ("board, so the link is UART, not SPI.", False, "#111"),
]
yy = 168
for t, b, col in lines:
    d.text((nx+18, yy), t, font=font(18, b), fill=col)
    yy += 30

ny0 = gy + 78
d.rounded_rectangle((40, ny0, 2760, ny0+176), radius=12, outline="#b91c1c", width=3, fill="#fff7f7")
notes = [
    "POWER RULES",
    "1. JP1 ON: Flipper pin 1 powers all three boards. Turn on GPIO → 5V on GPIO. Never plug USB into A, B or the LoRa board while JP1 is on.",
    "2. JP1 OFF: the USB-C cable into A powers A and B. Flipper pin 1 powers only the LoRa board. Take JP1 off before plugging in the cable.",
    "3. Never connect 5V to a 3V3 pin. Leave Flipper pin 9 (3V3) unconnected. All signals are 3.3 V logic. TX goes to RX. Shared ground is required.",
    "4. To flash a board over USB, lift it out of its socket. Do not connect a battery to the LoRa board.",
    "5. Connect the 915 MHz antenna before the LoRa board gets power. Flipper pin 1 is rated 1.2 A; do not run the optional Wi-Fi transmit suite with JP1 on.",
]
for i, t in enumerate(notes):
    d.text((60, ny0+10+i*27), t, font=font(18, i==0), fill="#7f1d1d" if i==0 else "#111")

img = img.crop((0, 0, W, ny0+196))
img.save(Path(__file__).resolve().parent / "schematic.png")
print("saved", img.size, "ny0", ny0, "lay1", lay1)
