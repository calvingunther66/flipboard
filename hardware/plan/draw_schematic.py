
from PIL import Image, ImageDraw, ImageFont

F = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(n, b=False):
    return ImageFont.truetype(FB if b else F, n)

W, H = 2400, 1560
img = Image.new("RGB", (W, H), "white")
d = ImageDraw.Draw(img)

C_GND = "#111111"
C_FTX = "#d97706"
C_FRX = "#2563eb"
C_AB = "#7c3aed"
C_BA = "#0f766e"
C_NC = "#9ca3af"

d.text((50, 28), "Electrical schematic — two ESP32-S3 boards on a perfboard plugged into the Flipper Zero", font=font(36, True), fill="#111")
d.text((50, 80), "Only ground and four UART wires are connected. Flipper 5V (pin 1) and 3V3 (pin 9) stay unconnected. Each ESP32-S3 is powered by its own USB-C cable.", font=font(22), fill="#333")

def wire(points, color, width=5):
    d.line(points, fill=color, width=width, joint="curve")

def label(x, y, lines, color, size=18, anchor="la"):
    for i, t in enumerate(lines):
        d.text((x, y + i*(size+4)), t, font=font(size, True), fill=color, anchor=anchor)

# ---------------- Flipper ----------------
fx0, fy0, fx1 = 50, 170, 430
flip = [
    (1, "5V", "nc"), (2, "PA7", "nc"), (3, "PA6", "nc"), (4, "PA4", "nc"),
    (5, "PB3", "nc"), (6, "PB2", "nc"), (7, "PC3", "nc"), (8, "GND", "gnd"),
    (9, "3V3", "nc"), (10, "SWC", "nc"), (11, "GND", "gnd"), (12, "SWDIO", "nc"),
    (13, "TX", "tx"), (14, "RX", "rx"), (15, "PC1", "nc"), (16, "PC0", "nc"),
    (17, "PB14", "nc"), (18, "GND", "gnd"),
]
pin_y = {}
y = fy0 + 96
for n, name, kind in flip:
    if n == 9:
        y += 40
    pin_y[n] = y
    y += 48
fy1 = y + 10
d.rounded_rectangle((fx0, fy0, fx1, fy1), radius=16, outline="#111", width=3, fill="#f8fafc")
d.text((fx0+20, fy0+16), "Flipper Zero GPIO", font=font(28, True), fill="#111")
d.text((fx0+20, fy0+56), "8-pin group: pins 1–8", font=font(18), fill="#555")
d.text((fx0+20, pin_y[9]-36), "10-pin group: pins 9–18", font=font(18), fill="#555")
for n, name, kind in flip:
    yy = pin_y[n]
    col = {"gnd": C_GND, "tx": C_FTX, "rx": C_FRX, "nc": "#6b7280"}[kind]
    d.ellipse((fx1-12, yy-10, fx1+8, yy+10), fill=col if kind != "nc" else "#e5e7eb", outline="#111")
    d.text((fx1-40, yy), f"{n}   {name}", font=font(22, kind != "nc"), fill=col, anchor="rm")
    if kind == "nc":
        d.text((fx1+18, yy), "NC", font=font(16), fill=C_NC, anchor="lm")

# ---------------- ESP32 ----------------
left_pins = ["3V3","3V3","RST","4","5","6","7","15","16","17","18","8","3","46","9","10","11","12","13","14","5V","GND"]
right_pins = ["GND","TX","RX","1","2","42","41","40","39","38","37","36","35","0","45","48","47","21","20","19","GND","GND"]

def esp(x0, title, sub, used):
    bw = 560
    x1 = x0 + bw
    y0 = 170
    row_h = 40
    top = y0 + 120
    y1 = top + 22*row_h + 16
    d.rounded_rectangle((x0, y0, x1, y1), radius=16, outline="#111", width=3, fill="#f8fafc")
    d.text((x0+bw/2, y0+18), title, font=font(26, True), fill="#111", anchor="ma")
    d.text((x0+bw/2, y0+56), sub, font=font(17), fill="#555", anchor="ma")
    d.text((x0+bw/2, y0+80), "Pin 1 of each row is the antenna end", font=font(16), fill="#555", anchor="ma")
    d.text((x0+22, top-26), "Left header (L)", font=font(16, True), fill="#333")
    d.text((x1-22, top-26), "Right header (R)", font=font(16, True), fill="#333", anchor="ra")
    pos = {}
    for i in range(22):
        yy = top + i*row_h + row_h/2
        lk, rk = ("L", i+1), ("R", i+1)
        pos[lk] = (x0, yy)
        pos[rk] = (x1, yy)
        lu, ru = lk in used, rk in used
        d.rectangle((x0-9, yy-9, x0+9, yy+9), fill=used.get(lk, "#e5e7eb"), outline="#111")
        d.rectangle((x1-9, yy-9, x1+9, yy+9), fill=used.get(rk, "#e5e7eb"), outline="#111")
        d.text((x0+20, yy), f"L{i+1}   {left_pins[i]}", font=font(19, lu), fill="#111" if lu else "#4b5563", anchor="lm")
        d.text((x1-20, yy), f"{right_pins[i]}   R{i+1}", font=font(19, ru), fill="#111" if ru else "#4b5563", anchor="rm")
    # antenna / usb markers
    d.text((x0+bw/2, top+6), "▲ antenna end", font=font(15), fill="#92400e", anchor="ma")
    d.text((x0+bw/2, y1-30), "USB-C end ▼", font=font(15), fill="#1e40af", anchor="ma")
    return pos, x1, y1

