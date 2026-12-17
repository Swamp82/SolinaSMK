/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The lead synth beside the strings: one note, two oscillators, noise, a 24 dB filter, glide, a tape echo that follows the
 * rhythm machine's tempo, and a wind. Integers only; its sound runs in the audio interrupt.
 *
 *   pads          1-8 the sounds   9 WIND   10 the echo's time   11-14 your own sounds (BT held: store)
 *                 15 KEYS: off, SPLIT (the lead from the split up), LAYER (both, the highest key leads), LEAD alone   16 TAP
 *   faders        CUTOFF  RESONANCE  GLIDE  ECHO
 *   knobs         K2 the echo's REPEATS  K3 VOLUME  K4 ENVELOPE (to the filter)  K5 ATTACK  K6 RELEASE  K7 VIBRATO  K8 SPLIT
 *   wheels        bend and vibrato are the lead's while it plays */
#pragma once
enum { L_CUT, L_RES, L_GLIDE, L_ECHO, L_ENV, L_ATT, L_REL, L_VIB, NLP };
enum { W_SAW, W_SQUARE, W_PULSE, W_TRI, W_SINE };
enum { K_OFF, K_SPLIT, K_LAYER, K_LEAD, NKEYS };
#define NSOUND 8u
#define NMINE 4u
typedef struct {                                /* what a sound is besides its faders and knobs */
    const char *name, *abbr;
    uint8_t w1, w2; int8_t semi, oct;           /* the second oscillator: semitones from the first; both: octaves */
    uint8_t det, mix2, noise;                   /* detune, 1/256 semitone; the second's share, the noise: 0..127 */
    uint8_t lfo, lrate, lpitch, lcut;           /* 0 sine (VIBRATO only), 1 steps at random, 2 a falling ramp; rate; depth: 1/4 semitones */
    uint8_t dec, sus, asus, trk, lvl;           /* the filter's decay and sustain, the loudness's sustain; keyboard -> cutoff; level */
    uint8_t p[NLP];
} sound_t;
static const sound_t SOUND[NSOUND] = {          /*                                                        CUT RES GLI ECH ENV ATT REL VIB */
    {"SOLO LEAD", "SOL", W_SAW, W_SAW, 0, 0, 20, 64, 0,        0, 70, 0, 0,     75, 70, 127, 60, 88,     {70, 45, 45, 60, 40, 8, 45, 22}},
    {"WHISTLE", "WHI", W_SINE, W_TRI, 12, 1, 6, 24, 5,         0, 72, 0, 0,     60, 127, 127, 90, 84,    {92, 10, 55, 72, 0, 35, 60, 34}},
    {"HOLLOW", "HOL", W_SQUARE, W_PULSE, 0, 0, 14, 50, 0,      0, 66, 0, 0,     70, 60, 127, 60, 74,     {62, 25, 30, 55, 30, 14, 50, 14}},
    {"BASS", "BAS", W_SAW, W_SQUARE, -12, -1, 5, 60, 0,        0, 60, 0, 0,     48, 10, 110, 30, 112,    {30, 50, 12, 10, 62, 0, 22, 0}},
    {"FIFTHS", "5TH", W_SAW, W_SAW, 7, 0, 10, 60, 0,           0, 62, 0, 0,     80, 50, 127, 50, 84,     {60, 40, 35, 60, 44, 10, 60, 10}},
    {"SWEEP", "SWP", W_SAW, W_PULSE, -12, 0, 12, 60, 8,        0, 50, 0, 0,     112, 0, 127, 20, 92,     {18, 100, 40, 70, 100, 12, 85, 0}},
    {"BUBBLES", "BUB", W_SINE, W_SQUARE, 12, 1, 0, 12, 0,      1, 92, 48, 60,   60, 127, 127, 60, 76,    {66, 100, 0, 80, 0, 4, 50, 0}},
    {"LASER", "LAS", W_SAW, W_SINE, 0, 1, 0, 40, 0,            2, 84, 96, 40,   60, 127, 127, 40, 72,    {80, 70, 0, 85, 0, 0, 55, 0}},
};
#define LEAD_VER 1u
typedef struct { uint8_t sound, p[NLP], pad[3]; } mine_t;
static struct {                                 /* kept in flash: blob 1 */
    uint8_t ver, keys, split, volume, repeats, time, call, pad;   /* time: LTIME's; call: own sound 0..3 that was called, NMINE: none */
    mine_t now, mine[NMINE];
} lead;
static uint32_t lead_dirty, lead_t, lead_wind;
static const char *const L_NAME[NLP] = {"CUTOFF", "RESONANCE", "GLIDE", "ECHO", "ENVELOPE", "ATTACK", "RELEASE", "VIBRATO"};

