from PIL import Image, ImageDraw, ImageFont

F = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(n, b=False):
    return ImageFont.truetype(FB if b else F, n)

S = 12.0
BW, BH = 90.0, 150.0
OX, OY = 260, 500

def X(mm): return OX + mm * S
def Y(mm): return OY + (BH - mm) * S

W, H = 2920, 2600
img = Image.new("RGB", (W, H), "#fbfaf7")
d = ImageDraw.Draw(img)

d.text((46, 24), "Board layout — component side, inverted ESP32-S3 boards, one USB-C power cable on A", font=font(32, True), fill="#111")
d.text((46, 72), "Viewed from the component side, Flipper edge at the bottom: Flipper pin 1 (5V) is on the left, pin 18 (GND) is on the right.", font=font(20), fill="#333")
d.text((46, 102), "The two ESP32-S3 boards stay in the same footprints, rotated 180°: USB-C ends down toward the Flipper, antenna ends up toward the top antennas.", font=font(20), fill="#333")
d.text((46, 132), "After that turn, each ESP32 module left header (GPIO15–18, GPIO13–14) is on the viewer's left. LoRa boards stay USB-C up: J2 left, J3 right.", font=font(20), fill="#333")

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
used = {1, 8, 11, 13, 14, 18}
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
    # 180° turn: antenna shield and U.FL move to the top, USB-C moves to the bottom.
    d.rectangle((X(xleft + 3.2), Y(esp_top - 1.5), X(xleft + 22.2), Y(esp_top - 20)), fill="#b8bdc4", outline="#6b7280")
    d.text((X(xleft + 12.7), Y(esp_top - 12)), "S3-1U", font=font(16, True), fill="#111", anchor="mm")
    ux, uy = X(xleft + 4.9), Y(esp_top - 3.2)
    d.ellipse((ux - 7, uy - 7, ux + 7, uy + 7), fill="#d4a017", outline="#111")
    d.text((X(xleft + 14.2), Y(esp_top - 6.2)), "U.FL", font=font(12, True), fill="#111", anchor="mm")
    for ux0 in (xleft + 3.0, xleft + 15.0):
        d.rounded_rectangle((X(ux0), Y(esp_bottom + 6.2), X(ux0 + 7.4), Y(esp_bottom + 1.0)), radius=4, fill="#d1d5db", outline="#6b7280")
    d.text((X(xleft + 12.7), Y(esp_bottom + 9.2)), "USB-C", font=font(13, True), fill="#e5e7eb", anchor="mm")
    d.text((X(xleft + 12.7), Y((esp_top + esp_bottom) / 2 + 6)), name, font=font(20, True), fill="white", anchor="mm")
    # Inverted: pin 1 (antenna end) is at the top. Module left header is on the viewer's left.
    lh = xleft + 1.27
    rh = xleft + 1.27 + 22.86
    for i in range(22):
        yy = esp_top - 4.7 - i * 2.54
        for hx, lab, side in ((lh, left_pins[i], "L"), (rh, right_pins[i], "R")):
            px, py = X(hx), Y(yy)
            key = (side, i + 1)
            d.ellipse((px - 5, py - 5, px + 5, py + 5), fill=marks.get(key, "#e5e7eb"), outline="#111")
            if hx == lh:
                tx, anc = X(xleft - 1.2), "rm"
            else:
                tx, anc = X(xr + 1.2), "lm"
            d.text((tx, py), lab, font=font(13, key in marks), fill="#fff7cc" if key in marks else "#ecfdf5", anchor=anc)

marksA = {("L", 8): "#2563eb", ("L", 9): "#d97706", ("L", 6): "#be185d", ("L", 7): "#0284c7",
          ("R", 4): "#7c3aed", ("R", 5): "#0f766e", ("L", 21): "#ea580c", ("L", 22): "#f3f4f6"}
marksB = {("L", 10): "#0f766e", ("L", 11): "#7c3aed", ("L", 6): "#a16207", ("L", 7): "#15803d",
          ("L", 21): "#ea580c", ("R", 21): "#f3f4f6"}
esp(A_left, "ESP32-S3 A", marksA)
esp(B_left, "ESP32-S3 B", marksB)

# LoRa boards
lora_bottom = 95.0
lora_len = 50.2
lora_w = 25.5
lora_top = lora_bottom + lora_len
LA_left = 7.0
LB_left = 57.5
j2 = ["GND", "5V", "Ve", "Ve", "44", "43", "RST", "0", "36", "35", "34", "33", "47", "48", "26", "21", "20", "19"]
j3 = ["GND", "3V3", "3V3", "37", "46", "45", "42", "41", "40", "39", "38", "1", "2", "3", "4", "5", "6", "7"]
row_gap = 22.86
inset = (lora_w - row_gap) / 2

