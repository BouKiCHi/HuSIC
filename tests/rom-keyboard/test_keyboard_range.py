"""Host test for the HuC all-track keyboard monitor (requires GCC or MSVC)."""
from pathlib import Path
import re
import argparse
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
STUB = r"""
#include <assert.h>
#include <string.h>
#include <stdio.h>
#define MAX_CH 6
#define JOY_LEFT 1
#define JOY_RGHT 2
#define JOY_SLCT 4
unsigned char ch_lastcmd[6], ch_lastvol[6], ch_lasttone[6], panpod[6];
unsigned char ch_cnt[6], ch_bank[6], note_data[6], ui_noise_active[2];
int seq_freq[6], seq_pos[6], pcm[6], pad, screen[24][32], keys_tiles[1];
int keys_poll() { int p=pad; pad=0; return p; }
int pcm_check(int ch) { return pcm[ch]; }
void put_char(int c,int x,int y) { assert(x>=0 && x<32 && y>=0 && y<24); screen[y][x]=c; }
void put_raw(int c,int x,int y) { put_char(c,x,y); }
void put_string(const char *s,int x,int y) { while(*s) put_char(*s++,x++,y); }
void put_number(int v,int n,int x,int y) { char s[16];snprintf(s,sizeof(s),"%*d",n,v);put_string(s,x,y); }
void put_hex(int v,int n,int x,int y) { char s[16];snprintf(s,sizeof(s),"%0*X",n,v);put_string(s,x,y); }
void set_color_rgb(int a,int b,int c,int d) { (void)a;(void)b;(void)c;(void)d; }
void load_vram(int a,int *b,int c) { (void)a;(void)b;(void)c; }
"""
CHECK = r"""
void check_octave(int o,int m) {
    int i,k,t;
    for(i=0;i<KEYS_CELLS;i++) {
        k=!!(m&keys_cell_a[i])+2*!!(m&keys_cell_b[i])+4*!!(m&keys_cell_c[i]);
        t=keys_cell_tiles[i*8+k];
        assert(screen[keys_oct_y[o]+keys_cell_y[i]][keys_oct_x[o]+keys_cell_x[i]]==KEYS_TILE_BASE+t);
    }
}
void check_frame() {
    int o,ch,m[9]={0},r;
    for(ch=0;ch<6;ch++) {
        r=keys_read_note(ch);
        if(r<0x90)m[r>>4]|=1<<(r&15);
    }
    for(o=0;o<9;o++) {
        assert(keys_masks[o]==m[o]);check_octave(o,m[o]);
        assert(screen[keys_oct_y[o]+4][keys_oct_x[o]]=='o');
        assert(screen[keys_oct_y[o]+4][keys_oct_x[o]+1]=='0'+o);
    }
}
int main() {
    int o,n,m,ch;
    memset(ch_lastcmd,255,sizeof(ch_lastcmd));
    keys_init();keys_tick();check_frame();
    /* Every possible chord in a single octave, including adjacent keys. */
    for(m=0;m<4096;m++) {
        keys_draw_octave(0,m?m-1:0,m);
        check_octave(0,m);
    }
    keys_draw_octave(0,4095,0);check_frame();
    /* Every note position and note name in the all-track view. */
    ch_lastcmd[0]=0;
    for(o=0;o<9;o++) for(n=0;n<12;n++) {
        note_data[0]=(o<<4)|n;keys_tick();check_frame();
        assert(screen[keys_status_y[0]][26]==keys_names[n*2]);
        assert(screen[keys_status_y[0]][27]==keys_names[n*2+1]);
        assert(screen[keys_status_y[0]][29]=='o');
        assert(screen[keys_status_y[0]][30]=='0'+o);
    }
    /* Same note on two channels; rest on one leaves other active. */
    for(ch=0;ch<6;ch++){ch_lastcmd[ch]=0;note_data[ch]=0x22+ch;ch_lastvol[ch]=ch+10;}
    note_data[1]=note_data[0];keys_tick();check_frame();
    ch_lastcmd[0]=255;keys_tick();check_frame();assert(keys_masks[2]&4);
    ch_lastcmd[1]=255;keys_tick();check_frame();assert(!(keys_masks[2]&4));
    /* Noise, PCM, mode changes, volume, across-octave simultaneous notes. */
    ui_noise_active[0]=1;pcm[5]=1;keys_tick();check_frame();
    assert(screen[keys_status_y[4]][26]=='N');assert(screen[keys_status_y[5]][26]=='P');
    assert(screen[keys_status_y[5]+1][27]=='-');
    ui_noise_active[0]=0;pcm[5]=0;ch_lastcmd[0]=0;note_data[0]=0;note_data[5]=0x8b;
    for(n=0;n<7;n++)keys_tick();
    check_frame();assert(keys_masks[0]&1);assert(keys_masks[8]&(1<<11));
    assert(screen[keys_status_y[5]+1][27]=='1' && screen[keys_status_y[5]+1][28]=='5');
    /* Track choice works in detail view only, then all notes return. */
    pad=JOY_RGHT;keys_tick();assert(keys_track==0);
    pad=JOY_SLCT;keys_tick();assert(keys_detail);
    pad=JOY_LEFT;keys_tick();assert(keys_track==5);
    pad=JOY_SLCT;keys_tick();assert(!keys_detail);check_frame();
    puts("4096 chord states, 108 notes, overlaps, rests, noise/PCM, volume and detail switching passed.");
    return 0;
}
"""
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--msvc", action="store_true", help="use cl from a Visual Studio developer command prompt")
    args = parser.parse_args()
    code = (ROOT / "src/husic/keyboard.c").read_text()
    code = re.sub(r"#asm.*?#endasm", "", code, flags=re.S)
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp) / "test.c"
        exe = Path(tmp) / ("test.exe" if os.name == "nt" else "test")
        src.write_text(STUB + code + CHECK)
        if args.msvc:
            subprocess.run(["cl", "/nologo", "/TC", "/J", "/w", "/I"+str(ROOT/"src/husic"), str(src), "/Fe:"+str(exe)], cwd=tmp, check=True)
        else:
            subprocess.run(["gcc", "-std=gnu89", "-funsigned-char", "-w", "-I", str(ROOT/"src/husic"), str(src), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
if __name__ == "__main__":
    main()
