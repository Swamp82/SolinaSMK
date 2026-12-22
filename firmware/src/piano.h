/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The piano: four kinds on eight voices, each a different way of making the note, the envelopes alike: a strike (brighter
 * the harder, dulling as it rings), a first part that dies quickly, a long ring shorter up the keys, the damper when let go.
 *   RHODES     a sine bent by another at the same pitch, and a tine fourteen times up, gone quickly; stereo tremolo
 *   WURLITZER  the same bent sine, and a bark: its second harmonic, the more the harder; tremolo of the level, as the 200A
 *   CLAVINET   a pulse (a string seen by a pickup: the comb its place makes) through a low-pass that the pluck opens and the
 *              ring closes; an auto-wah after it
 *   PIANO      two strings a little apart, bent sines, a hammer's knock (noise), the double decay of a real one, and the
 *              keys spread from left (low) to right
 * Integers only; its sound in the audio interrupt.
 *
 * As on a stage piano: a TYPE, and four VARIATIONS of each (the faders' values, the speed, the drive), then the amp (amp.h).
 *
 *   pads          1-4 the TYPE: RHODES  WURLITZER  CLAVINET  PIANO      5-8 its VARIATION
 *   faders        TONE (CLAVINET: the pickup)  BELL / BARK / PLUCK / HAMMER  DECAY  TREMOLO / TREMOLO / WAH / DETUNE
 *   knobs         K2 TYPE  K3 VARIATION  K4 DRIVE  K5 BASS  K6 TREBLE  K7 SPEED (the tremolo's, the wah's)  K8 VOLUME */
#pragma once
#define NPV 8u
enum { PK_RHO, PK_WUR, PK_CLV, PK_PNO, NPK };
typedef struct {
    const char *name, *abbr, *f2, *f4;          /* the second and the fourth fader */
    uint8_t p[NEP], rate;
    uint16_t ring, quick, idx, rel;             /* ms: the ring at C3, the first part, the brightness, the damper */
    uint16_t after, first;                      /* the ring's and the first part's levels, 1/256 */
    int16_t slope;                              /* the ring a semitone up the keys: 1/4096 semitone of its time's octave scale */
    uint16_t gain;                              /* Q15 x2: the kinds about as loud as each other */
} pkind_t;
static const pkind_t PKIND[NPK] = {
    {"RHODES", "RHO", "BELL", "TREMOLO",       {58, 40, 64, 50}, 64,   3800, 160, 420, 70,  256, 128, 2048, 42000},
    {"WURLITZER", "WUR", "BARK", "TREMOLO",    {50, 70, 60, 50}, 76,   2600, 100, 320, 60,  256, 77,  2048, 40000},
    {"CLAVINET", "CLV", "PLUCK", "WAH",        {40, 80, 60, 0}, 64,   1500, 1,   220, 35,  256, 0,   2400, 46000},
    {"PIANO", "PNO", "HAMMER", "DETUNE",       {70, 50, 64, 20}, 64,  9000, 500, 260, 140, 100, 155, 2600, 60000},
};
typedef struct { const char *name, *abbr; uint8_t p[NEP], rate, drive; } pvar_t;
static const pvar_t PVAR[NPK][4] = {
    {{"STAGE", "STG", {58, 40, 64, 0}, 60, 0}, {"SUITCASE", "SUI", {58, 40, 64, 70}, 64, 12},
     {"DYNO", "DYN", {96, 96, 50, 0}, 60, 0}, {"MELLOW", "MEL", {26, 18, 76, 30}, 46, 0}},
    {{"200A", "200", {50, 70, 60, 50}, 76, 0}, {"MELLOW", "MEL", {30, 35, 70, 40}, 70, 0},
     {"BARK", "BRK", {72, 112, 55, 0}, 70, 60}, {"140B", "140", {62, 55, 48, 0}, 70, 14}},
    {{"CLAV C", "C", {40, 80, 60, 0}, 64, 0}, {"BRIGHT", "BRT", {8, 104, 52, 0}, 64, 10},
     {"MUTED", "MUT", {64, 40, 22, 0}, 64, 0}, {"FUNK WAH", "WAH", {40, 92, 56, 96}, 64, 34}},
    {{"GRAND", "GRD", {70, 50, 64, 20}, 64, 0}, {"BRIGHT", "BRT", {104, 84, 64, 20}, 64, 0},
     {"UPRIGHT", "UPR", {56, 64, 44, 72}, 64, 6}, {"MELLOW", "MEL", {34, 24, 72, 14}, 64, 0}},
};
static struct pv {
    volatile uint32_t trig, on;                 /* the main loop's: a new strike; the key (or the pedal) holds it */
    volatile uint8_t note, vel;
    uint32_t seen, ph, phb, inc, incb, rv, seed;
    int32_t ring, thump, bell, idx;             /* Q24 */
    int32_t a, ab, ix, hn;                      /* as they run, Q15; the hammer's noise */
    svf_t f;
    uint32_t live;
} pv[NPV];
static uint32_t pno_age[NPV], pno_clock;
static struct { uint32_t lfo; int32_t pl, pr, dc, env; svf_t wah; amp_t amp; } pt;
static const char *pno_fad(uint32_t k)
{
    const pkind_t *K = &PKIND[rig.pno.kind % NPK];
    return k == 0 ? (rig.pno.kind == PK_CLV ? "PICKUP" : "TONE") : k == 1u ? K->f2 : k == 2u ? "DECAY" : K->f4;
}

static void pno_on(uint32_t note, uint32_t vel)
{
    uint32_t i, best = 0, b = ~0u;
    for (i = 0; i < NPV; i++) if (pv[i].note == note && (pv[i].on || pv[i].live)) { best = i; b = 0; break; }
    if (b) for (i = 0; i < NPV; i++) if (!pv[i].live && !pv[i].on && pno_age[i] < b) { best = i; b = pno_age[i]; }
    if (b == ~0u) for (i = 0, b = ~0u; i < NPV; i++) if (pno_age[i] < b) { best = i; b = pno_age[i]; }   /* the oldest goes */
    pv[best].note = (uint8_t)note; pv[best].vel = (uint8_t)(vel ? vel : 100u);
    pno_age[best] = ++pno_clock;
    pv[best].on = 1; pv[best].trig++;
}
static void pno_off(uint32_t note) { uint32_t i; for (i = 0; i < NPV; i++) if (pv[i].note == note) pv[i].on = 0; }
static void pno_silent(void) { uint32_t i; for (i = 0; i < NPV; i++) pv[i].on = 0; }
static uint32_t pno_busy(void) { uint32_t i, b = 0; for (i = 0; i < NPV; i++) b |= pv[i].live | pv[i].on; return b; }

static int32_t tau_k(int32_t ms, int32_t s4096)   /* the share a block takes of what is left: ms (x 2^(s / 12)), Q24 */
{
    uint32_t t = (uint32_t)((44u * (uint32_t)ms * (uint64_t)pitch_q16(s4096)) >> 16);
    if (t < CTL) t = CTL;
    return (int32_t)((CTL << 24) / t);
}
static inline int32_t fall(int32_t v, int32_t k) { return v - (int32_t)(((int64_t)v * k) >> 24); }

static void pno_audio(int32_t *out, uint32_t n, int32_t bend)
{
    const uint8_t *p = rig.pno.p;
    const uint32_t kind = rig.pno.kind % NPK;
    const pkind_t *K = &PKIND[kind];
    uint32_t j, i, any = 0;
    int32_t vol, dl, dr, gl, gr, depth;
    amp_set_t G;
    for (i = 0; i < NPV; i++) any |= pv[i].live | (pv[i].trig != pv[i].seen);
    if (!any) return;
    amp_prep(&G, rig.pnx.drive, rig.pnx.bass, rig.pnx.treble);
    vol = (int32_t)(rig.pno.volume * rig.pno.volume) * 2 / 3;   /* 127: ~10750 */
    for (j = 0; j + CTL <= n; j += CTL) {
        int32_t sum[CTL], side[CTL];
        for (i = 0; i < CTL; i++) sum[i] = side[i] = 0;
        for (i = 0; i < NPV; i++) {
            struct pv *v = &pv[i];
            int32_t vel, kr, kt, kb, ki, a_to, ab_to, ix_to, da, dab, dix, s, base;
            uint32_t k, on = v->on;
            if (v->trig != v->seen) {           /* a strike */
                v->seen = v->trig;
                vel = v->vel;
                base = (int32_t)((uint32_t)(vel * vel) * 1040u);   /* 127: 2^24 */
                v->ring = (int32_t)(((int64_t)base * K->after) >> 8);
                v->thump = (int32_t)(((int64_t)base * K->first) >> 8);
                v->bell = (int32_t)(((int64_t)base * p[E_BELL]) >> 7);
                v->idx = (40 + vel) * (20 + (int32_t)(kind == PK_CLV ? 127u : p[E_TONE])) * 683;   /* both at the top: ~2^24 */
                if (!v->live) { v->ph = 0; v->phb = 0; v->a = v->ab = v->ix = 0; v->f.lo = v->f.bd = 0; v->hn = 0; v->seed = 777u + i * 31u; }
                v->live = 1;
            }
            if (!v->live) continue;
            s = (int32_t)v->note * 4096 + bend + l_bend;
            if (kind == PK_PNO) s -= (1 + (int32_t)p[E_TREM] * 24 / 127) * 20;   /* (the two strings either side of the note) */
            v->inc = note_inc(s);
            if (kind == PK_RHO) v->incb = v->inc < 0x0BA00000u ? v->inc * 14u : 0;   /* (the tine above 15 kHz: none) */
            else if (kind == PK_PNO) v->incb = note_inc(s + (1 + (int32_t)p[E_TREM] * 24 / 127) * 41);   /* the second string: cents up */
            else if (kind == PK_CLV) v->rv = rinv_of(v->inc);
            /* rings: up the keys shorter; DECAY: x 0.25 .. 4 */
            kr = tau_k(K->ring, -((int32_t)v->note - 48) * K->slope + ((int32_t)p[E_DECAY] - 64) * 1536);
            kt = tau_k(K->quick, kind == PK_RHO ? 0 : -((int32_t)v->note - 60) * 1024);
            ki = tau_k(K->idx, -((int32_t)v->note - 60) * 1024);
            kb = kind == PK_RHO ? tau_k(90, -((int32_t)v->note - 60) * 1024) : kind == PK_PNO ? tau_k(14, 0) : ki;
            if (!on) {
                int32_t kd = tau_k(K->rel, 0);
                kr = kr > kd ? kr : kd; kt = kt > kd ? kt : kd; kb = kb > kd ? kb : kd;
                if (kind == PK_CLV) ki = ki > kd ? ki : kd;   /* (the mute closes it too) */
            }
            v->ring = fall(v->ring, kr); v->thump = fall(v->thump, kt); v->bell = fall(v->bell, kb); v->idx = fall(v->idx, ki);
            a_to = (v->ring + v->thump) >> 10;  /* Q14: room for both */
            ab_to = v->bell >> 10;
            ix_to = (v->idx >> 9) + (kind == PK_PNO ? v->idx >> 10 : 0);   /* up to ~32000: a bend of ~1.5 radians (PIANO: x 1.5) */
            if (!on && a_to < 3 && v->a < 3) { v->live = 0; v->a = 0; continue; }
            da = (a_to - v->a) / (int32_t)CTL; dab = (ab_to - v->ab) / (int32_t)CTL; dix = (ix_to - v->ix) / (int32_t)CTL;
            if (kind == PK_RHO) {
                for (k = 0; k < CTL; k++) {
                    int32_t m, c;
                    v->ph += v->inc; v->phb += v->incb;
                    v->a += da; v->ab += dab; v->ix += dix;
                    m = sine(v->ph);
                    c = sine(v->ph + (uint32_t)(m * v->ix));
                    sum[k] += mulq(c, v->a) + (v->incb ? mulq(sine(v->phb), v->ab) : 0);
                }
            } else if (kind == PK_WUR) {
                for (k = 0; k < CTL; k++) {
                    int32_t m, c, e;
                    v->ph += v->inc;
                    v->a += da; v->ab += dab; v->ix += dix;
                    m = sine(v->ph);
                    c = sine(v->ph + (uint32_t)(m * v->ix));
                    e = mulq(c, c) - 16384;     /* the bark: twice the pitch, no offset */
                    sum[k] += mulq(c + mulq(e, v->ab * 4), v->a);
                }
            } else if (kind == PK_CLV) {
                uint32_t pw = 0x14000000u + (uint32_t)p[E_TONE] * 0x00D80000u;   /* the pickup: 8 .. 50 % of the string */
                int32_t fk = cut_k(((int32_t)v->note - 12) * 4096 + (((v->idx >> 8) * (int32_t)p[E_BELL]) / 42));
                for (k = 0; k < CTL; k++) {
                    int32_t x, y;
                    v->ph += v->inc;
                    v->a += da;
                    x = saw(v->ph, v->inc, v->rv) - saw(v->ph + pw, v->inc, v->rv);
                    svf(&v->f, x, fk, 26000); y = svf(&v->f, x, fk, 26000);
                    sum[k] += mulq(y, v->a);
                }
            } else {
                int32_t pan = clampi(((int32_t)v->note - 60) * 300, -9000, 9000);
                for (k = 0; k < CTL; k++) {
                    int32_t m, c, y;
                    v->ph += v->inc; v->phb += v->incb;
                    v->a += da; v->ab += dab; v->ix += dix;
                    m = sine(v->ph);
                    c = (sine(v->ph + (uint32_t)(m * v->ix)) + sine(v->phb + (uint32_t)(m * (v->ix >> 1)))) >> 1;
                    v->hn += mulq(lnoise(&v->seed) - v->hn, 9000);   /* the felt: noise, its top off */
                    y = mulq(c, v->a) + mulq(v->hn, v->ab);
                    sum[k] += y;
                    side[k] += mulq(y, pan);
                }
            }
            v->a = a_to; v->ab = ab_to; v->ix = ix_to;
        }
        /* tremolo: RHODES from side to side, WURLITZER its level */
        pt.lfo += (uint32_t)((40000ull * 32u * pitch_q16(((int32_t)rig.pno.rate - 64) * 1200)) >> 16) * 7u;   /* 64: ~4.6 Hz */
        depth = kind < PK_CLV ? (int32_t)p[E_TREM] * 200 : 0;
        gl = 32767 - mulq(depth, 16384 + (sine(pt.lfo) >> 1));
        gr = kind == PK_WUR ? gl : 32767 - mulq(depth, 16384 - (sine(pt.lfo) >> 1));
        if (!pt.pl) { pt.pl = gl; pt.pr = gr; }
        dl = (gl - pt.pl) / (int32_t)CTL; dr = (gr - pt.pr) / (int32_t)CTL;
        for (i = 0; i < CTL; i++) {
            int32_t x = sum[i], l, r, sd;
            pt.dc += (x * 64 - pt.dc) >> 11; x -= pt.dc >> 6;   /* (11 Hz: the bark's and the knock's offsets) */
            if (kind == PK_CLV && p[E_TREM]) {  /* WAH: a band that the playing opens */
                int32_t a = x < 0 ? -x : x, y, kw;
                pt.env += (a - pt.env) >> (a > pt.env ? 5 : 11);
                kw = cut_k(38 * 4096 + clampi(pt.env * 7, 0, 52 * 4096));
                svf(&pt.wah, x, kw, 11000); svf(&pt.wah, x, kw, 11000);
                y = pt.wah.bd;
                x += mulq(clampi(y * 2, -60000, 60000) - x, (int32_t)p[E_TREM] * 258);
            }
            x = mulq(amp_run(&pt.amp, &G, mulq(x, K->gain)), vol);
            sd = mulq(mulq(side[i], K->gain), vol);
            pt.pl += dl; pt.pr += dr;
            l = mulq(x - sd, pt.pl); r = mulq(x + sd, pt.pr);   /* (low keys left) */
            out[2u * (j + i)] = pop_mix(out[2u * (j + i)], l);
            out[2u * (j + i) + 1u] = pop_mix(out[2u * (j + i) + 1u], r);
            rsend[j + i] += (l + r) >> 2;
        }
        pt.pl = gl; pt.pr = gr;
    }
}

static void pno_var(uint32_t v)                 /* the type's variation v: its faders, speed and drive */
{
    static char t[32];
    const pvar_t *V = &PVAR[rig.pno.kind % NPK][v & 3u];
    uint32_t k;
    for (k = 0; k < NEP; k++) rig.pno.p[k] = V->p[k];
    rig.pno.rate = V->rate; rig.pnx.drive = V->drive; rig.pnx.var[rig.pno.kind % NPK] = (uint8_t)(v & 3u);
    put(put(put(t, PKIND[rig.pno.kind % NPK].name), " "), V->name);
    say(t);
    rig_change();
}
static void pno_kind(uint32_t i) { rig.pno.kind = (uint8_t)(i % NPK); pno_var(rig.pnx.var[rig.pno.kind]); }   /* (its variation as last) */
static void pno_pad(uint32_t pad) { if (pad < NPK) pno_kind(pad); else if (pad < 8u) pno_var(pad - 4u); }
static void pno_knob(uint32_t k, int32_t e)
{
    static int32_t acc[2];
    int32_t d;
    if (k < 2u) {                               /* K2 TYPE, K3 VARIATION: a step each two clicks */
        if (!(d = knob_step(&acc[k], e))) return;
        if (k == 0) { d += (int32_t)rig.pno.kind; if (d >= 0 && d < (int32_t)NPK) pno_kind((uint32_t)d); }
        else { d += (int32_t)rig.pnx.var[rig.pno.kind % NPK]; if (d >= 0 && d < 4) pno_var((uint32_t)d); }
        return;
    }
    if (k == 2u) { rig.pnx.drive = (uint8_t)clampi(rig.pnx.drive + 3 * e, 0, 127); pop_say("DRIVE", rig.pnx.drive); }
    else if (k == 3u) { rig.pnx.bass = (uint8_t)clampi(rig.pnx.bass + 3 * e, 0, 127); pop_say("BASS", rig.pnx.bass); }
    else if (k == 4u) { rig.pnx.treble = (uint8_t)clampi(rig.pnx.treble + 3 * e, 0, 127); pop_say("TREBLE", rig.pnx.treble); }
    else if (k == 5u) { rig.pno.rate = (uint8_t)clampi(rig.pno.rate + 3 * e, 0, 127); pop_say("SPEED", rig.pno.rate); }
    else { rig.pno.volume = (uint8_t)clampi(rig.pno.volume + 3 * e, 0, 127); pop_say("PIANO", rig.pno.volume); }
    rig_change();
}
static void pno_pads_show(void)
{
    uint32_t k, v = rig.pnx.var[rig.pno.kind % NPK];
    for (k = 0; k < 16u; k++) {
        if (k >= 8u) padled_set(k, 0, 0, 0);
        else if (k < NPK) { if (k == rig.pno.kind) padled_set(k, 150, 70, 10); else padled_set(k, 10, 5, 1); }
        else if (k - 4u == v) padled_set(k, 150, 130, 90); else padled_set(k, 12, 10, 7);
    }
}
