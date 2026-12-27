
from PIL import Image, ImageDraw, ImageFont

F = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(n, b=False):
    return ImageFont.truetype(FB if b else F, n)

W, H = 2500, 1680
img = Image.new("RGB", (W, H), "#fbfaf7")
d = ImageDraw.Draw(img)
d.text((48, 28), "Side view — perfboard standing on the Flipper, with antenna mounts", font=font(34, True), fill="#111")
d.text((48, 80), "Looking at the left edge. The right-angle headers plug down into the Flipper GPIO, so the perfboard stands upright.", font=font(20), fill="#333")
d.text((48, 110), "Each included antenna cable ends in a panel-mount SMA bulkhead with a nut, not a plain SMA plug.", font=font(20), fill="#333")

# Flipper
fx, fy, fw, fh = 520, 1120, 640, 280
d.rounded_rectangle((fx, fy, fx + fw, fy + fh), radius=36, fill="#e5e7eb", outline="#111", width=3)
d.rounded_rectangle((fx + 36, fy + 48, fx + 250, fy + 210), radius=8, fill="#cbd5e1", outline="#475569", width=2)
d.text((fx + 143, fy + 128), "screen", font=font(22), fill="#334155", anchor="mm")
d.ellipse((fx + 380, fy + 70, fx + 540, fy + 230), fill="#f97316", outline="#9a3412", width=3)
d.text((fx + 460, fy + 150), "Flipper", font=font(22, True), fill="#111", anchor="mm")
d.text((fx + fw / 2, fy + fh + 28), "Flipper Zero, side view", font=font(20, True), fill="#111", anchor="ma")

for i in range(8):
    x = fx + 200 + i * 16
    d.rectangle((x, fy - 10, x + 8, fy + 8), fill="#111")
for i in range(10):
    x = fx + 380 + i * 16
    d.rectangle((x, fy - 10, x + 8, fy + 8), fill="#111")
d.text((fx + 70, fy - 28), "GPIO sockets", font=font(16), fill="#111", anchor="mm")

# perfboard
bx, by, bw, bh = 830, 360, 26, 760
d.rectangle((bx, by, bx + bw, by + bh), fill="#1f6b43", outline="#0f3d25", width=3)

# right-angle header
d.rectangle((bx - 16, by + bh - 8, bx + bw + 10, by + bh + 16), fill="#111827")
d.line((bx + 10, by + bh + 16, bx + 10, fy + 4), fill="#6b7280", width=6)

# ESP32 on component side, facing left
ex = bx - 78
ey = by + 250
d.rectangle((ex, ey, ex + 48, ey + 310), fill="#111", outline="#e5e7eb", width=2)
d.rectangle((bx - 28, ey + 18, bx, ey + 292), fill="#d1d5db", outline="#111")
d.text((ex + 24, ey + 150), "ESP32-S3", font=font(15, True), fill="white", anchor="mm")
d.rectangle((ex + 10, ey + 8, ex + 38, ey + 36), fill="#d1d5db")
d.ellipse((ex + 16, ey + 276, ex + 32, ey + 292), fill="#d4a017")

# USB plug above the ESP32, clear of the antenna
d.rounded_rectangle((ex + 8, ey - 78, ex + 40, ey - 8), radius=6, fill="#94a3b8", outline="#111")
d.line((ex + 24, ey - 78, ex + 24, ey - 150), fill="#334155", width=8)

# SMA bulkhead at top: flange on the board edge, threaded barrel up, nut
cx = bx + bw / 2
d.rectangle((cx - 28, by - 6, cx + 28, by + 12), fill="#f59e0b", outline="#78350f", width=2)
d.polygon([(cx - 22, by - 6), (cx + 22, by - 6), (cx + 16, by - 24), (cx - 16, by - 24)], fill="#b45309", outline="#78350f")
d.rectangle((cx - 12, by - 78, cx + 12, by - 24), fill="#d4a017", outline="#78350f", width=2)
d.rounded_rectangle((cx - 10, by - 230, cx + 10, by - 78), radius=8, fill="#374151", outline="#111")

# zip ties, visible dark bands
d.line((cx - 34, by + 16, cx + 34, by + 16), fill="#111827", width=4)
d.line((cx - 34, by + 28, cx + 34, by + 28), fill="#111827", width=4)

