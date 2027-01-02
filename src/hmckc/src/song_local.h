/* Included by datamake.c. Each song gets a local sound header at $4400,
 * followed by the original numbered effect tables and the track pointers.
 * The root bank contains only the bank directory; sequences and PCM have
 * their own banks. The legacy compiler path is unchanged. */
static int localBank(void)
{
    if (bank_maximum >= ISOLATED_BANK_LIMIT) {
        fprintf(stderr, "Song-local bank limit exceeded.\n");
        error_flag = 1;
        return -1;
    }
    return ++bank_maximum;
}

static void localBankOrg(FILE *fp, int bank, int addr)
{
    fprintf(fp, "\n\t.bank DATA_BANK+%d\n\t.org $%04x\n", bank - 1, addr);
}

static const char *localPtrs[] = {
    "track_table", "loop_table", "softenve_table", "softenve_lp_table",
    "pitchenve_table", "pitchenve_lp_table", "lfo_data", "bank_table",
    "loop_bank", "arpeggio_table", "arpeggio_lp_table", "dutyenve_table",
    "dutyenve_lp_table", "multienv_table", "multienv_lp_table", NULL,
    "pce_data_table", "xpcm_data", "noiseenv_table", "noiseenv_lp_table"
};

static void localTrackTables(FILE *fp)
{
    int i;
    fprintf(fp, "%s_track_table:\n", songlabel);
    for (i = 0; i < 6; ++i) fprintf(fp, "\tdw %s_%02d\n", songlabel, i);
    fprintf(fp, "%s_bank_table:\n", songlabel);
    for (i = 0; i < 6; ++i) fprintf(fp, "\tdb bank(%s_%02d)\n", songlabel, i);
    fprintf(fp, "%s_loop_table:\n", songlabel);
    for (i = 0; i < 6; ++i) fprintf(fp, "\tdw %s_%02d_lp\n", songlabel, i);
    fprintf(fp, "%s_loop_bank:\n", songlabel);
    for (i = 0; i < 6; ++i) fprintf(fp, "\tdb bank(%s_%02d_lp)\n", songlabel, i);
}

static int localEnvSize(int tbl[128][1024], int max, int count)
{
    int i, j, bytes = max * 4;
    for (i = 0; i < max; ++i) if (tbl[i][0]) {
        if (count) bytes += 4;
        for (j = 1; j <= tbl[i][0]; ++j) if (tbl[i][j] != EFTBL_LOOP) ++bytes;
    }
    return bytes;
}

static int localPCM(FILE *fp, int max)
{
    int i, bank = -1, used = 8192;
    if (mml_idx == 0) fprintf(fp, "xpcm_data:\n");
    else fprintf(fp, "%s_xpcm_data:\n", songlabel);
    for (i = 0; i < max; ++i) {
        if (xpcm_tbl[i].flag) {
            fprintf(fp, "\tdw %s_xpcm%03d,$%04x\n", songlabel, i, xpcm_tbl[i].size);
            fprintf(fp, "\tdb bank(%s_xpcm%03d),0,0,0\n", songlabel, i);
        } else fprintf(fp, "\tdw 0,0\n\tdb 0,0,0,0\n");
    }
    for (i = 0; i < max; ++i) if (xpcm_tbl[i].flag) {
        FILE *sample = openDmc(xpcm_tbl[i].fname);
        long size;
        if (!sample) return -1;
        fseek(sample, 0, SEEK_END); size = ftell(sample); fclose(sample);
        if (size <= 0 || size > 8192 || xpcm_tbl[i].size <= 0 || xpcm_tbl[i].size > size) {
            fprintf(stderr, "%s: song-local XPCM must fit in one 8KB bank and have a valid length.\n", xpcm_tbl[i].fname);
            return -1;
        }
        if (used + size > 8192) {
            bank = localBank(); if (bank < 0) return -1;
            bank_usage[bank] = 8192;
            localBankOrg(fp, bank, 0x6000); used = 0;
        }
        fprintf(fp, "%s_xpcm%03d:\n\t.incbin \"%s\"\n", songlabel, i, xpcm_tbl[i].fname);
        used += (int)size;
    }
    return 0;
}

