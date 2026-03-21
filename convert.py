import sys
import freetype

def convert(ttf_file, size, out_file):
    face = freetype.Face(ttf_file)
    DPI = 141
    face.set_char_size(size * 64, 0, DPI, 0)
    
    fontName = out_file.split('/')[-1].split('.')[0]
    out = open(out_file, "w")
    
    out.write(f"const uint8_t {fontName}Bitmaps[] PROGMEM = {{\n  ")
    
    first = 32
    last = 126
    
    bitmapOffset = 0
    glyphs = []
    
    row = 0
    sum_b = 0
    bit = 0x80
    firstCall = True
    
    def enbit(val):
        nonlocal sum_b, bit, firstCall, row
        if val:
            sum_b |= bit
        bit >>= 1
        if bit == 0:
            if not firstCall:
                row += 1
                if row >= 12:
                    out.write(",\n  ")
                    row = 0
                else:
                    out.write(", ")
            out.write(f"0x{sum_b:02X}")
            sum_b = 0
            bit = 0x80
            firstCall = False
            
    for i in range(first, last + 1):
        try:
            face.load_char(chr(i), freetype.FT_LOAD_RENDER | freetype.FT_LOAD_TARGET_MONO)
        except Exception as e:
            continue
        
        slot = face.glyph
        bitmap = slot.bitmap
        
        width = bitmap.width
        height = bitmap.rows
        
        g_xAdvance = slot.advance.x >> 6
        g_xOffset = slot.bitmap_left
        g_yOffset = 1 - slot.bitmap_top
        
        glyphs.append({
            'char': i,
            'offset': bitmapOffset,
            'w': width,
            'h': height,
            'xAdv': g_xAdvance,
            'xOff': g_xOffset,
            'yOff': g_yOffset
        })
        
        buf = bitmap.buffer
        pitch = bitmap.pitch
        
        for y in range(height):
            for x in range(width):
                byte_idx = y * pitch + (x // 8)
                bit_mask = 0x80 >> (x & 7)
                if len(buf) > byte_idx:
                    enbit(buf[byte_idx] & bit_mask)
                else:
                    enbit(0)
        
        # padding
        n = (width * height) & 7
        if n:
            n = 8 - n
            while n > 0:
                enbit(0)
                n -= 1
        
        bitmapOffset += (width * height + 7) // 8
        
    out.write(" };\n\n")
    
    out.write(f"const GFXglyph {fontName}Glyphs[] PROGMEM = {{\n")
    for j, g in enumerate(glyphs):
        out.write(f"  {{ {g['offset']:5d}, {g['w']:3d}, {g['h']:3d}, {g['xAdv']:3d}, {g['xOff']:4d}, {g['yOff']:4d} }}")
        if j < len(glyphs) - 1:
            out.write(f",   // 0x{g['char']:02X} '{chr(g['char'])}'\n")
        else:
            out.write(f" }}; // 0x{g['char']:02X} '{chr(g['char'])}'\n\n")
            
    out.write(f"const GFXfont {fontName} PROGMEM = {{\n")
    out.write(f"  (uint8_t  *){fontName}Bitmaps,\n")
    out.write(f"  (GFXglyph *){fontName}Glyphs,\n")
    if face.size.height == 0:
        out.write(f"  0x{first:02X}, 0x{last:02X}, {glyphs[0]['h']} }};\n\n")
    else:
        out.write(f"  0x{first:02X}, 0x{last:02X}, {face.size.height >> 6} }};\n\n")
        
if __name__ == '__main__':
    convert(sys.argv[1], int(sys.argv[2]), sys.argv[3])
