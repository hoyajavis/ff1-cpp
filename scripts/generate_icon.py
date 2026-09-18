import struct
import os

def create_crystal_icon(filepath):
    os.makedirs(os.path.dirname(filepath), exist_ok=True)
    
    # Generate 32x32 RGBA image
    w, h = 32, 32
    pixels_32 = []
    
    for y in range(h):
        for x in range(w):
            # Coordinates relative to center (15.5, 15.5)
            dx = abs(x - 15.5)
            dy = abs(y - 15.5)
            
            # Crystal Diamond shape: dx/11 + dy/14 <= 1.0
            val = (dx / 10.5) + (dy / 13.5)
            if val <= 1.0:
                # Inner crystal facets
                # Top facets vs bottom facets
                is_top = y < 16
                is_left = x < 16
                
                # Center vertical ridge
                if dx <= 1.5:
                    # Bright central facet
                    r, g, b, a = 240, 255, 255, 255
                elif is_left and is_top:
                    # Top-left highlight facet
                    r, g, b, a = 140, 220, 255, 255
                elif not is_left and is_top:
                    # Top-right facet
                    r, g, b, a = 70, 160, 240, 255
                elif is_left and not is_top:
                    # Bottom-left facet
                    r, g, b, a = 40, 120, 220, 255
                else:
                    # Bottom-right shadow facet
                    r, g, b, a = 20, 80, 180, 255
                    
                # Highlight sparkles near tip
                if y in (3, 4) and 14 <= x <= 17:
                    r, g, b, a = 255, 255, 255, 255
                # Outer edge border
                if val >= 0.88:
                    r, g, b = int(r * 0.5), int(g * 0.5), int(b * 0.5)
            else:
                # Transparent outside
                r, g, b, a = 0, 0, 0, 0
                
            pixels_32.append((r, g, b, a))

    # Generate 16x16 by downsampling
    w16, h16 = 16, 16
    pixels_16 = []
    for y in range(h16):
        for x in range(w16):
            # Sample 2x2 block
            block = [
                pixels_32[(y*2)*32 + (x*2)],
                pixels_32[(y*2)*32 + (x*2+1)],
                pixels_32[(y*2+1)*32 + (x*2)],
                pixels_32[(y*2+1)*32 + (x*2+1)],
            ]
            avg_a = sum(p[3] for p in block) // 4
            if avg_a > 30:
                avg_r = sum(p[0] * p[3] for p in block) // max(1, sum(p[3] for p in block))
                avg_g = sum(p[1] * p[3] for p in block) // max(1, sum(p[3] for p in block))
                avg_b = sum(p[2] * p[3] for p in block) // max(1, sum(p[3] for p in block))
                pixels_16.append((avg_r, avg_g, avg_b, avg_a))
            else:
                pixels_16.append((0, 0, 0, 0))

    def make_bmp_data(w, h, pixels):
        # BITMAPINFOHEADER (40 bytes) + BGRA pixel array (bottom-to-top) + 1bpp AND mask
        bi_size = 40
        bi_width = w
        bi_height = h * 2  # Double height for icon XOR+AND masks
        bi_planes = 1
        bi_bit_count = 32
        bi_compression = 0
        bi_size_image = w * h * 4
        bi_x_pels = 0
        bi_y_pels = 0
        bi_clr_used = 0
        bi_clr_important = 0
        
        header = struct.pack('<IIIHHIIIIII',
            bi_size, bi_width, bi_height, bi_planes, bi_bit_count,
            bi_compression, bi_size_image, bi_x_pels, bi_y_pels,
            bi_clr_used, bi_clr_important
        )
        
        # Pixels in BGRA, bottom row first
        pixel_bytes = bytearray()
        for y in reversed(range(h)):
            for x in range(w):
                r, g, b, a = pixels[y * w + x]
                pixel_bytes.extend([b, g, r, a])
                
        # 1bpp AND mask (all zeros for 32-bit alpha)
        and_row_bytes = (w + 31) // 32 * 4
        and_mask = bytes(and_row_bytes * h)
        
        return header + bytes(pixel_bytes) + and_mask

    bmp32 = make_bmp_data(32, 32, pixels_32)
    bmp16 = make_bmp_data(16, 16, pixels_16)
    
    # ICONDIR (6 bytes): reserved(0), type(1=icon), count(2)
    icondir = struct.pack('<HHH', 0, 1, 2)
    
    # 2 ICONDIRENTRY (16 bytes each)
    offset16 = 6 + 16 * 2
    offset32 = offset16 + len(bmp16)
    
    entry16 = struct.pack('<BBBBHHII',
        16, 16, 0, 0, 1, 32, len(bmp16), offset16
    )
    entry32 = struct.pack('<BBBBHHII',
        32, 32, 0, 0, 1, 32, len(bmp32), offset32
    )
    
    with open(filepath, 'wb') as f:
        f.write(icondir)
        f.write(entry16)
        f.write(entry32)
        f.write(bmp16)
        f.write(bmp32)

if __name__ == '__main__':
    create_crystal_icon('resources/ff1.ico')
    print('Generated resources/ff1.ico successfully.')