int data_make_isolated(void)
{
    FILE *ef = NULL, *out = NULL;
    LINE *lines = NULL;
    int i, j, k, effect_bank, pcm_format = -1, any_pcm = 0, any_noise = 0;
    int tone_max, env_max, pitch_max, lfo_max, note_max, pan_max, noise_max, wave_max, pcm_max;
    char label[96];
    if (mml_num > ISOLATED_BANK_LIMIT / 2) {
        fprintf(stderr, "Too many songs for the song-local bank layout.\n");
        return -1;
    }
    ef = fopen(ef_name, "wt"); out = fopen(out_name, "wt");
    if (!ef || !out) goto fail;
    fprintf(ef, "HUSIC_ISOLATED_EFFECTS = 1\n_song_effect_banks:\nsong_addr_table:\n");
    for (i = 0; i < mml_num; ++i) fprintf(ef, "\tdb bank(song_%03d_local_header)\n", i);
    fprintf(out, "\t.include \"define.inc\"\n");
    for (mml_idx = 0; mml_idx < mml_num; ++mml_idx) {
        MML_MACROS macros = {0};
        memset(tone_tbl, 0, sizeof(tone_tbl)); memset(envelope_tbl, 0, sizeof(envelope_tbl));
        memset(pitch_env_tbl, 0, sizeof(pitch_env_tbl)); memset(pitch_mod_tbl, 0, sizeof(pitch_mod_tbl));
        memset(arpeggio_tbl, 0, sizeof(arpeggio_tbl)); memset(multienv_tbl, 0, sizeof(multienv_tbl));
        memset(noise_env_tbl, 0, sizeof(noise_env_tbl)); memset(wtb_tone_tbl, 0, sizeof(wtb_tone_tbl));
        memset(xpcm_tbl, 0, sizeof(xpcm_tbl));
        for (i = 0; i < _TRACK_MAX; ++i) bank_sel[i] = -1;
        auto_bankswitch = 1; allow_bankswitching = 1; use_5bitpcm = 0;
        octave_flag = 0; octave_shift = 0; gate_denom = 8; pitch_correction = 0;
        sndgen_flag = 0; track_allow_flag = HUS_ALLTRK; panvol = 0;
        player_title_seen = 0;
        lines = readMmlFile(mml_names[mml_idx]); if (!lines) goto fail;
        getLineStatus(lines, 0, &macros); capturePlayerTitle(mml_idx);
        if (macros.failed || error_flag) goto fail;
        if (!allow_bankswitching || sndgen_flag) {
            fprintf(stderr, "%s: song-local mode requires HuSIC A-F tracks and bank switching.\n", mml_names[mml_idx]); goto fail;
        }
        getTone(lines); getMultiEnvelope(lines); getEnvelope(lines); getPitchEnv(lines); getPitchMod(lines);
        getArpeggio(lines); getWTBTone(lines); getNoiseEnv(lines); getXPCM(lines);
        if (error_flag) goto fail;
        tone_max = checkLoop(tone_tbl, _TONE_MAX); env_max = checkLoop(envelope_tbl, _ENVELOPE_MAX);
        pitch_max = checkLoop(pitch_env_tbl, _PITCH_ENV_MAX); lfo_max = getMaxLFO(pitch_mod_tbl, _PITCH_MOD_MAX);
        note_max = checkLoop(arpeggio_tbl, _ARPEGGIO_MAX); pan_max = checkLoop(multienv_tbl, _TONE_MAX);
        noise_max = checkLoop(noise_env_tbl, _ENV_MAX); wave_max = getMaxTone(wtb_tone_tbl, _WTB_TONE_MAX);
        pcm_max = getMaxDPCM(xpcm_tbl); noise_env_available = noise_max > 0; any_noise |= noise_env_available;
        for (i=0;i<tone_max;++i) for (j=1;j<=tone_tbl[i][0];++j) {
            int v=tone_tbl[i][j];
            if (v != EFTBL_LOOP && v != EFTBL_END && (v < 0 || v >= _WTB_TONE_MAX || !wtb_tone_tbl[v][0])) {
                fprintf(stderr,"%s: undefined song-local waveform %d in tone envelope %d.\n",mml_names[mml_idx],v,i); goto fail;
            }
        }
        if (pcm_max) {
            if (pcm_format != -1 && pcm_format != use_5bitpcm) {
                fprintf(stderr, "%s: cannot mix 4-bit and 5-bit PCM songs in one ROM/HES.\n", mml_names[mml_idx]); goto fail;
            }
            pcm_format = use_5bitpcm; any_pcm = 1;
        }
        for (i = 0; i < pitch_max; ++i) for (j = 1; j <= pitch_env_tbl[i][0]; ++j) {
            int v = pitch_env_tbl[i][j];
            if (v > 0 && v < 127) pitch_env_tbl[i][j] = v | 0x80;
            else if (v <= 0 && v >= -127) pitch_env_tbl[i][j] = -v;
        }
        k = 42 + 36 + localEnvSize(tone_tbl,tone_max,0) + localEnvSize(envelope_tbl,env_max,0)
            + localEnvSize(pitch_env_tbl,pitch_max,0) + localEnvSize(arpeggio_tbl,note_max,0)
            + localEnvSize(multienv_tbl,pan_max,1) + localEnvSize(noise_env_tbl,noise_max,0)
            + lfo_max*4 + wave_max*2 + pcm_max*8;
        for (i = 0; i < wave_max; ++i) k += wtb_tone_tbl[i][0];
        if (k > 0x1c00) { fprintf(stderr, "%s: song-local effect data exceeds 7KB.\n", mml_names[mml_idx]); goto fail; }
        setSongLabel(); effect_bank = localBank(); if (effect_bank < 0) goto fail;
        bank_usage[effect_bank] = 8192; localBankOrg(ef, effect_bank, 0x4400);
        fprintf(ef, "%s_local_header:\n", songlabel);
        for (i = 0; i < (int)arraysizeof(localPtrs); ++i) {
            if (localPtrs[i]) {
                if (mml_idx == 0 && i >= 2 && i != 7 && i != 8) fprintf(ef, "\tdw %s\n", localPtrs[i]);
                else fprintf(ef, "\tdw %s_%s\n", songlabel, localPtrs[i]);
            }
            else fprintf(ef, "\tdw 0\n");
        }
        fprintf(ef,"\tdw %d ; number of PCM descriptors\n", pcm_max);
        localTrackTables(ef);
#define LOCAL_TONE(tbl, name, max, cnt) do { if (mml_idx == 0) snprintf(label,sizeof(label),name); else snprintf(label,sizeof(label),"%s_" name,songlabel); writeToneEx(ef,tbl,label,max,cnt); } while(0)
        LOCAL_TONE(tone_tbl,"dutyenve",tone_max,0); LOCAL_TONE(envelope_tbl,"softenve",env_max,0);
        LOCAL_TONE(pitch_env_tbl,"pitchenve",pitch_max,0); LOCAL_TONE(arpeggio_tbl,"arpeggio",note_max,0);
        LOCAL_TONE(multienv_tbl,"multienv",pan_max,1); LOCAL_TONE(noise_env_tbl,"noiseenv",noise_max,0);
#undef LOCAL_TONE
        if (mml_idx == 0) fprintf(ef,"lfo_data:\n"); else fprintf(ef, "%s_lfo_data:\n", songlabel);
        for (i = 0; i < lfo_max; ++i) fprintf(ef,"\tdb $%02x,$%02x,$%02x,$%02x\n", pitch_mod_tbl[i][1],pitch_mod_tbl[i][2],pitch_mod_tbl[i][3],pitch_mod_tbl[i][4]);
        if (mml_idx == 0) snprintf(label,sizeof(label),"pce"); else snprintf(label,sizeof(label),"%s_pce",songlabel); writeToneWTB(ef,wtb_tone_tbl,label,wave_max);
        if (localPCM(ef,pcm_max) != 0) goto fail;
        curr_bank = localBank(); if (curr_bank < 0) goto fail;
        localBankOrg(out,curr_bank,0x4000);
        for (i = 0; i < 6; ++i) {
            CMD *buf = malloc(sizeof(CMD)*32*1024); if (!buf) goto fail;
            developeData(out,i,buf,lines); free(buf); if (error_flag) goto fail;
        }
        printf("\nSong %d: %s (local effects %d bytes)\n", mml_idx+1,mml_names[mml_idx],k);
        for (i=0;i<6;++i) display_counts_sub(i,str_track[i]);
        macroFreeLines(lines); lines = NULL;
    }
    if (any_noise) fprintf(ef,"HUSIC_NOISE_ENVELOPES = 1\n_noiseenv_table = noiseenv_table\n_noiseenv_lp_table = noiseenv_lp_table\n");
    fprintf(ef,"HUSIC_ISOLATED_XPCM = %d\n\t.bank CONST_BANK\n",any_pcm);
    if (include_flag) fprintf(ef,"\t.include \"%s\"\n",out_name);
    fclose(ef); ef=NULL; fclose(out); out=NULL;
    use_5bitpcm = pcm_format == 1;
    if (writeDriverDefines() != 0) goto fail;
    return 0;
fail:
    if (lines) macroFreeLines(lines);
    if (ef) fclose(ef);
    if (out) fclose(out);
    remove(ef_name); remove(out_name); remove(inc_name);
    return -1;
}