/* ---- the keys held, the last one at the end (the main loop's); the interrupt reads what is below */
static uint8_t lk[16], lk_n;
static volatile uint32_t l_gate, l_note = 60, l_trig;
static volatile int32_t l_bend;                 /* the panel's bend wheel, 1/4096 semitone */
static volatile uint32_t l_wheel;               /* the mod wheel: more vibrato */
static void lead_pick(uint32_t fresh)
{
    uint32_t i, n;
    if (!lk_n) { l_gate = 0; return; }
    n = lk[lk_n - 1u];
    if (lead.keys == K_LAYER) for (i = 0; i < lk_n; i++) if (lk[i] > n) n = lk[i];
    l_note = n;
    if (fresh && !l_gate) l_trig++;             /* (a key while another is held glides on, its envelopes too) */
    l_gate = 1;
}
static void lead_off(uint32_t note)
{
    uint32_t i, k = 0;
    for (i = 0; i < lk_n; i++) if (lk[i] != note) lk[k++] = lk[i];
    if (k != lk_n) { lk_n = (uint8_t)k; lead_pick(0); }
}
static void lead_silent(void) { lk_n = 0; l_gate = 0; }
static uint32_t lead_plays(void) { return lead.keys != K_OFF; }
static uint32_t lead_on(uint32_t note)          /* 1: the strings have this key too */
{
    if (lead.keys == K_OFF || (lead.keys == K_SPLIT && note < lead.split)) return 1;
    lead_off(note);
    if (lk_n == sizeof lk) lead_off(lk[0]);
    lk[lk_n++] = (uint8_t)note;
    lead_pick(1);
    return lead.keys == K_LAYER;
}

