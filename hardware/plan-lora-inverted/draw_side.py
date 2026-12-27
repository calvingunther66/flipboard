from PIL import Image, ImageDraw, ImageFont

F = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(n, b=False):
    return ImageFont.truetype(FB if b else F, n)

W, H = 2500, 1760
img = Image.new("RGB", (W, H), "#fbfaf7")
d = ImageDraw.Draw(img)
d.text((48, 24), "Side view — perfboard standing on the Flipper, with ESP32-S3 and LoRa32 V3", font=font(32, True), fill="#111")
d.text((48, 72), "Looking at the left edge. ESP32-S3 A is below, USB-C end down toward the Flipper. LoRa A stays USB-C up.", font=font(20), fill="#333")
d.text((48, 102), "The 2.4 GHz cable ends in a panel-mount SMA bulkhead. The 915 MHz cable is U.FL/IPEX to SMA; zip-tie the SMA body unless it is also a bulkhead.", font=font(20), fill="#333")

fx, fy, fw, fh = 500, 1220, 640, 260
d.rounded_rectangle((fx, fy, fx + fw, fy + fh), radius=36, fill="#e5e7eb", outline="#111", width=3)
d.rounded_rectangle((fx + 36, fy + 42, fx + 250, fy + 196), radius=8, fill="#cbd5e1", outline="#475569", width=2)
d.text((fx + 143, fy + 118), "screen", font=font(22), fill="#334155", anchor="mm")
d.ellipse((fx + 380, fy + 62, fx + 540, fy + 214), fill="#f97316", outline="#9a3412", width=3)
d.text((fx + 460, fy + 138), "Flipper", font=font(22, True), fill="#111", anchor="mm")
d.text((fx + fw / 2, fy + fh + 24), "Flipper Zero, side view", font=font(20, True), fill="#111", anchor="ma")

for i in range(8):
    x = fx + 200 + i * 16
    d.rectangle((x, fy - 10, x + 8, fy + 8), fill="#111")
for i in range(10):
    x = fx + 380 + i * 16
    d.rectangle((x, fy - 10, x + 8, fy + 8), fill="#111")

# perfboard, 150 mm. scale 6.2 px/mm
S = 6.0
bx, bw = 820, 24
board_bottom = 1220
board_top = board_bottom - 150 * S
d.rectangle((bx, board_top, bx + bw, board_bottom), fill="#1f6b43", outline="#0f3d25", width=3)

def y_mm(mm):
    return board_bottom - mm * S

# header
d.rectangle((bx - 16, board_bottom - 8, bx + bw + 10, board_bottom + 16), fill="#111827")
d.line((bx + 10, board_bottom + 16, bx + 10, fy + 4), fill="#6b7280", width=6)

# ESP32 from 24 to 86.74
ey1 = y_mm(86.74)
ey0 = y_mm(24)
ex = bx - 70
d.rectangle((ex, ey1, ex + 46, ey0), fill="#111", outline="#e5e7eb", width=2)
d.rectangle((bx - 24, ey1 + 12, bx, ey0 - 12), fill="#d1d5db", outline="#111")
d.text((ex + 23, (ey1 + ey0) / 2), "ESP32-S3 A", font=font(14, True), fill="white", anchor="mm")
d.rectangle((ex + 8, ey1 + 6, ex + 38, ey1 + 28), fill="#d1d5db")

# ESP32 USB-C is now the lower end. Plug points down, then the cable bends aside before the Flipper.
d.rounded_rectangle((ex + 8, ey0 + 4, ex + 38, ey0 + 42), radius=5, fill="#94a3b8", outline="#111")
d.line((ex + 23, ey0 + 42, ex + 23, ey0 + 62), fill="#334155", width=7)
d.line((ex + 23, ey0 + 62, ex - 28, ey0 + 78), fill="#334155", width=7)
# antenna connector now at the upper end of the ESP32
d.ellipse((ex + 14, ey1 + 6, ex + 30, ey1 + 22), fill="#d4a017")

# LoRa from 95 to 145.2
ly1 = y_mm(145.2)
ly0 = y_mm(95.0)
lx = bx - 62
d.rectangle((lx, ly1, lx + 40, ly0), fill="#1c1917", outline="#fde68a", width=2)
d.rectangle((bx - 22, ly1 + 10, bx, ly0 - 10), fill="#d1d5db", outline="#111")
d.text((lx + 20, (ly1 + ly0) / 2 + 10), "LoRa A", font=font(14, True), fill="white", anchor="mm")
d.rectangle((lx + 6, ly1 + 4, lx + 34, ly1 + 22), fill="#d1d5db")
d.ellipse((lx + 12, ly0 - 18, lx + 28, ly0 - 4), fill="#d4a017")

# LoRa USB plug above top
d.rounded_rectangle((lx + 6, ly1 - 52, lx + 34, ly1 - 6), radius=5, fill="#94a3b8", outline="#111")
d.line((lx + 20, ly1 - 52, lx + 20, ly1 - 100), fill="#334155", width=7)

# antennas at top
cx = bx + bw / 2
d.rectangle((cx - 26, board_top - 6, cx + 26, board_top + 12), fill="#f59e0b", outline="#78350f", width=2)
d.rectangle((cx - 11, board_top - 70, cx + 11, board_top - 22), fill="#d4a017", outline="#78350f", width=2)
d.rounded_rectangle((cx - 9, board_top - 200, cx + 9, board_top - 70), radius=8, fill="#374151", outline="#111")
d.line((cx - 32, board_top + 16, cx + 32, board_top + 16), fill="#111827", width=4)
d.line((cx - 32, board_top + 28, cx + 32, board_top + 28), fill="#111827", width=4)

