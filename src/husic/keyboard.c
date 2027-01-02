/* Nine-octave simultaneous PCE note monitor. Input and drawing run in the player loop. */
#include "keyboard_tiles.h"

#asm
    .include "keyboard_tiles.asm"

; The music IRQ disables the stock VSync handler, so its cached joy state
; won't update during playback. Poll in the player loop, not in the driver.
    .proc _keys_poll
      jsr read_joypad
      ldx joytrg
      cla
      rts
    .endp
#endasm

#define KEYS_X 2
#define KEYS_Y 8
#define KEYS_OCTAVES 9
#define KEYS_CELLS 28
#define KEYS_CG 0x3000
#define KEYS_TILE_BASE 0x0300
#define KEYS_LAMP_Y 5
#define KEYS_LABEL_Y 8
#define KEYS_REST 255
#define KEYS_NOISE 254
#define KEYS_PCM 253
#define KEYS_UNKNOWN 252

char keys_track;
char keys_lamp_bits;
char keys_detail;
char keys_refresh;
char keys_raw[MAX_CH];
char keys_volume[MAX_CH];
int keys_masks[KEYS_OCTAVES];
int keys_next[KEYS_OCTAVES];

const char keys_names[] = { 67,32,67,35,68,32,68,35,69,32,70,32,70,35,71,32,71,35,65,32,65,35,66,32 };
const char keys_oct_x[] = { 2,9,16,2,9,16,2,9,16 };
const char keys_oct_y[] = { 8,8,8,13,13,13,18,18,18 };
const char keys_status_y[] = { 8,10,13,15,18,20 };

keys_set_track(track)
int track;
{
    put_char(' ', 2 + keys_track * 5, KEYS_LAMP_Y);
    keys_track = track;
    if (keys_detail) {
        put_char('>', 2 + track * 5, KEYS_LAMP_Y);
        put_char('A' + track, 8, KEYS_LABEL_Y);
    }
    keys_refresh = 0;
}

keys_cell(oct, index, tile)
int oct, index, tile;
{
    put_raw(KEYS_TILE_BASE + tile, keys_oct_x[oct] + keys_cell_x[index], keys_oct_y[oct] + keys_cell_y[index]);
}

/* Compose the complete cell state: a black key can share a tile with
   a white key, and multiple tracks can play the same pitch. */
keys_draw_octave(oct, old, mask)
int oct, old, mask;
{
    int i, state, changed;
    changed = old ^ mask;
    for (i = 0; i < KEYS_CELLS; i++) {
        if (changed & keys_cell_mask[i]) {
            state = 0;
            if (mask & keys_cell_a[i]) state |= 1;
            if (mask & keys_cell_b[i]) state |= 2;
            if (mask & keys_cell_c[i]) state |= 4;
            keys_cell(oct, i, keys_cell_tiles[i * 8 + state]);
        }
    }
}

keys_status_note(ch, raw)
int ch, raw;
{
    int y, n;
    y = keys_status_y[ch];
    if (raw == KEYS_NOISE)
        put_string("NOISE", 26, y);
    else if (raw == KEYS_PCM)
        put_string("PCM  ", 26, y);
    else if (raw == KEYS_REST)
        put_string("REST ", 26, y);
    else {
        n = (raw & 15) * 2;
        put_char(keys_names[n], 26, y);
        put_char(keys_names[n + 1], 27, y);
        put_char(' ', 28, y);
        put_char('o', 29, y);
        put_char('0' + (raw >> 4), 30, y);
    }
}

keys_read_note(ch)
int ch;
{
    int raw;
    if (pcm_check(ch)) return KEYS_PCM;
    if (ch_lastcmd[ch] >= 0x90) return KEYS_REST;
    if (ch >= 4 && ui_noise_active[ch - 4]) return KEYS_NOISE;
    raw = note_data[ch];
    if ((raw >> 4) > 8 || (raw & 15) >= 12) return KEYS_REST;
    return raw;
}

keys_page()
{
    int i, oct;
    for (i = 7; i < 23; i++)
        put_string("                               ", 1, i);
    if (keys_detail) {
        put_string("TRACK A  /  PARAMETERS", 2, KEYS_LABEL_Y);
        put_string("MODE", 2, 11);
        put_string("WAVE #", 20, 11);
        put_string("VOLUME", 2, 13);
        put_string("PAN L/R", 16, 13);
        put_char('/', 27, 13);
        put_string("DRIVER / HEX", 2, 16);
        put_string("CMD", 2, 18);
        put_string("WAIT", 10, 18);
        put_string("FREQ", 20, 18);
        put_string("BANK", 2, 20);
        put_string("SEQ ADDR", 13, 20);
    } else {
        put_string("ALL TRACKS / NOTE MONITOR", 2, 7);
        for (oct = 0; oct < KEYS_OCTAVES; oct++) {
            keys_masks[oct] = 0;
            for (i = 0; i < KEYS_CELLS; i++)
                keys_cell(oct, i, keys_cell_tiles[i * 8]);
            put_char('o', keys_oct_x[oct], keys_oct_y[oct] + 4);
            put_char('0' + oct, keys_oct_x[oct] + 1, keys_oct_y[oct] + 4);
        }
        for (i = 0; i < MAX_CH; i++) {
            put_char('A' + i, 23, keys_status_y[i]);
            put_char(':', 24, keys_status_y[i]);
            put_string("VOL", 23, keys_status_y[i] + 1);
            keys_raw[i] = KEYS_UNKNOWN;
            keys_volume[i] = KEYS_UNKNOWN;
        }
    }
    keys_set_track(keys_track);
}

