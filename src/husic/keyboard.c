/* Two-octave PCE note monitor. Input and drawing run in the player loop. */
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
#define KEYS_Y 11
#define KEYS_W 28
#define KEYS_SIZE 140
#define KEYS_CG 0x3000
#define KEYS_TILE_BASE 0x0300
#define KEYS_LAMP_Y 5
#define KEYS_LABEL_Y 8

char keys_last;
char keys_track;
char keys_lamp_bits;
char keys_was_noise;
char keys_detail;
char keys_refresh;


keys_set_track(track)
int track;
{
    put_char(' ', 2 + keys_track * 5, KEYS_LAMP_Y);
    keys_track = track;
    put_char('>', 2 + track * 5, KEYS_LAMP_Y);
    put_char('A' + track, 8, KEYS_LABEL_Y);
    keys_refresh = 0;
}

keys_cell(index, tile)
int index, tile;
{
    put_raw(KEYS_TILE_BASE + tile, KEYS_X + index % KEYS_W, KEYS_Y + index / KEYS_W);
}

keys_draw(note, active)
int note, active;
{
    int i, index;
    i = keys_start[note];
    while (i < keys_start[note + 1]) {
        index = keys_delta[i++];
        if (active)
            keys_cell(index, keys_delta[i]);
        else
            keys_cell(index, keys_default[index]);
        i++;
    }
}

/* The top title and track lamps stay in place when the view changes. */
keys_page()
{
    int i;
    for (i = KEYS_LABEL_Y; i < 23; i++)
        put_string("                                  ", 1, i);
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
        put_string("TRACK A  /  NOTE MONITOR", 2, KEYS_LABEL_Y);
        put_string("C4", 2, 17);
        put_string("C5", 16, 17);
        for (i = 0; i < KEYS_SIZE; i++)
            keys_cell(i, keys_default[i]);
        keys_last = 255;
        keys_was_noise = 0;
    }
    put_char('A' + keys_track, 8, KEYS_LABEL_Y);
    keys_refresh = 0;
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
    set_color_rgb(2, 1, 2, 3);  /* outlines */
    set_color_rgb(3, 7, 7, 6);  /* white keys */
    set_color_rgb(4, 4, 5, 5);  /* white-key edge */
    set_color_rgb(5, 1, 7, 6);  /* active white */
    set_color_rgb(6, 0, 1, 2);  /* black keys */
    set_color_rgb(7, 2, 3, 4);  /* black-key edge */
    set_color_rgb(8, 7, 5, 1);  /* active black */
    set_color_rgb(9, 1, 5, 5);  /* active edge */
    load_vram(KEYS_CG, keys_tiles, KEYS_TILE_WORDS);
    for (i = 0; i < MAX_CH; i++) {
        put_char('A' + i, 3 + i * 5, KEYS_LAMP_Y);
        put_raw(KEYS_TILE_BASE + KEYS_LAMP_OFF, 4 + i * 5, KEYS_LAMP_Y);
    }
    keys_track = 0;
    keys_lamp_bits = 0;
    keys_detail = 0;
    keys_page();
    keys_set_track(0);
    put_string("SELECT: VIEW   L/R: TRACK", 2, 23);
}

keys_tick()
{
    int note, octave, semitone, i, pad, noise;
    int lights, bit;
    pad = keys_poll();
    if (pad & JOY_LEFT) {
        if (keys_track == 0)
            keys_set_track(MAX_CH - 1);
        else
            keys_set_track(keys_track - 1);
    } else if (pad & JOY_RGHT) {
        if (keys_track == MAX_CH - 1)
            keys_set_track(0);
        else
            keys_set_track(keys_track + 1);
    }
    lights = 0;
    bit = 1;
    for (i = 0; i < MAX_CH; i++) {
        if (ch_lastcmd[i] < 0x90)
            lights |= bit;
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
            keys_refresh = 5;  /* 10 Hz; new views and track changes refresh immediately. */
        } else {
            keys_refresh--;
        }
        return;
    }

    noise = 0;
    if (keys_track >= 4 && ch_lastcmd[keys_track] < 0x90)
        noise = ui_noise_active[keys_track - 4];
    if (noise != keys_was_noise) {
        if (noise)
            put_string("NOISE", 27, KEYS_LABEL_Y);
        else
            put_string("     ", 27, KEYS_LABEL_Y);
        keys_was_noise = noise;
    }
    note = 255;
    if (noise == 0 && ch_lastcmd[keys_track] < 0x90) {
        octave = note_data[keys_track] >> 4;
        semitone = note_data[keys_track] & 15;
        if (octave >= 4 && octave <= 5 && semitone < 12)
            note = (octave - 4) * 12 + semitone;
    }
    if (note != keys_last) {
        if (keys_last != 255)
            keys_draw(keys_last, 0);
        if (note != 255)
            keys_draw(note, 1);
        keys_last = note;
    }
}
