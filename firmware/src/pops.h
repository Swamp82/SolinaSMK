/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The rhythm machine beside the strings: the panel of Joakim Eriksson's Mini Pops 7 engine (minipops/, from fm1-dock).
 *
 *   FADER BANK    steps through the fronts: the strings, the rhythm machine, the mixer        SEQ: to this one and back
 *                 (keys, wheels, < >, FX stay with the strings on all; the mixer leaves pads and knobs as they were)
 *   PLAY          start, stop (on all)
 *   pads          1-10 the rhythms: one alone, or more together (hold one, press another)
 *                 11-14 presets 1-4 (BT held: store)   15 the A / B lever: the other ten rhythms   16 TAP the tempo
 *   faders        QUIJADA  GUIRO  TAMBOURINE  BALANCE (low - high)      mixer: STRINGS  MINI POPS  and a reverb for each
 *   K2 TEMPO  K3 VOLUME */
#pragma once
#define MP_HOT
#include "minipops/mp_engine.c"

#define NPOP 4u
#define POP_VER 2u
typedef struct { uint16_t keys; uint8_t section, old, tempo, lev[3]; } rhythm_t;   /* keys: bit k, key k is down; tempo: 40..240; lev: quijada,
                                                                 * guiro, tambourine, 0..127 (old: version 1's on / off bits) */
static const rhythm_t POP_FACTORY[NPOP] = {
    {1u << 6, 0, 0, 120, {0, 0, 0}},            /* Rock 1 */
    {1u << 5, 0, 0, 124, {0, 0, 76}},           /* Bossanova, tambourine */
    {1u << 5, 1, 0, 80, {0, 0, 0}},             /* Slow Rock */
    {1u << 2 | 1u << 3, 1, 0, 112, {0, 76, 0}}, /* Cha-cha + Beguine, guiro */
};
static struct {                                 /* kept in flash: blob 0 */
    uint8_t ver, volume, balance, room, preset, pad[3];   /* 0..127; preset: the last one called, NPOP: none */
    rhythm_t now, user[NPOP];
} pop;
static mp_t box;                                /* the engine; the main loop only sets, the audio interrupt renders */
static uint32_t pop_on, pop_dirty, pop_t, pop_held;   /* pop_held: the rhythm pads under fingers */
enum { PG_STR, PG_POP, PG_MIX, NPAGE };
static uint32_t page;                           /* the front that is shown: what the faders do */
static uint32_t mode;                           /* what the pads and knobs do: 0 the strings, 1 the rhythm machine */

static void pop_apply(void)
{
    const rhythm_t *r = &pop.now;
    mp_set_keys(&box, r->keys, r->section);
    mp_set_tempo(&box, r->tempo);
    mp_set_level(&box, (pop.volume * 100u + 63u) / 127u, (pop.balance * 100u + 63u) / 127u);
    mp_set_extra(&box, (r->lev[0] * 100u + 63u) / 127u, (r->lev[1] * 100u + 63u) / 127u, (r->lev[2] * 100u + 63u) / 127u);
}
static void pop_change(void) { pop_apply(); pop_dirty = 1; pop_t = fm1_ms; }
static void pop_run(uint32_t on) { pop_on = on; mp_play(&box, on); say(on ? "START" : "STOP"); }
static void pop_old(rhythm_t *r, uint32_t level)   /* version 1: one level, and bits: 1 tambourine, 2 guiro, 4 quijada */
{
    uint32_t k;
    for (k = 0; k < 3u; k++) r->lev[k] = r->old >> (2u - k) & 1u ? (uint8_t)(level * 127u / 100u) : 0;
    r->old = 0;
}
static void pop_load(void)
{
    uint32_t i, bad = blob_load(0, &pop, sizeof pop) != 0;
    if (!bad && pop.ver == 1u) {                /* (its level lay where the room is now; percent) */
        pop_old(&pop.now, pop.room);
        for (i = 0; i < NPOP; i++) pop_old(&pop.user[i], pop.room);
        pop.volume = (uint8_t)(pop.volume * 127u / 100u); pop.balance = (uint8_t)(pop.balance * 127u / 100u);
        pop.room = 30; pop.ver = POP_VER;
    }
    if (bad || pop.ver != POP_VER) {
        pop.ver = POP_VER; pop.volume = 89; pop.balance = 64; pop.room = 30; pop.preset = 0;
        for (i = 0; i < NPOP; i++) pop.user[i] = POP_FACTORY[i];
        pop.now = POP_FACTORY[0];
    }
    mp_init(&box);
    pop_apply();
}
static void pop_save(void) { blob_save(0, &pop, sizeof pop); pop_dirty = 0; }

