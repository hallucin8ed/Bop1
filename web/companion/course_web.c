/* SPDX-License-Identifier: GPL-3.0-only */
/* BOP-1 in the browser: the host simulator (host/bop_host.c: the whole app, UI and instrument,
 * against a simulated FM-1) compiled to WebAssembly and run in an AudioWorklet (from X0X's). The worklet asks
 * for audio; producing it advances the device's clock one millisecond at a time, which runs the
 * engine every 256 samples (the I2S half buffer) and the UI every 16 ms, as on the FM-1. The page
 * sends input, and reads the screen, the lights and the saved objects back through these exports.
 *
 *   web/emu/build.sh   ->  build/emu/bop1.wasm (+ the page) */
#include <stdint.h>

static void web_audio(const int32_t *blk, uint32_t n);
#include "../../host/bop_host.c"

#undef __attribute__

/* output ring, stereo float, filled by run_ms, drained by web_render */
#define RING 4096u
static float aring[RING * 2];
static uint32_t ring_w, ring_r;
static void web_audio(const int32_t *blk, uint32_t n)
{
    uint32_t k;
    for (k = 0; k < n; k++) {
        uint32_t i = (ring_w++ % RING) * 2u;
        aring[i] = (float)blk[2 * k] / 8388608.0f;
        aring[i + 1] = (float)blk[2 * k + 1] / 8388608.0f;
    }
}

static float out_l[1024], out_r[1024];
__attribute__((used, visibility("default"))) float *web_out_l(void) { return out_l; }
__attribute__((used, visibility("default"))) float *web_out_r(void) { return out_r; }

/* n frames (<= 1024) into out_l / out_r: the device runs until they exist */
__attribute__((used, visibility("default"))) void web_render(uint32_t n)
{
    uint32_t k;
    if (n > 1024u)
        n = 1024u;
    while (ring_w - ring_r < n)
        run_ms(1);
    for (k = 0; k < n; k++) {
        uint32_t i = (ring_r++ % RING) * 2u;
        out_l[k] = aring[i];
        out_r[k] = aring[i + 1];
    }
}

__attribute__((used, visibility("default"))) void web_boot(void) { boot(); }
__attribute__((used, visibility("default"))) void web_buttons(uint32_t m) { held_btn = m; }
__attribute__((used, visibility("default"))) void web_keys(uint32_t m) { held_keys = m; }
__attribute__((used, visibility("default"))) void web_enc(int role, int32_t n)
{
    if (role >= 0 && role < NE)
        enc_acc[role] += n;
}
__attribute__((used, visibility("default"))) void web_master(uint32_t v) { master = v > 4096u ? 4096u : v; }
__attribute__((used, visibility("default"))) uint32_t web_lit_buttons(void) { return lit_btn; }
__attribute__((used, visibility("default"))) uint32_t web_lit_keys(void) { return lit_keys; }
__attribute__((used, visibility("default"))) uint16_t *web_fb(void) { return fb; }
__attribute__((used, visibility("default"))) uint32_t web_blits(void) { return blits; }
__attribute__((used, visibility("default"))) uint32_t web_now(void) { return now_ms; }
__attribute__((used, visibility("default"))) uint32_t web_cpu(void) { return cpu_pct; }

/* saved objects: the page keeps them (localStorage) and gives them back before boot */
__attribute__((used, visibility("default"))) uint8_t *web_store(uint32_t obj) { return obj < OBJ_NOBJ ? store[obj] : 0; }
__attribute__((used, visibility("default"))) int web_store_len(uint32_t obj) { return obj < OBJ_NOBJ ? store_len[obj] : -1; }
__attribute__((used, visibility("default"))) void web_store_set_len(uint32_t obj, int n)
{
    if (obj < OBJ_NOBJ)
        store_len[obj] = n < 0 ? -1 : n > (int)PLAT_STORE_MAX ? (int)PLAT_STORE_MAX : n;
}
__attribute__((used, visibility("default"))) uint32_t web_store_writes(void) { return store_writes; }
__attribute__((used, visibility("default"))) uint32_t web_nobj(void) { return OBJ_NOBJ; }
__attribute__((used, visibility("default"))) uint32_t web_store_max(void) { return PLAT_STORE_MAX; }

/* ---- added for the Synth course companion page (GPL-3.0-only, 2026-12-25): open the Lab, set and read a sound ---- */
#define CX __attribute__((used, visibility("default")))
CX void c_lab(void)
{
    door_go(D_LAB);
    lab.menu = 0;
    lab.layer = L_TUNE;
    lab.page = LP_OSC;
    glob.piano = 1;
    en_play(0);
}
CX void c_set(int k, int v)
{
    if (k == 100) en_song.echo_time = (uint8_t)v;
    else if (k == 101) en_song.echo_fb = (uint8_t)v;
    else if (k == 102) lab.page = (uint8_t)(v % NLP);
    else if (k == 103) en_song.lay[L_TUNE].oct = (int8_t)v;
    else if (k >= 0 && k < PK_N) en_song.lay[L_TUNE].p[k] = (uint8_t)v;
}
CX int c_get(int k)
{
    return k == 100 ? en_song.echo_time : k == 101 ? en_song.echo_fb : k == 102 ? lab.page
         : k == 103 ? en_song.lay[L_TUNE].oct : k == 104 ? (int)ui.door : k == 105 ? lab.menu : k == 106 ? glob.piano
         : k == 107 ? lab.layer : k == 108 ? en_playing : k >= 0 && k < PK_N ? en_song.lay[lab.layer].p[k] : 0;
}
CX float c_env(void) { return en_env[L_TUNE]; }
CX float c_lfo(void) { return en_lfo[L_TUNE]; }
static char ctext[24];
CX char *c_text(int k) { memset(ctext, 0, sizeof ctext); en_pk_text(k, en_song.lay[lab.layer].p[k], ctext); return ctext; }
CX void c_friend(int who) { put_friend(L_TUNE, who); en_song.echo_time = 60; en_song.echo_fb = 35; mark_work(); }
CX float *c_scope(int st) { return lab.scope[st % 3]; }
CX int c_scope_n(void) { return EN_SCOPE_N; }
CX int c_npk(void) { return PK_N; }
/* the four doors, each opened on the same fresh song */
CX void c_door(int d)
{
    if (d == D_LAB) { c_lab(); return; }
    ui.picker = PK_NONE;
    glob.style = 0;
    door_go(D_PLAY);
    put_friend(L_TUNE, 0);
    en_song.lay[L_BEATS].mute = en_song.lay[L_SPARK].mute = 0;
    en_song.lay[L_TUNE].mute = en_song.lay[L_BASS].mute = 0;
    play_clear();
    regen(7u);
    en_song.tempo = 104;
    door_go(d);
    if (d == D_MAKE) {
        mk.layer = L_TUNE;
        mk.part = 0;
        mk.steps = 0;
        mk.song = 0;
        mk_listen();
    }
    if (d != D_GAMES)
        en_play(1);
}
CX int c_x(int k) { return co_x(k); }
CX int c_nx(void) { return CO_NX; }
CX void c_les(void) { lab.menu = 0; lessons_start(); les.n = 0; }
static uint8_t c_rep[CO_MAX];
CX uint8_t *c_report(void) { return c_rep; }
CX int c_report_fill(void) { return companion_report(c_rep); }
