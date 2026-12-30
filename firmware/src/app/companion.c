/* SPDX-License-Identifier: GPL-3.0-only */
/* The companion's report (SysEx F0 7D 42 31 20 F7, answered with the state below; read-only): what the player has
 * just done on the FM-1, so that a lesson page on a tablet can tick its own steps. Nothing here changes the
 * instrument, and nothing is sent unless it is asked for. Part of ui.c.
 *
 *   F0 7D 42 31 20 | 1 | PK_N, the Lab layer's settings | echo time, repeats, octave + 8, page, first screen, door
 *   (7F: the doors) | CO_NX, each value in three bytes | presses: buttons, long keys, short keys, lit keys caught |
 *   knobs: turned, turned with a key held | the keys held, the keys lit (four bytes each) | F7 */
#define CO_NX 55
#define CO_MAX (6 + 1 + PK_N + 6 + 1 + 3 * CO_NX + NB + 3 + 2 * NE + 8 + 1)
static struct {
    uint8_t btn[NB], lng, sht, caught, turn[NE], held[NE];
    uint32_t lit;
} co;

static int co_x(int k)
{
    int i, n = 0;
    const en_part_t *P = &en_song.part[mk.part & 3];
    switch (k) {
    case 0: return en_song.lay[L_TUNE].who;
    case 1: return glob.style;
    case 2: return en_song.tempo;
    case 3: return en_song.lay[L_BEATS].mute;
    case 4: return en_song.lay[L_SPARK].mute;
    case 5: return en_recording;
    case 6: return en_song.loop_on;
    case 7: return ui.fx_trick;
    case 8: return ui.picker;
    case 9: for (i = 0; i < NSLOT; i++) n += slot_c_used[i] != 0; return n;
    case 10: return mk.layer;
    case 11: return mk.pad;
    case 12: return mk.part;
    case 13: return mk.steps;
    case 14: return mk.song;
    case 15: return en_song.prog;
    case 16: return en_song.chain_n;
    case 17: return en_song.lay[mk.layer].mute;
    case 18: for (i = 0; i < NMYF; i++) n += myf.f[i].used; return n;
    case 19: return gm.state;
    case 20: return gm.game;
    case 21: return gm.round;
    case 22: return gm.score;
    case 23: return gm.stars;
    case 24: return gm.pos;
    case 25: return gm.n;
    case 26: return ui.home;
    case 27: return P->hit[0];
    case 28: return P->hit[1];
    case 29: return P->hit[3];
    case 30: return P->acc;
    case 31: if (mk.layer != L_BEATS) for (i = 0; i < EN_NSTEP; i++) n += P->syn[mk.layer - 1][i].note != 0; return n;
    case 32: return (int)(glob.seed & 0x7fffffffu);
    case 33: return (int)(mk.seed & 0x7fffffffu);
    case 34: return play_env_now();
    case 35: return en_step;
    case 36: return en_part_playing;
    case 37: for (i = 0; i < EN_NPAD; i++) n |= P->hit[i]; return n;
    case 38: return en_song.swing;
    case 39: for (i = 0; i < 4 && i < en_song.chain_n; i++) n |= en_song.chain[i] << (4 * i); return n;
    case 40: return les.on;
    case 41: return les.n;
    case 42: return les.st;
    case 43: return book.stickers;
    case 44: return key_of_note(TUNES[gm.tune & 7].note[gm.pos % 28]);
    case 45: return key_of_note(COPY_NOTE[gm.seq[gm.i % 24] & 3]);
    case 46: return gm.b > gm.a;
    case 47: for (i = 0; i < 8; i++) n |= gm.pat[i] << i; return n;
    case 48: return gm.target[0] - gm.mine[0];
    case 49: return gm.right;
    case 50: return match_knobs();
    case 51: return book.level[gm.game % NGAME];
    case 52: return ui.help;
    case 53: return lab.menu;
    case 54: return co_kept;
    default: return 0;
    }
}

static uint8_t *co_put(uint8_t *r, uint32_t v, int n)
{
    while (n--) {
        *r++ = (uint8_t)(v & 0x7Fu);
        v >>= 7;
    }
    return r;
}
static int companion_report(uint8_t *r0)          /* CO_MAX bytes; its length */
{
    uint8_t *r = r0;
    int i;
    *r++ = 0xF0;
    *r++ = 0x7D;
    *r++ = 0x42;
    *r++ = 0x31;
    *r++ = 0x20;
    *r++ = 1;
    *r++ = PK_N;
    for (i = 0; i < PK_N; i++)
        r = co_put(r, en_song.lay[lab.layer].p[i], 1);
    r = co_put(r, en_song.echo_time, 1);
    r = co_put(r, en_song.echo_fb, 1);
    r = co_put(r, (uint32_t)(en_song.lay[lab.layer].oct + 8), 1);
    r = co_put(r, lab.page, 1);
    r = co_put(r, lab.menu, 1);
    r = co_put(r, ui.home ? 0x7Fu : ui.door, 1);
    *r++ = CO_NX;
    for (i = 0; i < CO_NX; i++)
        r = co_put(r, (uint32_t)co_x(i), 3);
    for (i = 0; i < NB; i++)
        r = co_put(r, co.btn[i], 1);
    r = co_put(r, co.lng, 1);
    r = co_put(r, co.sht, 1);
    r = co_put(r, co.caught, 1);
    for (i = 0; i < NE; i++)
        r = co_put(r, co.turn[i], 1);
    for (i = 0; i < NE; i++)
        r = co_put(r, co.held[i], 1);
    r = co_put(r, ui.keys, 4);
    r = co_put(r, co.lit, 4);
    *r++ = 0xF7;
    return (int)(r - r0);
}