usedA = {("L", 8): C_FRX, ("L", 9): C_FTX, ("L", 10): C_AB, ("L", 11): C_BA, ("R", 22): C_GND}
usedB = {("L", 10): C_BA, ("L", 11): C_AB, ("R", 21): C_GND}
ax0 = 900
posA, ax1, ay1 = esp(ax0, "ESP32-S3 A", "Talks to the Flipper and to ESP32-S3 B", usedA)
bx0 = 1780
posB, bx1, by1 = esp(bx0, "ESP32-S3 B", "Talks to ESP32-S3 A", usedB)

# gap between A and B: ax1 .. bx0
gapL, gapR = ax1, bx0

# Flipper TX 13 -> A GPIO16 L9
yy = pin_y[13]
px, py = posA[("L", 9)]
lane = 560
wire([(fx1+8, yy), (lane, yy), (lane, py), (px-9, py)], C_FTX, 5)
label(690, py+18, ["Flipper TX (pin 13)", "→ A GPIO16 (L9)"], C_FTX)

# Flipper RX 14 <- A GPIO15 L8
yy = pin_y[14]
px, py = posA[("L", 8)]
lane = 640
wire([(fx1+8, yy), (lane, yy), (lane, py), (px-9, py)], C_FRX, 5)
label(575, py-92, ["A GPIO15 (L8) →", "Flipper RX (pin 14)"], C_FRX)

# A GPIO17 L10 -> B GPIO18 L11, routed over the top
px, py = posA[("L", 10)]
qx, qy = posB[("L", 11)]
wire([(px-9, py), (830, py), (830, 140), (1700, 140), (1700, qy), (qx-9, qy)], C_AB, 5)
label(1500, 118, ["A GPIO17 TX (L10)  →  B GPIO18 RX (L11)"], C_AB, anchor="ma")

# B GPIO17 L10 -> A GPIO18 L11, routed under the boards
qx, qy = posB[("L", 10)]
px, py = posA[("L", 11)]
under = ay1 + 36
wire([(qx-9, qy), (1720, qy), (1720, under), (850, under), (850, py), (px-9, py)], C_BA, 5)
label(1500, under-30, ["B GPIO17 TX (L10)  →  A GPIO18 RX (L11)"], C_BA, anchor="ma")

# Ground: Flipper 8, 11, 18 to bottom bus; ESP grounds on right side go right then down
gy = ay1 + 110
for n in (8, 11, 18):
    yy = pin_y[n]
    wire([(fx1+8, yy), (fx1+34, yy)], C_GND, 4)
wire([(fx1+34, pin_y[8]), (fx1+34, gy)], C_GND, 5)

# A ground R22 on right edge
px, py = posA[("R", 22)]
wire([(px+9, py), (ax1+40, py), (ax1+40, gy)], C_GND, 5)
# B ground R21 on right edge
qx, qy = posB[("R", 21)]
wire([(qx+9, qy), (bx1+40, qy), (bx1+40, gy)], C_GND, 5)
wire([(fx1+34, gy), (bx1+40, gy)], C_GND, 6)
d.text(((fx1+bx1)/2, gy+14), "COMMON GROUND — Flipper GND pins 8, 11 and 18, ESP32-S3 A GND (R22), ESP32-S3 B GND (R21)", font=font(22, True), fill=C_GND, anchor="ma")
d.text(((fx1+bx1)/2, gy+46), "Every GND pin on an ESP32-S3 is the same net (L22, R1, R21, R22), so any one of them can be used.", font=font(18), fill="#444", anchor="ma")

# notes
ny0 = gy + 90
d.rounded_rectangle((50, ny0, 2350, ny0+150), radius=12, outline="#b91c1c", width=3, fill="#fff7f7")
notes = [
    "POWER RULES",
    "1. Power ESP32-S3 A and ESP32-S3 B only from their own USB-C cables.      2. Leave Flipper pin 1 (5V) and pin 9 (3V3) unconnected.",
    "3. Never connect Flipper 5V to an ESP32 3V3 pin.      4. Never power an ESP32 from USB and from an external 3.3 V supply at the same time.",
    "5. All signals are 3.3 V logic. TX always goes to the other device's RX.      6. The shared ground is required, otherwise the UART links will not work.",
]
for i, t in enumerate(notes):
    d.text((72, ny0+12 + i*33), t, font=font(21, i == 0), fill="#7f1d1d" if i == 0 else "#111")

img = img.crop((0, 0, W, ny0+170))
img.save("/workspace/flipper-boards/plan/schematic.png")
print("saved", img.size)