def lora(xleft, name, marks):
    xr = xleft + lora_w
    d.rounded_rectangle((X(xleft), Y(lora_top), X(xr), Y(lora_bottom)), radius=5, fill="#1c1917", outline="#fde68a", width=2)
    # USB at top
    d.rounded_rectangle((X(xleft + 8.2), Y(lora_top - 0.6), X(xleft + 17.3), Y(lora_top - 5.4)), radius=3, fill="#d1d5db", outline="#6b7280")
    d.text((X(xleft + 12.75), Y(lora_top - 7.0)), "USB-C", font=font(12, True), fill="#fde68a", anchor="mm")
    # OLED
    d.rectangle((X(xleft + 4.2), Y(lora_top - 12), X(xr - 4.2), Y(lora_top - 30)), fill="#0b1220", outline="#64748b")
    d.text((X(xleft + 12.75), Y(lora_top - 21)), "OLED", font=font(13, True), fill="#93c5fd", anchor="mm")
    d.text((X(xleft + 12.75), Y(lora_bottom + 16)), name, font=font(16, True), fill="white", anchor="mm")
    # IPEX at antenna end, bottom
    ix, iy = X(xleft + 12.75), Y(lora_bottom + 3.0)
    d.ellipse((ix - 6, iy - 6, ix + 6, iy + 6), fill="#d4a017", outline="#111")
    d.text((X(xleft + 12.75), Y(lora_bottom + 7.4)), "IPEX", font=font(11, True), fill="#fde68a", anchor="mm")
    j2x = xleft + inset
    j3x = xleft + inset + row_gap
    for i in range(18):
        # pin 1 at USB end (top)
        yy = lora_top - 2.6 - i * 2.54
        for hx, lab, hdr, leftside in ((j2x, j2[i], "J2", True), (j3x, j3[i], "J3", False)):
            px, py = X(hx), Y(yy)
            key = (hdr, i + 1)
            d.ellipse((px - 4.5, py - 4.5, px + 4.5, py + 4.5), fill=marks.get(key, "#e5e7eb"), outline="#111")
            if leftside:
                d.text((X(hx + 1.3), py), lab, font=font(11, key in marks), fill="#fde68a" if key in marks else "#e5e7eb", anchor="lm")
            else:
                d.text((X(hx - 1.3), py), lab, font=font(11, key in marks), fill="#fde68a" if key in marks else "#e5e7eb", anchor="rm")

lora(LA_left, "LoRa A", {("J3", 15): "#0284c7", ("J3", 16): "#be185d", ("J2", 1): "#f3f4f6", ("J2", 2): "#dc2626"})
lora(LB_left, "LoRa B", {("J3", 15): "#15803d", ("J3", 16): "#a16207", ("J3", 1): "#f3f4f6", ("J2", 2): "#dc2626"})

def sma_bulkhead(cx, label):
    px = X(cx)
    top = Y(BH)
    d.rounded_rectangle((px - 8, top - 210, px + 8, top - 78), radius=7, fill="#374151", outline="#111")
    d.rounded_rectangle((px - 11, top - 78, px + 11, top - 26), radius=3, fill="#d4a017", outline="#78350f", width=2)
    d.polygon([(px - 18, top - 26), (px + 18, top - 26), (px + 14, top - 10), (px - 14, top - 10)], fill="#b45309", outline="#78350f")
    d.rectangle((px - 22, top - 10, px + 22, top + 8), fill="#f59e0b", outline="#78350f", width=2)
    d.text((px, top - 228), label, font=font(16, True), fill="#111", anchor="mm")

def lora_antenna(cx, label):
    px = X(cx)
    top = Y(BH)
    d.rounded_rectangle((px - 7, top - 250, px + 7, top - 70), radius=6, fill="#111827", outline="#000")
    d.rectangle((px - 12, top - 70, px + 12, top - 18), fill="#9ca3af", outline="#111", width=2)
    d.rectangle((px - 16, top - 18, px + 16, top + 6), fill="#6b7280", outline="#111", width=2)
    d.text((px, top - 268), label, font=font(16, True), fill="#111", anchor="mm")

sma_bulkhead(8.0, "2.4 GHz A")
sma_bulkhead(82.0, "2.4 GHz B")
lora_antenna(32.0, "915 MHz A")
lora_antenna(58.0, "915 MHz B")

# 2.4 GHz coax: U.FL is now at the top antenna end of each ESP32, in the 8 mm gap.
# A leaves to the left outer edge, B leaves to the right outer edge, then both go up.
d.line((X(A_left + 4.9), Y(esp_top - 3.2), X(3.4), Y(esp_top - 3.2), X(3.4), Y(146)), fill="#111827", width=3)
d.line((X(B_left + 4.9), Y(esp_top - 3.2), X(B_left + 4.9), Y(90.6), X(86.6), Y(90.6), X(86.6), Y(146)), fill="#111827", width=3)
# LoRa coax from IPEX, into the center gap, up to the inboard top mounts. Kept off the ESP32 U.FL exits.
d.line((X(19.7), Y(96.2), X(19.7), Y(93.4), X(40), Y(93.4), X(40), Y(146), X(32), Y(146)), fill="#7c2d12", width=3)
d.line((X(70.2), Y(96.2), X(70.2), Y(93.4), X(50), Y(93.4), X(50), Y(146), X(58), Y(146)), fill="#7c2d12", width=3)