# coax from U.FL, left and up the outer edge
ufl_y = ey + 284
d.line((ex + 24, ufl_y, ex - 36, ufl_y, ex - 36, by + 8, cx - 16, by + 8), fill="#111", width=4)

def callout(tx, ty, text, x2, y2, anchor="lm"):
    d.line((tx + (0 if anchor == "lm" else 0), ty, x2, y2), fill="#64748b", width=2)
    d.text((tx, ty), text, font=font(18, True), fill="#111", anchor=anchor)

# labels in open space, with short leaders
d.line((cx + 12, by - 160, 1040, by - 160), fill="#64748b", width=2)
d.text((1052, by - 160), "2.4 GHz SMA antenna, pointing up", font=font(18, True), fill="#111", anchor="lm")

d.line((cx + 22, by - 48, 1040, by - 48), fill="#64748b", width=2)
d.text((1052, by - 48), "SMA bulkhead: threaded barrel up, nut against the board", font=font(18, True), fill="#111", anchor="lm")

d.line((cx + 34, by + 22, 1040, by + 70), fill="#64748b", width=2)
d.text((1052, by + 70), "Two zip ties through the edge slots", font=font(18, True), fill="#111", anchor="lm")

d.line((bx + bw, by + 180, 1040, by + 180), fill="#64748b", width=2)
d.text((1052, by + 180), "Perfboard, 150 mm tall, 1.6 mm thick", font=font(18, True), fill="#111", anchor="lm")

d.line((ex + 24, ey - 120, 500, ey - 120), fill="#64748b", width=2)
d.text((40, ey - 120), "USB cable, plugs in from above", font=font(18, True), fill="#111", anchor="lm")

d.line((ex, ey + 20, 500, ey + 20), fill="#64748b", width=2)
d.text((40, ey + 20), "USB-C end, facing up", font=font(18, True), fill="#111", anchor="lm")

d.line((ex, ey + 284, 500, ey + 330), fill="#64748b", width=2)
d.text((40, ey + 330), "U.FL at the antenna end, facing down", font=font(18, True), fill="#111", anchor="lm")

d.line((ex - 36, ey + 200, 500, ey + 200), fill="#64748b", width=2)
d.text((40, ey + 200), "Coax down the outer edge", font=font(18, True), fill="#111", anchor="lm")

d.line((bx + bw + 8, by + bh - 20, 1040, by + bh - 80), fill="#64748b", width=2)
d.text((1052, by + bh - 96), "Right-angle header: short leg through the perfboard,", font=font(18, True), fill="#111", anchor="lm")
d.text((1052, by + bh - 68), "bent leg down into the Flipper", font=font(18, True), fill="#111", anchor="lm")

# steps
sx = 1680
d.text((sx, 180), "Setting the header spacing", font=font(26, True), fill="#111")
steps = [
    "1. Plug the 8-pin and 10-pin right-angle",
    "    headers into the Flipper GPIO.",
    "    The Flipper sets the 17.78 mm gap",
    "    between pin 8 and pin 9.",
    "2. The free legs point out sideways,",
    "    horizontal, because the board stands up.",
    "3. Hold the perfboard vertical and press",
    "    it onto those free legs so they pass",
    "    through one row of holes near the",
    "    bottom edge.",
    "4. Check pin 1 (5V) is on the left when",
    "    you look at the component side with",
    "    the Flipper edge at the bottom.",
    "5. Solder the header pins. Then unplug",
    "    the board from the Flipper before",
    "    soldering anything else, so the",
    "    Flipper is not heated.",
    "6. Official modules use a 1.0–1.2 mm PCB.",
    "    This perfboard is 1.6 mm. Check that",
    "    the pins still stick through far enough",
    "    to solder. If a short leg barely shows,",
    "    solder the tip and add a small fillet.",
]
for i, t in enumerate(steps):
    d.text((sx, 230 + i * 34), t, font=font(20), fill="#222")

d.text((48, 1600), "Do not rest the board on the Flipper until the header solder joints have cooled. Keep the antenna coax away from the USB plugs.", font=font(20), fill="#111")
img.save("/workspace/flipper-boards/plan/side-view.png")
print("side", img.size)
