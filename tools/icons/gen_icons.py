"""Builds the Windows icon set from the approved square/tian-blue logo design.

The design is drawn as vectors here instead of being downscaled from a single
bitmap: a 2048 px render downscaled to 16 px turns the five bars into mush, while
drawing each size at 8x and averaging keeps the bars readable all the way down.
"""

import os
import struct
import sys
from PIL import Image, ImageDraw

# Geometry measured on the approved 2048 px render.
BAR_W = 224 / 2048
PITCH = 359 / 2048
LEFT = 212 / 2048
BOTTOM = 1554 / 2048
HEIGHTS = [470 / 2048, 839 / 2048, 1152 / 2048, 839 / 2048, 470 / 2048]

TOP_GRADIENT = (65, 166, 234)
BOTTOM_GRADIENT = (40, 148, 221)

SIZES = [16, 20, 24, 32, 40, 48, 64, 128, 256]
SUPERSAMPLE = 8


def render_pixel(size, background_top=TOP_GRADIENT, background_bottom=BOTTOM_GRADIENT,
                 bar_colour=(255, 255, 255, 255)):
    """Pixel-snapped bars for the tiny sizes, where the measured geometry would be
    thinner than a pixel and the supersampled version turns into a blur."""
    image = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)

    for y in range(size):
        t = y / max(1, size - 1)
        colour = tuple(int(round(background_top[i] + (background_bottom[i] - background_top[i]) * t)) for i in range(3))
        draw.line([(0, y), (size, y)], fill=colour + (255,))

    bar_w = 2 if size <= 20 else 3
    gap = 1
    total = bar_w * 5 + gap * 4
    x0 = max(1, (size - total) // 2)
    bottom = size - 2
    if size <= 16:
        heights = [3, 6, 9, 6, 3]
    elif size <= 20:
        heights = [4, 7, 10, 7, 4]
    else:
        heights = [5, 9, 13, 9, 5]
    for index, height in enumerate(heights):
        x = x0 + index * (bar_w + gap)
        draw.rectangle([x, bottom - height, x + bar_w - 1, bottom], fill=bar_colour)

    return image


def render(size, background_top=TOP_GRADIENT, background_bottom=BOTTOM_GRADIENT,
           bar_colour=(255, 255, 255, 255)):
    if size <= 24:
        return render_pixel(size, background_top, background_bottom, bar_colour)

    big = size * SUPERSAMPLE
    image = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)

    for y in range(big):
        t = y / max(1, big - 1)
        colour = tuple(int(round(background_top[i] + (background_bottom[i] - background_top[i]) * t)) for i in range(3))
        draw.line([(0, y), (big, y)], fill=colour + (255,))

    # Sub-16 px: the measured bars would be thinner than a pixel, so widen them a
    # little and keep at least one pixel of air between neighbours.
    bar_w = BAR_W
    pitch = PITCH
    left = LEFT

    for index, height in enumerate(HEIGHTS):
        x0 = (left + index * pitch) * big
        w = bar_w * big
        h = max(height, 0.10) * big
        y1 = BOTTOM * big
        y0 = y1 - h
        radius = w / 2
        draw.rounded_rectangle([x0, y0, x0 + w, y1], radius=radius, fill=bar_colour)

    return image.resize((size, size), Image.LANCZOS)


def write_ico(path, images):
    """ICO with PNG payloads (Vista and later read those fine)."""
    payloads = []
    for image in images:
        tmp = path + ".tmp.png"
        image.save(tmp, format="PNG")
        payloads.append((image.width, open(tmp, "rb").read()))
        os.remove(tmp)

    header = struct.pack("<HHH", 0, 1, len(payloads))
    offset = 6 + 16 * len(payloads)
    entries = b""
    body = b""
    for width, data in payloads:
        entries += struct.pack("<BBBBHHII", width % 256, width % 256, 0, 0, 1, 32, len(data), offset)
        offset += len(data)
        body += data
    with open(path, "wb") as handle:
        handle.write(header + entries + body)


def build(out_dir):
    variants = {
        # app icon, taskbar button, window icon
        "icon.ico": dict(),
        # tray: processing (light theme) and processing (dark theme). The dark one
        # keeps the original FxSound red (#E63462) so the two themes stay apart at a
        # glance, exactly like the title bar logo.
        "blue_logo.ico": dict(),
        "red_logo.ico": dict(background_top=(230, 52, 98), background_bottom=(199, 34, 78)),
        # tray: power on, nothing playing
        "white_logo.ico": dict(bar_colour=(255, 255, 255, 215)),
        # tray: power off
        "gray_logo.ico": dict(background_top=(186, 191, 196), background_bottom=(160, 166, 172)),
    }
    for name, options in variants.items():
        images = [render(size, **options) for size in SIZES]
        write_ico(os.path.join(out_dir, name), images)
        print("wrote", name)


if __name__ == "__main__":
    build(sys.argv[1] if len(sys.argv) > 1 else ".")