rx = X(BW) + 70
lines = [
    ("Placement, mm up from the Flipper edge", True),
    ("Board stays 90 mm wide × 150 mm tall.", False),
    ("Header row: about 5 mm up from the bottom.", False),
    ("ESP32 USB-C ends: 24 mm up, facing the Flipper.", False),
    ("ESP32 antenna ends: 86.7 mm up, facing the LoRa boards.", False),
    ("ESP32-S3 A left edge: 7 mm.", False),
    ("ESP32-S3 B left edge: 57.6 mm.", False),
    ("LoRa antenna ends: 95 mm up.", False),
    ("LoRa USB-C ends: 145.2 mm up.", False),
    ("LoRa A left edge: 7 mm, above ESP32 A.", False),
    ("LoRa B left edge: 57.5 mm, above ESP32 B.", False),
    ("Gap from ESP32 antenna end to LoRa", False),
    ("antenna end: about 8 mm. Both antenna", False),
    ("cables leave this gap sideways.", False),
    ("USB-C end to header row: about 19 mm.", False),
    ("USB-C end to bottom edge: 24 mm.", False),
    ("", False),
    ("LoRa32 V3 size used", True),
    ("Heltec drawing: 50.2 × 25.5 × 10.2 mm.", False),
    ("2 × 18 pins, 2.54 mm pitch.", False),
    ("Row spacing is not labeled on that drawing.", False),
    ("Measured from it: about 22.9 mm.", False),
    ("Drawn as 22.86 mm, 9 holes apart.", False),
    ("Check the received board before soldering", False),
    ("the sockets.", False),
    ("", False),
    ("ESP32 orientation, USB-C down", True),
    ("ESP32 pin 1 is at the antenna end, so", False),
    ("pin 1 is at the top.", False),
    ("Module left header is on the viewer's left.", False),
    ("GPIO6 and GPIO7 are near the top,", False),
    ("next to the LoRa board above.", False),
    ("", False),
    ("LoRa orientation, USB-C up", True),
    ("LoRa pin 1 is the GND at the USB end, so", False),
    ("pin 1 is at the top.", False),
    ("J2 is on the viewer's left.", False),
    ("J3 is on the viewer's right.", False),
    ("", False),
    ("Signal pins", True),
    ("Pink: A GPIO6, module left pin 6.", False),
    ("Cyan: A GPIO7, module left pin 7.", False),
    ("Brown: B GPIO6, module left pin 6.", False),
    ("Green: B GPIO7, module left pin 7.", False),
    ("Purple: A GPIO1, module right pin 4.", False),
    ("Teal: A GPIO2, module right pin 5.", False),
    ("B stays GPIO17 and GPIO18.", False),
    ("LoRa GPIO5 is J3 pin 16. GPIO4 is J3 pin 15.", False),
    ("White: ground.", False),
    ("", False),
    ("Power pins", True),
    ("Orange 5V pins: A L21 and B L21, wired together.", False),
    ("Red: Flipper pin 1, and both LoRa 5V pins, J2 pin 2.", False),
    ("The one USB-C power cable plugs into ESP32-S3 A.", False),
    ("Do not plug a power cable into the Flipper USB-C", False),
    ("for this plan. Pin 9 stays unconnected.", False),
    ("", False),
    ("Antenna mounts", True),
    ("Outer top corners: existing 2.4 GHz SMA", False),
    ("bulkheads, zip-tied, antennas up.", False),
    ("Inboard on the top edge: two 915 MHz", False),
    ("5 dBi antennas. The included cable is", False),
    ("U.FL/IPEX to SMA, about 10 cm.", False),
    ("DIYmall lists the antenna as SMA male.", False),
    ("The listing does not say the SMA end is", False),
    ("a bulkhead, so zip-tie the SMA body.", False),
    ("Brown lines are LoRa coax. Black lines are 2.4 GHz coax.", False),
]
yy = 200
for t, b in lines:
    d.text((rx, yy), t, font=font(18, b), fill="#111")
    yy += 28

d.text((46, Y(0) + 78), "Flipper edge. The right-angle headers plug down into the Flipper GPIO. Yellow header pins are used. Grey pins are soldered for strength but not wired.", font=font(18), fill="#111")
d.text((46, Y(0) + 108), "Both LoRa boards fit on the same 9 × 15 cm perfboard. The 5-pack is enough; no larger board is needed.", font=font(18), fill="#111")

img.save("/workspace/flipper-boards/plan-lora-power/layout-top.png")
print("top", img.size)
