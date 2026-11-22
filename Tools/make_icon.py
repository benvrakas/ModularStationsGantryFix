"""Draws the Modular Stations Gantry Fix icon: a station gantry over rails, with a wrench across its beam.

  python Tools/make_icon.py

Writes Docs/Images/icon-1080.png, Docs/Images/icon-512.png and Resources/Icon128.png through iconkit.
"""
import sys

sys.path.insert(0, r"D:\SFMod\Tools\Icons")
import iconkit  # noqa: E402
from iconkit import box, s  # noqa: E402

BACKGROUND_TOP = (30, 40, 56)
BACKGROUND_BOTTOM = (12, 16, 26)
RAIL = (120, 128, 142)
SLEEPER = (74, 62, 52)
STEEL = (250, 149, 73)
STEEL_DARK = (190, 102, 40)
WRENCH = (226, 232, 240)
WRENCH_EDGE = (140, 150, 166)
BOLT = (60, 66, 80)


def main():
    image, draw = iconkit.canvas(BACKGROUND_TOP, BACKGROUND_BOTTOM)

    # Track: sleepers and two rails along the bottom.
    for x in range(40, 480, 44):
        draw.rounded_rectangle(box(x, 404, x + 26, 452), radius=s(4), fill=SLEEPER)
    for y in (412, 436):
        draw.rectangle(box(24, y, 488, y + 9), fill=RAIL)

    # Gantry: two legs and a beam.
    for x in (92, 380):
        draw.rectangle(box(x, 150, x + 40, 404), fill=STEEL)
        draw.rectangle(box(x + 28, 150, x + 40, 404), fill=STEEL_DARK)
    draw.rectangle(box(72, 112, 440, 168), fill=STEEL)
    draw.rectangle(box(72, 154, 440, 168), fill=STEEL_DARK)
    for x in range(120, 400, 46):
        draw.polygon([(s(x), s(120)), (s(x + 22), s(160)), (s(x + 44), s(120))], fill=STEEL_DARK)

    # Wrench lying across the beam, rotated.
    layer = iconkit.layer()
    from PIL import ImageDraw  # noqa: E402

    wrench = ImageDraw.Draw(layer)
    wrench.rounded_rectangle(box(150, 238, 362, 270), radius=s(16), fill=WRENCH, outline=WRENCH_EDGE, width=int(s(4)))
    iconkit.ellipse(wrench, 136, 254, 52, fill=WRENCH, outline=WRENCH_EDGE, width=int(s(4)))
    wrench.rectangle(box(80, 240, 140, 268), fill=(0, 0, 0, 0))
    iconkit.ellipse(wrench, 376, 254, 40, fill=WRENCH, outline=WRENCH_EDGE, width=int(s(4)))
    iconkit.ellipse(wrench, 376, 254, 18, fill=BOLT)
    layer = layer.rotate(-28, center=(s(256), s(254)))
    image.alpha_composite(layer)

    iconkit.save(image, __file__)


if __name__ == "__main__":
    main()
