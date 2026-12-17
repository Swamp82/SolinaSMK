/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The rhythm machine beside the strings: the panel of Joakim Eriksson's Mini Pops 7 engine (minipops/, from fm1-dock).
 *
 *   SEQ           slides between the two screens; keys, faders, wheels, < >, FX stay with the strings on both
 *   PLAY          start, stop (on both)
 *   pads          1-10 the rhythms: one alone, or more together (hold one, press another)
 *                 11-14 presets 1-4 (BT held: store)   15 the A / B lever: the other ten rhythms   16 TAP the tempo
 *   ARP  NOTE REPEAT  SCALE      the tambourine, guiro and quijada on or off
 *   K2 TEMPO  K3 its volume  K4 BALANCE (low - high)  K5 the level of the three above */
#pragma once
#define MP_HOT
#include "minipops/mp_engine.c"

#define NPOP 4u
#define POP_VER 1u
typedef struct { uint16_t keys; uint8_t section, extra, tempo, pad[3]; } rhythm_t;   /* keys: bit k, key k is down; extra: 1 tambourine, 2 guiro,
                                                                 * 4 quijada; tempo: 40..240 */
static const rhythm_t POP_FACTORY[NPOP] = {
    {1u << 6, 0, 0, 120, {0}},                  /* Rock 1 */
    {1u << 5, 0, 1, 124, {0}},                  /* Bossanova, tambourine */
    {1u << 5, 1, 0, 80, {0}},                   /* Slow Rock */
    {1u << 2 | 1u << 3, 1, 2, 112, {0}},        /* Cha-cha + Beguine, guiro */
};
static struct {                                 /* kept in flash: blob 0 */
    uint8_t ver, volume, balance, level, preset, pad[3];   /* percent; preset: the last one called, NPOP: none */
    rhythm_t now, user[NPOP];
} pop;
static mp_t box;                                /* the engine; the main loop only sets, the audio interrupt renders */
static uint32_t pop_on, pop_dirty, pop_t, pop_held;   /* pop_held: the rhythm pads under fingers */
static uint32_t page;                           /* 0 the strings, 1 the rhythm machine */

static void pop_apply(void)
{
    const rhythm_t *r = &pop.now;
    mp_set_keys(&box, r->keys, r->section);
    mp_set_tempo(&box, r->tempo);
    mp_set_level(&box, pop.volume, pop.balance);
    mp_set_extra(&box, r->extra & 4u ? pop.level : 0, r->extra & 2u ? pop.level : 0, r->extra & 1u ? pop.level : 0);
}
static void pop_change(void) { pop_apply(); pop_dirty = 1; pop_t = fm1_ms; }
static void pop_run(uint32_t on) { pop_on = on; mp_play(&box, on); say(on ? "START" : "STOP"); }
static void pop_load(void)
{
    uint32_t i;
    if (blob_load(0, &pop, sizeof pop) || pop.ver != POP_VER) {
        pop.ver = POP_VER; pop.volume = 70; pop.balance = 50; pop.level = 60; pop.preset = 0;
        for (i = 0; i < NPOP; i++) pop.user[i] = POP_FACTORY[i];
        pop.now = POP_FACTORY[0];
    }
    mp_init(&box);
    pop_apply();
}
static void pop_save(void) { blob_save(0, &pop, sizeof pop); pop_dirty = 0; }

/* the strings' block has the drums added, 6 dB up (beside a chord they were lost); only where the sum passes -2.5 dB it bends towards full scale */
static void pop_audio(int32_t *out, uint32_t n)
{
    static int32_t d[2u * 256u];
    uint32_t i;
    for (i = 0; i < 2u * n; i++) d[i] = 0;
    mp_render(&box, d, n);
    for (i = 0; i < 2u * n; i++) {
        int32_t x, a;
        if (!d[i]) continue;
        x = out[i] + 2 * d[i]; a = x < 0 ? -x : x;
        if (a > 24576) a = 32767 - (int32_t)(67092481u / (uint32_t)(a - 24576 + 8191));   /* 8191^2: value and slope go on */
        out[i] = x < 0 ? -a : a;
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
static void pop_extra(uint32_t k)
{
    static const char *const ON[3] = {"TAMBOURINE ON", "GUIRO ON", "QUIJADA ON"}, *const OFF[3] = {"TAMBOURINE OFF", "GUIRO OFF", "QUIJADA OFF"};
    pop.now.extra ^= (uint8_t)(1u << k);
    say(pop.now.extra >> k & 1u ? ON[k] : OFF[k]);
    pop_change();
}
static void pop_knob(uint32_t k, int32_t e)     /* K2 .. K8 = 0 .. 6 */
{
    static char t[24];
    uint8_t *const V[3] = {&pop.volume, &pop.balance, &pop.level};
    static const char *const N[3] = {"DRUMS ", "BALANCE ", "EXTRAS "};
    if (k == 0) { pop_tempo_set((int32_t)pop.now.tempo + e); return; }
    if (k > 3u) return;
    *V[k - 1u] = (uint8_t)clampi((int32_t)*V[k - 1u] + 2 * e, 0, 100);
    put_i(put(t, N[k - 1u]), *V[k - 1u]);
    say(t);
    pop_change();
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
