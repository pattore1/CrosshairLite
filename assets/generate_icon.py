from pathlib import Path
import math
import struct
import zlib


SIZES = (16, 24, 32, 48, 64, 128, 256)
ICON_SIZE = 256
BACKGROUND_MARGIN = 12
BACKGROUND_RADIUS = 48
STROKE_WIDTH = 14
CENTER_RADIUS = 11
BACKGROUND = (11, 31, 51)
ACCENT = (59, 216, 200)
CENTER = (225, 255, 250)
SAMPLES = 4
SEGMENTS = (
    ((52, 128), (94, 128)),
    ((162, 128), (204, 128)),
    ((128, 52), (128, 94)),
    ((128, 162), (128, 204)),
)


def in_rounded_square(x, y):
    half = (ICON_SIZE - 2 * BACKGROUND_MARGIN) / (2 * ICON_SIZE)
    radius = BACKGROUND_RADIUS / ICON_SIZE
    qx = abs(x - 0.5) - (half - radius)
    qy = abs(y - 0.5) - (half - radius)
    outside = math.hypot(max(qx, 0), max(qy, 0))
    inside = min(max(qx, qy), 0)
    return outside + inside - radius <= 0


def near_segment(x, y, x1, y1, x2, y2, radius):
    dx = x2 - x1
    dy = y2 - y1
    length_squared = dx * dx + dy * dy
    projection = max(0, min(1, ((x - x1) * dx + (y - y1) * dy) / length_squared))
    nearest_x = x1 + projection * dx
    nearest_y = y1 + projection * dy
    return (x - nearest_x) ** 2 + (y - nearest_y) ** 2 <= radius * radius


def color_at(x, y):
    if not in_rounded_square(x, y):
        return None

    radius = STROKE_WIDTH / (2 * ICON_SIZE)
    segments = (
        (x1 / ICON_SIZE, y1 / ICON_SIZE, x2 / ICON_SIZE, y2 / ICON_SIZE)
        for (x1, y1), (x2, y2) in SEGMENTS
    )
    if any(near_segment(x, y, *segment, radius) for segment in segments):
        return ACCENT
    if (x - 0.5) ** 2 + (y - 0.5) ** 2 <= (CENTER_RADIUS / ICON_SIZE) ** 2:
        return CENTER
    return BACKGROUND


def rasterize(size):
    pixels = bytearray()
    sample_count = SAMPLES * SAMPLES
    for y in range(size):
        for x in range(size):
            sums = [0, 0, 0]
            covered = 0
            for sy in range(SAMPLES):
                py = (y + (sy + 0.5) / SAMPLES) / size
                for sx in range(SAMPLES):
                    px = (x + (sx + 0.5) / SAMPLES) / size
                    color = color_at(px, py)
                    if color is not None:
                        covered += 1
                        for channel in range(3):
                            sums[channel] += color[channel]
            if covered:
                pixels.extend(round(value / covered) for value in sums)
                pixels.append(round(255 * covered / sample_count))
            else:
                pixels.extend((0, 0, 0, 0))
    return bytes(pixels)


def png_chunk(kind, data):
    checksum = zlib.crc32(kind + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", checksum)


def encode_png(size, rgba):
    rows = b"".join(
        b"\0" + rgba[y * size * 4:(y + 1) * size * 4]
        for y in range(size)
    )
    header = struct.pack(">2I5B", size, size, 8, 6, 0, 0, 0)
    return (
        b"\x89PNG\r\n\x1a\n"
        + png_chunk(b"IHDR", header)
        + png_chunk(b"IDAT", zlib.compress(rows, 9))
        + png_chunk(b"IEND", b"")
    )


def build_ico():
    images = [(size, encode_png(size, rasterize(size))) for size in SIZES]
    directory_size = 6 + 16 * len(images)
    entries = []
    offset = directory_size
    for size, image in images:
        dimension = 0 if size == 256 else size
        entries.append(struct.pack(
            "<4B2H2I",
            dimension, dimension, 0, 0, 1, 32, len(image), offset
        ))
        offset += len(image)
    return (
        struct.pack("<3H", 0, 1, len(images))
        + b"".join(entries)
        + b"".join(image for _, image in images)
    )


def hex_color(color):
    return "#{:02X}{:02X}{:02X}".format(*color)


def build_svg():
    path_segments = []
    for (x1, y1), (x2, y2) in SEGMENTS:
        command = "h{}".format(x2 - x1) if y1 == y2 else "v{}".format(y2 - y1)
        path_segments.append("M{} {}{}".format(x1, y1, command))
    path_data = "".join(path_segments)
    side = ICON_SIZE - 2 * BACKGROUND_MARGIN
    return """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {0} {0}">
  <rect x="{1}" y="{1}" width="{2}" height="{2}" rx="{3}" fill="{4}"/>
  <path d="{5}" fill="none" stroke="{6}" stroke-linecap="round" stroke-width="{7}"/>
  <circle cx="{8}" cy="{8}" r="{9}" fill="{10}"/>
</svg>
""".format(
        ICON_SIZE, BACKGROUND_MARGIN, side, BACKGROUND_RADIUS,
        hex_color(BACKGROUND), path_data, hex_color(ACCENT), STROKE_WIDTH,
        ICON_SIZE // 2, CENTER_RADIUS, hex_color(CENTER)
    )


if __name__ == "__main__":
    base = Path(__file__).resolve().parent
    icon_path = base / "CrosshairLite.ico"
    svg_path = base / "CrosshairLite.svg"
    icon_path.write_bytes(build_ico())
    svg_path.write_text(build_svg(), encoding="utf-8")
    print("Generated {} and {}".format(icon_path, svg_path))