/* the drums' own room, smaller than the strings': four delay lines into each other, damped, ~1 s */
static const uint16_t DLEN[4] = {1021, 1327, 1613, 1999};
static int32_t dline[4][2048] __attribute__((section(".pool")));
static struct { uint32_t w, rest; int32_t lp[4], wet; } droom;
static void pop_room(int32_t x, int32_t *l, int32_t *r)
{
    uint32_t w = droom.w++, k;
    int32_t a, b, c, d;
    droom.wet += ((int32_t)pop.room * 200 - droom.wet) >> 9;
    for (k = 0; k < 4u; k++) droom.lp[k] += mulr(dline[k][(w - DLEN[k]) & 2047u] - droom.lp[k], 15000);
    a = droom.lp[0]; b = droom.lp[1]; c = droom.lp[2]; d = droom.lp[3];
    dline[0][w & 2047u] = x + mulr(a + b + c + d, 13600);
    dline[1][w & 2047u] = x + mulr(a - b + c - d, 13600);
    dline[2][w & 2047u] = mulr(a + b - c - d, 13600) - x;
    dline[3][w & 2047u] = mulr(a - b - c + d, 13600) - x;
    *l += mulr(a + c, droom.wet);
    *r += mulr(b + d, droom.wet);
}
/* the strings' block has the drums added, 6 dB up (beside a chord they were lost); only where the sum passes -2.5 dB it
 * bends towards full scale */
static int32_t pop_mix(int32_t x, int32_t d)
{
    int32_t a;
    if (!d) return x;
    x += d; a = x < 0 ? -x : x;
    if (a > 24576) a = 32767 - (int32_t)(67092481u / (uint32_t)(a - 24576 + 8191));   /* 8191^2: value and slope go on */
    return x < 0 ? -a : a;
}
static void pop_audio(int32_t *out, uint32_t n)
{
    static int32_t d[2u * 256u];
    uint32_t i;
    for (i = 0; i < 2u * n; i++) d[i] = 0;
    mp_render(&box, d, n);
    for (i = 0; i < n; i++) {
        int32_t x = 2 * d[2u * i], l = x, r = x;   /* (the machine is mono) */
        if (x) droom.rest = 0;
        if (droom.rest < 3u * 44100u) { droom.rest++; pop_room(x, &l, &r); }   /* (3 s after the last drum: nothing to do) */
        out[2u * i] = pop_mix(out[2u * i], l);
        out[2u * i + 1u] = pop_mix(out[2u * i + 1u], r);
    }
}

static uint32_t pop_tempo_set(int32_t v)
{
    static char t[16];
    pop.now.tempo = (uint8_t)clampi(v, 40, 240);
    put(put_i(t, pop.now.tempo), " BPM");
    say(t);
    pop_change();
    return pop.now.tempo;
}
static void pop_tap(void)                       /* the mean of the last taps, up to five; a pause of 2 s starts again */
{
    static uint32_t at[5], n;
    uint32_t t = fm1_ms, i;
    if (n && t - at[n - 1u] > 2000u) n = 0;
    if (n && t - at[n - 1u] < 120u) return;     /* a pad struck once */
    if (n == 5u) { for (i = 0; i < 4u; i++) at[i] = at[i + 1u]; n = 4; }
    at[n++] = t;
    if (n < 2u) { say("TAP"); return; }
    t = at[n - 1u] - at[0];
    pop_tempo_set((int32_t)((60000u * (n - 1u) + t / 2u) / t));
}
static void pop_pad(uint32_t pad, uint32_t vel)
{
    static const char *const N[NPOP] = {"RHYTHM 1", "RHYTHM 2", "RHYTHM 3", "RHYTHM 4"};
    if (pad < MP_KEYS) {
        if (!vel) { pop_held &= ~(1u << pad); return; }
        pop.now.keys = (uint16_t)(pop_held ? pop.now.keys | 1u << pad : 1u << pad);
        pop_held |= 1u << pad;
        pop.preset = NPOP;
        say("");
        pop_change();
    } else if (!vel) return;
    else if (pad < MP_KEYS + NPOP) {
        uint32_t i = pad - MP_KEYS;
        pop.preset = (uint8_t)i;
        if (fm1_in.buttons >> BTN_SAVE & 1u) { pop.user[i] = pop.now; say("STORED"); }
        else { pop.now = pop.user[i]; say(N[i]); }
        pop_change();
    } else if (pad == 14u) { pop.now.section ^= 1u; pop.preset = NPOP; say(""); pop_change(); }
    else pop_tap();
}
static void pop_say(const char *name, uint32_t v)   /* a level, in % */
{
    static char t[24];
    put_i(put(put(t, name), " "), (int32_t)(v * 100u + 63u) / 127);
    say(t);
}
static void pop_knob(uint32_t k, int32_t e)     /* K2 .. K8 = 0 .. 6 */
{
    if (k == 0) pop_tempo_set((int32_t)pop.now.tempo + e);
    if (k == 1u) { pop.volume = (uint8_t)clampi(pop.volume + 3 * e, 0, 127); pop_say("MINI POPS", pop.volume); pop_change(); }
}

