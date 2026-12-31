"""Generate one-octave tiles reused by the nine-octave monitor."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
width, height = 56, 32
natural = [0, 2, 4, 5, 7, 9, 11]
black = [(1, 1), (2, 3), (4, 6), (5, 8), (6, 10)]
pixels = []
for y in range(height):
    row = []
    for x in range(width):
        note = natural[x // 8]
        color = 2 if x % 8 == 0 or y in (0, height - 1) else 4 if x % 8 == 7 or y == height - 2 else 3
        row.append((note, color))
    pixels.append(row)
for white, note in black:
    mid = 8 * white
    for y in range(19):
        for x in range(mid - 2, mid + 3):
            color = 2 if x in (mid - 2, mid + 2) or y == 18 else 7 if x == mid + 1 or y == 17 else 6
            pixels[y][x] = (note, color)

tiles = []
def encode(rows):
    key = bytes(sum(((v >> plane) & 1) << (7 - i) for i, v in enumerate(row))
                for pair in (0, 2) for row in rows for plane in (pair, pair + 1))
    if key not in tiles:
        tiles.append(key)
    return tiles.index(key)

masks, bits_a, bits_b, bits_c, variants = [], [], [], [], []
for y in range(0, height, 8):
    for x in range(0, width, 8):
        cell = [r[x:x+8] for r in pixels[y:y+8]]
        notes = sorted({note for row in cell for note, color in row
                        if color in (3, 4, 6, 7)})
        assert len(notes) <= 3
        bits = [1 << note for note in notes] + [0] * (3-len(notes))
        masks.append(sum(bits))
        bits_a.append(bits[0]); bits_b.append(bits[1]); bits_c.append(bits[2])
        for state in range(8):
            active = {n for i,n in enumerate(notes) if state & (1 << i)}
            variants.append(encode([[{3:5,4:9,6:8,7:9}.get(color,color) if note in active else color
                                     for note,color in row] for row in cell]))

def lamp(color):
    return encode([[color if (x-3.5)**2+(y-3.5)**2 < 10 else 0 for x in range(8)] for y in range(8)])

off, on = lamp(7), lamp(5)
assert len(tiles) < 256
def arr(name, kind, vals):
    return 'const '+kind+' '+name+'[] = {\n'+',\n'.join('    '+', '.join(map(str,vals[i:i+16])) for i in range(0,len(vals),16))+'\n};\n'
h = '/* Generated PCE tiles and per-cell simultaneous-key variants. */\n'
h += f'#define KEYS_TILE_WORDS {len(tiles)*16}\n#define KEYS_LAMP_OFF {off}\n#define KEYS_LAMP_ON {on}\nextern int keys_tiles[];\n'
for n,kind,v in [('keys_cell_mask','int',masks),('keys_cell_a','int',bits_a),('keys_cell_b','int',bits_b),('keys_cell_c','int',bits_c),('keys_cell_tiles','char',variants),('keys_note_bits','int',[1<<i for i in range(12)]),('keys_cell_x','char',[i%7 for i in range(28)]),('keys_cell_y','char',[i//7 for i in range(28)])]:
    h += arr(n,kind,v)
asm = '; Generated PCE tiles; kept out of the song-data bank.\n    .proc _keys_tiles\n'
for t in tiles:
    for i in (0,16):
        asm += '    .db '+', '.join(f'${v:02x}' for v in t[i:i+16])+'\n'
asm += '    .endp\n'
(ROOT/'hescode/keyboard_tiles.asm').write_text(asm)
(ROOT/'src/husic/keyboard_tiles.h').write_text(h)
print(f'{len(tiles)} tiles; {len(variants)} cell variants')
