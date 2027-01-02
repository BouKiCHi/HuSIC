#define PLAYER_ROWS 8
char player_title_text[25];
char player_paused;
char player_timer_active;

#asm
    .proc _player_fetch_title
    .ifdef HUSIC_PLAYER_TITLES
      ; Song index X, fixed 32-byte title slots.
      txa
      stz <__ptr+1
      asl a
      rol <__ptr+1
      asl a
      rol <__ptr+1
      asl a
      rol <__ptr+1
      asl a
      rol <__ptr+1
      asl a
      rol <__ptr+1
      clc
      adc #low(.titles)
      sta <__ptr
      lda <__ptr+1
      adc #high(.titles)
      sta <__ptr+1
      ldy #0
.copy:
      lda [__ptr],y
      sta _player_title_text,y
      iny
      cpy #24
      bne .copy
      stz _player_title_text+24
      rts
.titles:
      PLAYER_TITLES
    .else
      stz _player_title_text
      rts
    .endif
    .endp

    ; Music IRQ off, VBlank counter still runs, joypad polled manually.
    .proc _player_freeze
      sei
      lda <irq_m
      and #4
      sta _player_timer_active
      rmb #4,<irq_m
      smb #5,<irq_m
      rmb #2,<irq_m
      stz timer_ctrl
      stz irq_status
      stz $0801
      ; Zero both levels: master attenuation alone may leave a faint tone.
      ldx #0
.mute:
      stx $0800
      stz $0805
      inx
      cpx #6
      bne .mute
      lda _reg_ch
      sta $0800
      cli
      rts
    .endp

    .proc _player_thaw
      sei
      ldx #0
.pan:
      stx $0800
      lda _panpod,x
      sta $0805
      inx
      cpx #6
      bne .pan
      lda _reg_ch
      sta $0800
      lda _player_master_volume
      sta $0801
      ; init_pcmdrv keeps the timer running even when PCM is idle.
      ; Restore it so a later PCM note can enable its IRQ.
      stz irq_status
      lda #1
      sta timer_ctrl
      lda _player_timer_active
      beq .nopcm
      smb #2,<irq_m
.nopcm:
      smb #4,<irq_m
      cli
      rts
    .endp
#endasm

player_show_title(song, x, y)
int song, x, y;
{
    int i;
    player_fetch_title(song);
    for (i = 0; i < 24; i++) {
        if (!player_title_text[i]) break;
        put_char(player_title_text[i], x + i, y);
    }
    if (i == 0) put_string("UNTITLED", x, y);
}

player_menu_draw(song, total)
int song, total;
{
    int page, i, n, y;
    page = (song / PLAYER_ROWS) * PLAYER_ROWS;
    for (i = 0; i < PLAYER_ROWS; i++) {
        n = page + i;
        y = 6 + i * 2;
        put_string("                               ", 1, y);
        if (n < total) {
            if (n == song) put_char('>', 1, y);
            put_number(n + 1, 3, 3, y);
            player_show_title(n, 7, y);
        }
    }
    put_number(song + 1, 3, 5, 4);
    put_char('/', 8, 4);
    put_number(total, 3, 9, 4);
}

player_select(song)
int song;
{
    int total, pad, old;
    total = get_songmax();
    if (total < 1) total = 1;
    display_title();
    put_string("SELECT SONG", 5, 3);
    put_string("D-PAD: SELECT  I/RUN: PLAY", 2, 23);
    player_menu_draw(song, total);
    while (1) {
        vsync();
        pad = keys_poll();
        old = song;
        if (pad & (JOY_LEFT | JOY_UP)) {
            if (song == 0) song = total - 1;
            else song--;
        } else if (pad & (JOY_RGHT | JOY_DOWN)) {
            song++;
            if (song >= total) song = 0;
        }
        if (old != song) player_menu_draw(song, total);
        if (pad & (JOY_STRT | JOY_A)) return song;
    }
}

/* Reset PCE state that drv_init_song did not need to reset at boot.
   The VBlank music hook and PCM timer have been detached by freeze. */
player_reset()
{
    int i;
    poke(SND_LTR, 0x80);
    poke(SND_LFO, 0);
    for (i = 0; i < MAX_CH; i++) {
        poke(SND_SEL, i);
        poke(SND_MIX, 0);
        if (i >= 4) poke(SND_NOI, 0);
        ch_lastcmd[i] = 0xff;
        ch_vol[i] = 0;
        ch_porthi[i] = 0;
        ch_portlo[i] = 0;
        ch_portcnt[i] = 0;
        note_data[i] = 0;
        seq_freq[i] = 0;
        multi_envcnt[i] = 0;
        lfo_cnt[i] = 0;
        lfo_ct2[i] = 0;
        lfo_stp[i] = 0;
        lfo_lev[i] = 0;
        lfo_step[i] = 0;
    }
    for (i = 0; i < 2; i++) {
        xpcm_buf[i] = 0;
        xpcm_nextbuf[i] = 0;
    }
    def_cbank();
}

player_status(song)
int song;
{
    if (player_paused) put_string("PAUSED ", 2, 3);
    else put_string("PLAYING", 2, 3);
    put_number(song + 1, 3, 10, 3);
    put_char('/', 13, 3);
    put_number(get_songmax(), 3, 14, 3);
    put_string("I: RESTART", 20, 3);
}

player_start(song)
int song;
{
    player_freeze();
    player_reset();
    cls();
    player_show_title(song, 2, 2);
    player_paused = 0;
    player_status(song);
    keys_init();
    drv_init(song);
}

player_loop()
{
    int song, pad;
    song = 0;
    player_freeze();
    while (1) {
        song = player_select(song);
        player_start(song);
        while (1) {
            vsync();
            pad = keys_poll();
            if (pad & JOY_B) {
                player_freeze();
                break;
            }
            if (pad & JOY_A) {
                player_start(song);
                continue;
            }
            if (pad & JOY_STRT) {
                if (player_paused) {
                    player_thaw();
                    player_paused = 0;
                } else {
                    player_freeze();
                    player_paused = 1;
                }
                player_status(song);
            }
            keys_tick_pad(pad);
        }
    }
}