/* ---- the faders: what each is on the front that is shown */
static const char *const FAD_NAME[NPAGE][4] = {{"BASS", "CRESCENDO", "SUSTAIN", "VOLUME"}, {"QUIJADA", "GUIRO", "TAMBOURINE", "BALANCE"},
                                              {"STRINGS", "MINI POPS", "REVERB", "POPS REVERB"}};
static uint8_t fad_at[4], fad_on[4];              /* where it stands; 1: it has hold of its value. Another front: it waits until it
                                                 * meets the value there, so nothing jumps */
static uint32_t fad_get(uint32_t pg, uint32_t k)
{
    if (pg == PG_STR) return set.now.p[k];      /* P_BASS .. P_VOL are faders 1 .. 4 */
    if (pg == PG_POP) return k < 3u ? pop.now.lev[k] : pop.balance;
    return k == 0 ? set.now.p[P_VOL] : k == 1u ? pop.volume : k == 2u ? set.now.p[P_REV] : pop.room;
}
static void fad_set(uint32_t k, uint32_t v)
{
    if (page == PG_STR) { param_set(k, (int32_t)v); return; }
    if (page == PG_POP) { if (k < 3u) pop.now.lev[k] = (uint8_t)v; else pop.balance = (uint8_t)v; }
    else if (k == 0) param_set(P_VOL, (int32_t)v);
    else if (k == 2u) { param_set(P_REV, (int32_t)v); change(); }
    else if (k == 1u) pop.volume = (uint8_t)v;
    else pop.room = (uint8_t)v;
    pop_say(FAD_NAME[page][k], v);
    if (page == PG_POP || (k & 1u)) pop_change();
}
static void fad_move(uint32_t k, uint32_t v)     /* the fader went from fad_at to v */
{
    uint32_t c = fad_get(page, k), o = fad_at[k];
    fad_at[k] = (uint8_t)v;
    if (!fad_on[k] && (v + 2u < c || v > c + 2u) && (o < c) == (v < c)) return;   /* it has not met it yet */
    fad_on[k] = 1;
    fad_set(k, v);
}
static void page_to(uint32_t p)
{
    uint32_t k;
    page = p;
    if (p != PG_MIX) mode = p;
    for (k = 0; k < 4u; k++) { uint32_t c = fad_get(p, k); fad_on[k] = fad_at[k] + 2u >= c && fad_at[k] <= c + 2u; }
    pop_held = 0;
    say("");
}
static uint32_t pop_beat(void)                  /* 1 during the first step of a beat */
{
    uint32_t s = box.steps, div = box.div ? box.div : 2u;
    return pop_on && s && (s - 1u) % div == 0;
}
static void pop_pads_show(void)
{
    uint32_t k, sv = fm1_in.buttons >> BTN_SAVE & 1u;
    for (k = 0; k < MP_KEYS; k++) {
        if (pop.now.keys >> k & 1u) padled_set(k, 130, 60, 0); else padled_set(k, 7, 3, 0);
    }
    for (k = 0; k < NPOP; k++) {
        if (sv) padled_set(10u + k, 0, 90, 0);
        else if (k == pop.preset) padled_set(10u + k, 90, 80, 60);
        else padled_set(10u + k, 5, 4, 3);
    }
    if (pop.now.section) padled_set(14, 0, 60, 130); else padled_set(14, 0, 3, 8);
    if (pop_beat()) padled_set(15, 160, 6, 0); else padled_set(15, 8, 0, 0);
}