/* ---- the sound */
static const uint8_t LTIME[4] = {6, 9, 12, 4};  /* the echo, in twelfths of a beat: 1/8, 1/8., 1/4, 1/8 triplet */
static const char *const LT_NAME[4] = {"ECHO 1/8", "ECHO 1/8 DOT", "ECHO 1/4", "ECHO TRIPLET"};
static int16_t tape[32768] __attribute__((section(".pool")));   /* at half the rate: 1.48 s */
static struct {
    uint32_t ph1, ph2, inc1, inc2, rv1, rv2, trig, seed, lfo, vin, rest, w, odd, wow;
    int32_t pitch, amp, fenv, k, a, held, ready;   /* 1/4096 semitone; envelopes Q24; the filter's and the loudness as they run */
    uint8_t att_a, att_f;
    svf_t f1, f2;
    int32_t ed, wv, half, lp, hp, o[2], last[2], wet, vol;   /* the echo: its delay, samples at half rate << 8, its wow << 16 */
} ls = {.seed = 1u};
static struct { uint32_t a, b, c, seed; int32_t lvl, k; svf_t f; int32_t surf; } wnd = {.seed = 77u};
static inline int32_t lnoise(uint32_t *s) { *s = *s * 1664525u + 1013904223u; return (int32_t)(*s >> 16) - 32768; }
static int32_t cut_k(int32_t c)                 /* semitones over 40 Hz x 4096 -> the filter's step at 88.2 kHz, Q15 */
{
    uint32_t hz = (40u * pitch_q16(clampi(c, 0, 99 * 4096))) >> 16;
    int32_t k = (int32_t)(hz * 2334u / 1000u), h = k >> 1;
    return k - mulq(k, mulq(h, h)) / 6;
}
static uint32_t note_inc(int32_t p)             /* 1/4096 semitone, MIDI */
{
    uint32_t n, q;
    p = clampi(p, 0, 120 * 4096); n = (uint32_t)p >> 12; q = pitch_q16(p & 4095);
    return (uint32_t)(((uint64_t)(INC_C9[n % 12u] >> (10u - n / 12u)) * q) >> 16);
}
static inline int32_t wave(uint32_t w, uint32_t ph, uint32_t inc, uint32_t rv)   /* +-32767 */
{
    int32_t s;
    switch (w) {
    case W_SAW: return saw(ph, inc, rv);
    case W_SQUARE: return saw(ph, inc, rv) - saw(ph + 0x80000000u, inc, rv);
    case W_PULSE: return saw(ph, inc, rv) - saw(ph + 0x40000000u, inc, rv);
    case W_TRI: s = (int32_t)ph >> 15; return (s < 0 ? -s : s) - 32768;
    default: return sine(ph);
    }
}
static void lead_block(int32_t *out, int32_t bend)   /* CTL frames, added */
{
    const sound_t *s = &SOUND[lead.now.sound % NSOUND];
    const uint8_t *p = lead.now.p;
    int32_t ka, kr, kd, t, pit, vib, lv, dk, da, a_to, k_to, q, drive, fb, dwet, dvol, dd, dw, beat;
    uint32_t i, gate1 = l_gate;
    if (!gate1 && !ls.amp && ls.rest > 70000u) return;   /* nothing sounds, nothing is left on the tape */
    /* envelopes */
    ka = (int32_t)((3000000ull * pitch_q16(-(int32_t)p[L_ATT] * 3000)) >> 16);
    kr = (int32_t)((487000ull * pitch_q16(-(int32_t)p[L_REL] * 2600)) >> 16);
    kd = (int32_t)((487000ull * pitch_q16(-(int32_t)s->dec * 2600)) >> 16);
    if (ls.trig != l_trig) {
        ls.trig = l_trig; ls.att_a = ls.att_f = 1; ls.vin = 0;
        if (!ls.amp || !p[L_GLIDE]) ls.ready = 0;   /* the first note after silence starts where it is */
        if (s->lfo == 2u) ls.lfo = 0;
    }
    if (gate1) {
        if (ls.att_a) { env_step(&ls.amp, &ls.att_a, 1, ka, kr); }
        else ls.amp += (int32_t)(((int64_t)((int32_t)s->asus * (ENV_ONE / 127) - ls.amp) * kd) >> 24);
        if (ls.att_f) { env_step(&ls.fenv, &ls.att_f, 1, ka, kr); }
        else ls.fenv += (int32_t)(((int64_t)((int32_t)s->sus * (ENV_ONE / 127) - ls.fenv) * kd) >> 24);
    } else {
        env_step(&ls.amp, &ls.att_a, 0, ka, kr);
        ls.fenv -= (int32_t)(((int64_t)ls.fenv * kr) >> 24);
    }
    /* pitch: glide, the slow modulation, vibrato that comes in */
    t = (int32_t)l_note * 4096;
    if (!ls.ready) { ls.pitch = t; ls.ready = 1; }
    if (p[L_GLIDE]) ls.pitch += (int32_t)(((int64_t)(t - ls.pitch) * (int32_t)pitch_q16(-(int32_t)p[L_GLIDE] * 2400)) >> 19);
    else ls.pitch = t;
    if (ls.pitch < t && t - ls.pitch < 8) ls.pitch = t;
    {
        uint32_t was = ls.lfo;
        ls.lfo += (uint32_t)((8730000ull * pitch_q16(((int32_t)s->lrate - 64) * 2400)) >> 16);   /* 64: 2.8 Hz */
        if (s->lfo == 1u) { if (ls.lfo < was) ls.held = lnoise(&ls.seed); lv = ls.held; }
        else if (s->lfo == 2u) lv = 32767 - (int32_t)(ls.lfo >> 16);
        else lv = 0;
    }
    ls.wow += 1700000u;                         /* 0.54 Hz */
    if (ls.vin < 700u) ls.vin++;                /* half a second */
    {
        static uint32_t vph;
        vph += 18000000u;                       /* 5.8 Hz */
        vib = (int32_t)p[L_VIB] * (int32_t)ls.vin / 700 + (int32_t)l_wheel;
        vib = (sine(vph) * clampi(vib, 0, 127)) >> 11;   /* at the end: half a semitone */
    }
    pit = ls.pitch + bend + l_bend + eng.pitch + vib + (int32_t)s->oct * 12 * 4096 + (lv * (int32_t)s->lpitch) / 32;
    ls.inc1 = note_inc(pit - (int32_t)s->det * 8);
    ls.inc2 = note_inc(pit + (int32_t)s->semi * 4096 + (int32_t)s->det * 8);
    ls.rv1 = rinv_of(ls.inc1); ls.rv2 = rinv_of(ls.inc2);
    /* the filter */
    t = (int32_t)p[L_CUT] * 3225 + (int32_t)(((int64_t)ls.fenv * ((int32_t)p[L_ENV] * 2322)) >> 24)
        + (((ls.pitch >> 12) - 60) * (int32_t)s->trk * 4096) / 127 + (lv * (int32_t)s->lcut) / 32;
    k_to = cut_k(t);
    q = 46000 - (int32_t)p[L_RES] * 340;
    drive = 32767 - (int32_t)p[L_RES] * 170;
    if (!ls.k) ls.k = k_to;
    dk = (k_to - ls.k) / (int32_t)CTL;
    a_to = ls.amp >> 9;
    da = (a_to - ls.a) / (int32_t)CTL;
    dvol = ((int32_t)(lead.volume * lead.volume) * 2 * (int32_t)s->lvl / 127 - ls.vol) / (int32_t)CTL;   /* 127: 32258 */
    dwet = ((int32_t)p[L_ECHO] * 220 - ls.wet) / (int32_t)CTL;
    /* the echo's delay: where the tempo puts it, reached as a tape motor does, a little uneven */
    beat = 1323000 / (int32_t)(pop.now.tempo ? pop.now.tempo : 120u);   /* samples at 22050 */
    t = beat * LTIME[lead.time & 3u] / 12;
    while (t > 32200) t >>= 1;
    t *= 256;
    if (!ls.ed) ls.ed = t;
    dd = (t - ls.ed) / 1024;
    dw = (sine(ls.wow) * 6 - ls.wv) / (int32_t)(CTL / 2u);   /* +-3 samples */
    fb = (int32_t)lead.repeats * 225;           /* up to 0.87 */

    for (i = 0; i < CTL; i++) {
        int32_t x, y, n = 0;
        ls.ph1 += ls.inc1; ls.ph2 += ls.inc2;
        ls.k += dk; ls.a += da; ls.vol += dvol; ls.wet += dwet;
        if (s->noise) n = lnoise(&ls.seed) * (int32_t)s->noise / 127;
        x = (wave(s->w1, ls.ph1, ls.inc1, ls.rv1) * (128 - (int32_t)s->mix2) + wave(s->w2, ls.ph2, ls.inc2, ls.rv2) * (int32_t)s->mix2) >> 9;
        x = mulq(x + (n >> 2), drive);
        svf(&ls.f1, x, ls.k, 30000); y = svf(&ls.f1, x, ls.k, 30000);   /* (twice a sample: in tune and stable up high) */
        svf(&ls.f2, y, ls.k, q); y = svf(&ls.f2, y, ls.k, q);
        y = mulq(mulq(soft(y * 2), ls.a), ls.vol);
        ls.odd ^= 1u;
        if (ls.odd) ls.half = y;
        else {                                  /* the tape, every second sample */
            uint32_t d, f, h;
            int32_t r[2];
            ls.ed += dd; ls.wv += dw;
            for (h = 0; h < 2u; h++) {          /* two heads, 14 ms apart: left, right */
                uint32_t at = (uint32_t)(ls.ed + (ls.wv >> 8)) + h * 79000u;
                int32_t a, b;
                d = at >> 8; f = at & 255u;
                a = tape[(ls.w - d) & 32767u]; b = tape[(ls.w - d - 1u) & 32767u];
                r[h] = a + (((b - a) * (int32_t)f) >> 8);
            }
            ls.lp += mulr(r[0] - ls.lp, 17000);
            ls.hp += mulr(ls.lp * 256 - ls.hp, 900);   /* (<< 8: a step too small to take would go round for ever) */
            tape[ls.w & 32767u] = (int16_t)soft(((ls.half + y) >> 1) + mulr(ls.lp - (ls.hp >> 8), fb));
            ls.w++;
            ls.rest = r[0] > 3 || r[0] < -3 || y ? 0 : ls.rest + 1u;
            for (h = 0; h < 2u; h++) { ls.last[h] = ls.o[h]; ls.o[h] = r[h]; }
        }
        {
            int32_t l = ls.odd ? ls.o[0] : (ls.last[0] + ls.o[0]) >> 1, r = ls.odd ? ls.o[1] : (ls.last[1] + ls.o[1]) >> 1;
            out[2u * i] = pop_mix(out[2u * i], y + mulr(l, ls.wet));
            out[2u * i + 1u] = pop_mix(out[2u * i + 1u], y + mulr(r, ls.wet));
        }
    }
    ls.k = k_to; ls.a = a_to;                   /* (the steps were rounded) */
}
static void wind_block(int32_t *out)            /* noise through a filter that wanders, and a surf that comes and goes */
{
    int32_t k_to, dk, swell, pan, sa, lv;
    uint32_t i;
    if (!lead_wind && !wnd.lvl) return;
    wnd.a += 220000u; wnd.b += 353000u; wnd.c += 284000u;   /* 0.07, 0.11, 0.09 Hz */
    k_to = cut_k((50 * 4096) + sine(wnd.a) * 2 + sine(wnd.b));
    if (!wnd.k) wnd.k = k_to;
    dk = (k_to - wnd.k) / (int32_t)CTL;
    swell = 18000 + sine(wnd.b + wnd.a) / 3;
    sa = sine(wnd.c); sa = sa > 0 ? mulq(sa, sa) : 0;
    pan = sine(wnd.a * 3u) / 4;
    lv = (int32_t)(lead.volume * lead.volume) * 2;
    for (i = 0; i < CTL; i++) {
        int32_t n = lnoise(&wnd.seed) >> 2, x;
        wnd.k += dk;
        wnd.lvl = clampi(wnd.lvl + (lead_wind ? 1 : -1), 0, 65536);   /* 1.5 s */
        svf(&wnd.f, n, wnd.k, 7000);
        wnd.surf += mulr(n - wnd.surf, 2600);
        x = mulq(wnd.f.bd, swell) + mulq(wnd.surf, sa) * 3;
        x = mulq(mulq(x, lv), wnd.lvl >> 1);
        out[2u * i] = pop_mix(out[2u * i], x - mulq(x, pan));
        out[2u * i + 1u] = pop_mix(out[2u * i + 1u], x + mulq(x, pan));
    }
}

