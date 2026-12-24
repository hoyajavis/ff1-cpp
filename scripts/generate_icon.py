import os
import struct


def render_crystal_rgba(size):
    """Render the blue FF1 crystal diamond icon at the given square size."""
    center = (size - 1) / 2.0
    rx = size * (10.5 / 32.0)
    ry = size * (13.5 / 32.0)
    pixels = []

    for y in range(size):
        for x in range(size):
            dx = abs(x - center)
            dy = abs(y - center)
            val = (dx / rx) + (dy / ry)
            if val <= 1.0:
                is_top = y < size / 2.0
                is_left = x < size / 2.0
                if dx <= max(1.0, size * (1.5 / 32.0)):
                    r, g, b, a = 240, 255, 255, 255
                elif is_left and is_top:
                    r, g, b, a = 140, 220, 255, 255
                elif not is_left and is_top:
                    r, g, b, a = 70, 160, 240, 255
                elif is_left and not is_top:
                    r, g, b, a = 40, 120, 220, 255
                else:
                    r, g, b, a = 20, 80, 180, 255

                tip_y0 = int(round(size * (3.0 / 32.0)))
                tip_y1 = int(round(size * (4.5 / 32.0)))
                if tip_y0 <= y <= tip_y1 and dx <= max(1.0, size * (2.0 / 32.0)):
                    r, g, b, a = 255, 255, 255, 255

                if val >= 0.88:
                    r, g, b = int(r * 0.5), int(g * 0.5), int(b * 0.5)
            else:
                r, g, b, a = 0, 0, 0, 0
            pixels.append((r, g, b, a))

    return pixels


def make_bmp_data(w, h, pixels):
    header = struct.pack(
        "<IIIHHIIIIII",
        40,
        w,
        h * 2,
        1,
        32,
        0,
        w * h * 4,
        0,
        0,
        0,
        0,
    )
    pixel_bytes = bytearray()
    for y in reversed(range(h)):
        for x in range(w):
            r, g, b, a = pixels[y * w + x]
            pixel_bytes.extend([b, g, r, a])

    and_row_bytes = (w + 31) // 32 * 4
    and_mask = bytes(and_row_bytes * h)
    return header + bytes(pixel_bytes) + and_mask


def create_crystal_icon(filepath):
    os.makedirs(os.path.dirname(filepath), exist_ok=True)
    sizes = [16, 32, 48, 256]
    images = [make_bmp_data(s, s, render_crystal_rgba(s)) for s in sizes]

    icondir = struct.pack("<HHH", 0, 1, len(sizes))
    offset = 6 + 16 * len(sizes)
    entries = []
    for s, data in zip(sizes, images):
        dim = 0 if s >= 256 else s
        entries.append(struct.pack("<BBBBHHII", dim, dim, 0, 0, 1, 32, len(data), offset))
        offset += len(data)

    with open(filepath, "wb") as f:
        f.write(icondir)
        for entry in entries:
            f.write(entry)
        for data in images:
            f.write(data)


if __name__ == "__main__":
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out_path = os.path.join(repo_root, "resources", "ff1.ico")
    create_crystal_icon(out_path)
    print(f"Generated {out_path} (16, 32, 48, 256 px) successfully.")
