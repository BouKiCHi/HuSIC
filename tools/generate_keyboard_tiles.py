from pathlib import Path
width,height=224,40
natural=[0,2,4,5,7,9,11]
black=[(1,1),(2,3),(4,6),(5,8),(6,10)]
keys=[[(0,0) for x in range(width)] for y in range(height)]
for y in range(height):
 for x in range(width):
  w=x//16; ux=x%16
  n=12*(w//7)+natural[w%7]
  col=2 if ux in (0,15) or y in (0,39) else (4 if ux==14 or y==38 else 3)
  keys[y][x]=(n,col)
for oct in range(2):
 for w,n in black:
  mid=16*(w+7*oct)
  for y in range(24):
   for x in range(mid-5,mid+5):
    col=2 if x in (mid-5,mid+4) or y==23 else (7 if x==mid+3 or y==22 else 6)
    keys[y][x]=(n+12*oct,col)
tiles=[]
def tile(x,y,n):
 rows=[]
 for iy in range(y,y+8):
  vals=[]
  for ix in range(x,x+8):
   note,col=keys[iy][ix]
   if note==n:
    col={3:5,4:9,6:8,7:9}.get(col,col)
   vals.append(col)
  rows.append(vals)
 out=[]
 for p in (0,2):
  for row in rows:
   for q in range(p,p+2):
    out.append(sum(((j>>q)&1)<<(7-i) for i,j in enumerate(row)))
 key=bytes(out)
 if key not in tiles: tiles.append(key)
 return tiles.index(key)
base=[tile(x,y,-1) for y in range(0,height,8) for x in range(0,width,8)]
deltas=[]
starts=[0]
for n in range(24):
 for i,(y,x) in enumerate((y,x) for y in range(0,height,8) for x in range(0,width,8)):
  t=tile(x,y,n)
  if base[i]!=t: deltas.extend((i,t))
 starts.append(len(deltas))
def lamp(color):
    rows=[[color if (x-3.5)**2+(y-3.5)**2 < 10 else 0
           for x in range(8)] for y in range(8)]
    tile=bytes(sum(((v >> plane)&1) << (7-i) for i,v in enumerate(row))
               for pair in (0,2) for row in rows for plane in (pair,pair+1))
    tiles.append(tile)
    return len(tiles)-1

lamp_off=lamp(7)
lamp_on=lamp(5)

def arr(name,kind,vals):
 return 'const '+kind+' '+name+'[] = {\n'+''.join('    '+', '.join(str(a) for a in vals[i:i+16])+',\n' for i in range(0,len(vals),16)).rstrip(',\n')+'\n};\n'
s='/* Generated 4bpp PCE background tiles and sparse key updates. */\n'
s+=f'#define KEYS_TILE_WORDS {len(tiles)*16}\n'
s+=f'#define KEYS_LAMP_OFF {lamp_off}\n#define KEYS_LAMP_ON {lamp_on}\n'
s+='extern int keys_tiles[];\n'
dib='; Generated PCE tiles; kept out of the song-data bank.\n    .proc _keys_tiles\n'
for t in tiles:
    dib += '    .db '+', '.join(f'${x:02x}' for x in t[:16])+'\n'
    dib += '    .db '+', '.join(f'${x:02x}' for x in t[16:])+'\n'
dib+='    .endp\n'
Path('hescode/keyboard_tiles.asm').write_text(dib)
s+=arr('keys_default','char',base)
s+=arr('keys_delta','char',deltas)
s+=arr('keys_start','int',starts)
Path('src/husic/keyboard_tiles.h').write_text(s)
print(f'{len(tiles)} tiles; {len(deltas)} delta bytes')