/* ---- the panel */
static void lead_change(void) { lead_dirty = 1; lead_t = fm1_ms; }
static void lead_sound(uint32_t i)
{
    uint32_t k;
    lead.now.sound = (uint8_t)i;
    for (k = 0; k < NLP; k++) lead.now.p[k] = SOUND[i].p[k];
    lead.call = NMINE;
    say(SOUND[i].name);
}
static void lead_load(void)
{
    uint32_t i, k;
    if (blob_load(1, &lead, sizeof lead) || lead.ver != LEAD_VER) {
        lead.ver = LEAD_VER; lead.keys = K_OFF; lead.split = 65; lead.volume = 96; lead.repeats = 84; lead.time = 1;
        for (i = 0; i < NMINE; i++) { lead_sound(2u * i); lead.mine[i] = lead.now; }
        lead_sound(0);
    }
    if (lead.keys >= NKEYS) lead.keys = K_OFF;
    for (k = 0; k < NMINE; k++) if (lead.mine[k].sound >= NSOUND) lead.mine[k].sound = 0;
    if (lead.now.sound >= NSOUND) lead.now.sound = 0;
}
static void lead_save(void) { blob_save(1, &lead, sizeof lead); lead_dirty = 0; }
static void lead_keys(uint32_t m)
{
    static const char *const N[NKEYS] = {"LEAD OFF", "SPLIT", "LAYER", "LEAD ALONE"};
    lead_silent();
    lead.keys = (uint8_t)m;
    say(N[m]);
}
static void lead_pad(uint32_t pad)
{
    static const char *const N[NMINE] = {"MY SOUND 1", "MY SOUND 2", "MY SOUND 3", "MY SOUND 4"};
    if (pad < NSOUND) {
        if (lead.keys == K_OFF) lead_keys(K_SPLIT);   /* (choosing a sound is wanting to hear it) */
        lead_sound(pad);
    } else if (pad == 8u) { lead_wind ^= 1u; say(lead_wind ? "WIND ON" : "WIND OFF"); return; }
    else if (pad == 9u) { lead.time = (uint8_t)((lead.time + 1u) & 3u); say(LT_NAME[lead.time]); }
    else if (pad < 14u) {
        uint32_t i = pad - 10u;
        lead.call = (uint8_t)i;
        if (fm1_in.buttons >> BTN_SAVE & 1u) { lead.mine[i] = lead.now; say("STORED"); }
        else {
            if (lead.keys == K_OFF) lead_keys(K_SPLIT);
            lead.now = lead.mine[i]; say(N[i]);
        }
    } else if (pad == 14u) lead_keys((lead.keys + 1u) % NKEYS);
    else { pop_tap(); return; }
    lead_change();
}
static void lead_knob(uint32_t k, int32_t e)    /* K2 .. K8 = 0 .. 6 */
{
    if (k == 0) { lead.repeats = (uint8_t)clampi(lead.repeats + 3 * e, 0, 127); pop_say("REPEATS", lead.repeats); }
    else if (k == 1u) { lead.volume = (uint8_t)clampi(lead.volume + 3 * e, 0, 127); pop_say("LEAD", lead.volume); }
    else if (k < 6u) { uint32_t i = L_ENV + k - 2u; lead.now.p[i] = (uint8_t)clampi(lead.now.p[i] + 3 * e, 0, 127); pop_say(L_NAME[i], lead.now.p[i]); }
    else {
        static char t[16];
        lead_silent();
        lead.split = (uint8_t)clampi(lead.split + e, 36, 96);
        put_note(put(t, "SPLIT "), lead.split);
        say(t);
    }
    lead_change();
}
static void lead_pads_show(void)
{
    static const uint8_t KC[NKEYS][3] = {{0, 3, 8}, {0, 60, 130}, {60, 0, 130}, {0, 120, 60}};
    uint32_t k, sv = fm1_in.buttons >> BTN_SAVE & 1u;
    for (k = 0; k < NSOUND; k++) {
        if (k == lead.now.sound && lead.keys != K_OFF) padled_set(k, 0, 110, 100); else padled_set(k, 0, 6, 6);
    }
    if (lead_wind) padled_set(8, 60, 80, 130); else padled_set(8, 3, 4, 8);
    padled_set(9, 4, 8, 4);
    for (k = 0; k < NMINE; k++) {
        if (sv) padled_set(10u + k, 0, 90, 0);
        else if (k == lead.call) padled_set(10u + k, 90, 80, 60);
        else padled_set(10u + k, 5, 4, 3);
    }
    padled_set(14, KC[lead.keys][0], KC[lead.keys][1], KC[lead.keys][2]);
    if (pop_beat()) padled_set(15, 160, 6, 0); else padled_set(15, 8, 0, 0);
}