keys_parameters()
{
    int ch, bal, mode;
    ch = keys_track;
    mode = 0;
    if (pcm_check(ch))
        mode = 2;
    else if (ch >= 4 && ui_noise_active[ch - 4])
        mode = 1;

    if (mode == 2) {
        put_string("PCM  ", 8, 11);
        put_string("--", 9, 13);
    } else {
        if (mode == 1)
            put_string("NOISE", 8, 11);
        else
            put_string("WAVE ", 8, 11);
        put_number(ch_lastvol[ch] & 31, 2, 9, 13);
    }
    if (mode != 0)
        put_string("---", 27, 11);
    else if (ch_lasttone[ch] == 255)
        put_string("DEF", 27, 11);
    else
        put_number(ch_lasttone[ch], 3, 27, 11);

    bal = panpod[ch];
    put_number((bal >> 4) & 15, 2, 24, 13);
    put_number(bal & 15, 2, 29, 13);
    put_hex(ch_lastcmd[ch], 2, 6, 18);
    put_hex(ch_cnt[ch], 2, 15, 18);
    put_hex(seq_freq[ch], 4, 25, 18);
    put_hex(ch_bank[ch], 2, 7, 20);
    put_hex(seq_pos[ch], 4, 23, 20);
}

keys_init()
{
    int i;
    set_color_rgb(2, 1, 2, 3);
    set_color_rgb(3, 7, 7, 6);
    set_color_rgb(4, 4, 5, 5);
    set_color_rgb(5, 1, 7, 6);
    set_color_rgb(6, 0, 1, 2);
    set_color_rgb(7, 2, 3, 4);
    set_color_rgb(8, 7, 5, 1);
    set_color_rgb(9, 1, 5, 5);
    load_vram(KEYS_CG, keys_tiles, KEYS_TILE_WORDS);
    for (i = 0; i < MAX_CH; i++) {
        put_char('A' + i, 3 + i * 5, KEYS_LAMP_Y);
        put_raw(KEYS_TILE_BASE + KEYS_LAMP_OFF, 4 + i * 5, KEYS_LAMP_Y);
    }
    keys_track = 0;
    keys_lamp_bits = 0;
    keys_detail = 0;
    keys_page();
    put_string("SEL:VIEW  RUN:PAUSE  II:MENU", 2, 23);
}

keys_tick_pad(pad)
int pad;
{
    int raw, oct, i, lights, bit, vol;
    if (keys_detail) {
        if (pad & JOY_LEFT) {
            if (keys_track == 0) keys_set_track(MAX_CH - 1);
            else keys_set_track(keys_track - 1);
        } else if (pad & JOY_RGHT) {
            if (keys_track == MAX_CH - 1) keys_set_track(0);
            else keys_set_track(keys_track + 1);
        }
    }
    lights = 0;
    bit = 1;
    for (i = 0; i < MAX_CH; i++) {
        if (ch_lastcmd[i] < 0x90) lights |= bit;
        if ((lights ^ keys_lamp_bits) & bit) {
            if (lights & bit)
                put_raw(KEYS_TILE_BASE + KEYS_LAMP_ON, 4 + i * 5, KEYS_LAMP_Y);
            else
                put_raw(KEYS_TILE_BASE + KEYS_LAMP_OFF, 4 + i * 5, KEYS_LAMP_Y);
        }
        bit <<= 1;
    }
    keys_lamp_bits = lights;

    if (pad & JOY_SLCT) {
        keys_detail = !keys_detail;
        keys_page();
    }
    if (keys_detail) {
        if (keys_refresh == 0) {
            keys_parameters();
            keys_refresh = 5;
        } else keys_refresh--;
        return;
    }
    for (oct = 0; oct < KEYS_OCTAVES; oct++) keys_next[oct] = 0;
    for (i = 0; i < MAX_CH; i++) {
        raw = keys_read_note(i);
        if (raw < 0x90)
            keys_next[raw >> 4] |= keys_note_bits[raw & 15];
        if (raw != keys_raw[i]) {
            keys_status_note(i, raw);
            keys_raw[i] = raw;
        }
        if (raw == KEYS_PCM) vol = 255;
        else vol = ch_lastvol[i] & 31;
        if (keys_refresh == 0 || vol == 255 || keys_volume[i] == 255 || keys_volume[i] == KEYS_UNKNOWN) {
            if (vol != keys_volume[i]) {
                if (vol == 255) put_string("--", 27, keys_status_y[i] + 1);
                else put_number(vol, 2, 27, keys_status_y[i] + 1);
                keys_volume[i] = vol;
            }
        }
    }
    if (keys_refresh == 0) keys_refresh = 5;
    else keys_refresh--;
    for (oct = 0; oct < KEYS_OCTAVES; oct++) {
        if (keys_next[oct] != keys_masks[oct]) {
            keys_draw_octave(oct, keys_masks[oct], keys_next[oct]);
            keys_masks[oct] = keys_next[oct];
        }
    }
}

/* Keep the existing host test entry point. */
keys_tick()
{
    keys_tick_pad(keys_poll());
}