# second antenna slightly offset to the right, representing 915 MHz mount inboard
cx2 = cx + 70
d.rectangle((cx2 - 16, board_top - 4, cx2 + 16, board_top + 10), fill="#6b7280", outline="#111", width=2)
d.rectangle((cx2 - 11, board_top - 58, cx2 + 11, board_top - 16), fill="#9ca3af", outline="#111", width=2)
d.rounded_rectangle((cx2 - 7, board_top - 230, cx2 + 7, board_top - 58), radius=6, fill="#111827", outline="#000")

# coax ESP32
d.line((ex + 22, ey1 + 14, ex - 34, ey1 + 14, ex - 34, board_top + 8, cx - 14, board_top + 8), fill="#111", width=4)
# LoRa coax from IPEX down a little, then up toward top, drawn in front
d.line((lx + 20, ly0 - 10, lx - 28, ly0 - 10, lx - 28, board_top + 18, cx2, board_top + 18), fill="#7c2d12", width=4)

def lab(x, y, text, x2, y2, anchor="lm"):
    d.line((x2, y2, x + (8 if anchor == "rm" else -8), y), fill="#64748b", width=2)
    d.text((x, y), text, font=font(17, True), fill="#111", anchor=anchor)

d.line((cx + 10, board_top - 120, 1080, board_top + 40), fill="#64748b", width=2)
d.text((1092, board_top + 40), "2.4 GHz antenna on the corner SMA bulkhead", font=font(17, True), fill="#111", anchor="lm")

d.line((cx2 + 8, board_top - 140, 1080, board_top + 78), fill="#64748b", width=2)
d.text((1092, board_top + 78), "915 MHz 5 dBi antenna, inboard on the top edge", font=font(17, True), fill="#111", anchor="lm")

d.line((bx + bw, y_mm(120), 1080, y_mm(128)), fill="#64748b", width=2)
d.text((1092, y_mm(128)), "LoRa A, USB-C up, antenna end down", font=font(17, True), fill="#111", anchor="lm")

d.line((bx + bw, y_mm(55), 1080, y_mm(55)), fill="#64748b", width=2)
d.text((1092, y_mm(55)), "ESP32-S3 A, same footprint, rotated 180°", font=font(17, True), fill="#111", anchor="lm")

d.line((bx + bw, board_top + 200, 1080, board_top + 230), fill="#64748b", width=2)
d.text((1092, board_top + 230), "Perfboard still 9 × 15 cm, 150 mm tall", font=font(17, True), fill="#111", anchor="lm")

d.line((lx + 20, ly1 - 80, 470, ly1 - 80), fill="#64748b", width=2)
d.text((40, ly1 - 80), "LoRa USB cable, from above", font=font(17, True), fill="#111", anchor="lm")

d.line((ex + 23, ey0 + 30, 470, ey0 + 90), fill="#64748b", width=2)
d.text((40, ey0 + 90), "ESP32 USB plug points down", font=font(17, True), fill="#111", anchor="lm")

d.line((lx - 28, ly0 + 40, 470, ly0 + 70), fill="#64748b", width=2)
d.text((40, ly0 + 70), "LoRa coax, brown, to the top", font=font(17, True), fill="#7c2d12", anchor="lm")

d.line((ex - 34, ey0 - 80, 470, ey0 - 40), fill="#64748b", width=2)
d.text((40, ey0 - 40), "2.4 GHz coax, black, outer edge", font=font(17, True), fill="#111", anchor="lm")

d.line((bx + bw + 8, board_bottom - 16, 1080, board_bottom - 70), fill="#64748b", width=2)
d.text((1092, board_bottom - 86), "Right-angle header plugs down", font=font(17, True), fill="#111", anchor="lm")
d.text((1092, board_bottom - 60), "into the Flipper GPIO", font=font(17, True), fill="#111", anchor="lm")

sx = 1680
d.text((sx, 180), "What changes for the build", font=font(25, True), fill="#111")
steps = [
    "Keep the Flipper header steps.",
    "Plug both right-angle headers into",
    "the Flipper, press the perfboard on,",
    "and solder. Unplug before other",
    "soldering.",
    "",
    "Add four 18-pin female sockets",
    "for the two LoRa32 V3 boards,",
    "above the ESP32 sockets.",
    "",
    "Solder the included 18-pin male",
    "headers onto each LoRa board if",
    "they are not already soldered.",
    "",
    "Turn each ESP32-S3 180° in",
    "the same socket footprint.",
    "USB-C ends face the Flipper.",
    "Antenna ends face the LoRa boards.",
    "",
    "Rewire by pin name. The module",
    "left header is now on the",
    "viewer's left.",
    "",
    "Seat boards only after soldering.",
    "Connect antennas before any",
    "LoRa transmit test.",
]
for i, t in enumerate(steps):
    d.text((sx, 230 + i * 32), t, font=font(19), fill="#222")

d.text((48, 1660), "The 8 mm gap is now between the ESP32 antenna end and the LoRa antenna end. Both antenna cables leave that gap sideways.", font=font(19), fill="#111")
d.text((48, 1694), "Below the ESP32 USB-C end there is 24 mm to the perfboard edge and about 19 mm to the header row. Bend the USB cable aside before the Flipper.", font=font(19), fill="#111")
img.save("/workspace/flipper-boards/plan-lora-inverted/side-view.png")
print("side", img.size, "board_top", board_top)
